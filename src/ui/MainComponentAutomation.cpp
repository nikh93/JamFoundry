// The tools of the MCP interface for agents (docs/Automation.md): what an agent reads of the
// app and how it operates it. The transport is src/automation/McpServer.h, the generic window
// automation src/automation/UiDriver.h; this file connects both to MainComponent.

#include "MainComponent.h"

#include "automation/HelpIndex.h"
#include "automation/McpServer.h"
#include "automation/UiDriver.h"
#include "audio/setup/SimulatedDevices.h"
#include "config/AppPaths.h"
#include "daw/AudioCodecs.h"
#include "ui/tutorial/Anchors.h"
#include "ui/tutorial/Catalog.h"
#include "ui/tutorial/TutorialFormat.h"

namespace
{
using automation::ToolResult;
using automation::Reply;
namespace schema = automation::schema;
namespace ui = automation::ui;

juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto* result = new juce::DynamicObject();
    for (const auto& [key, value] : properties)
        result->setProperty(key, value);
    return juce::var(result);
}

juce::var strings(const juce::StringArray& values)
{
    juce::Array<juce::var> result;
    for (const auto& value : values)
        result.add(value);
    return result;
}

/** The target object every input tool takes, with its description. */
juce::var target(const juce::String& what)
{
    auto result = schema::object({
        { "anchor", schema::string("A tutorial anchor on screen (list_anchors), e.g. \"arrangement.record\", \"chain.block/drive\", \"track.arm/<uuid>\", \"menu.entry/<text>\".") },
        { "path", schema::string("A control path from get_ui, e.g. \"w0/4/2\".") },
        { "text", schema::string("Visible text, accessible title or tooltip of the control (case ignored, exact matches first).") },
        { "role", schema::string("With text: only this accessibility role (button, toggleButton, comboBox, slider, editableText, menuItem, listItem ...).") },
        { "type", schema::string("With text: the C++ type name contains this.") },
        { "exact", schema::boolean("With text: no partial matches.") },
        { "index", schema::integer("With text: which of several matches (0 = first).") },
        { "window", schema::integer("Window index from get_ui (0 = main window): limits text, and is the frame for x/y.") },
        { "x", schema::integer("With y: a point in window coordinates (logical pixels).") },
        { "y", schema::integer("With x: a point in window coordinates.") },
        { "offset_x", schema::integer("Pixels right of the target's centre.") },
        { "offset_y", schema::integer("Pixels below the target's centre.") },
    });
    result.getDynamicObject()->setProperty("description", what);
    return result;
}

juce::ModifierKeys modifiersFrom(const juce::var& list)
{
    int flags = 0;
    if (const auto* names = list.getArray())
        for (const auto& name : *names)
        {
            const auto key = name.toString().toLowerCase();
            if (key == "mod" || key == "cmd" || key == "command" || key == "meta")
                flags |= juce::ModifierKeys::commandModifier;
            else if (key == "ctrl" || key == "control")
                flags |= juce::ModifierKeys::ctrlModifier;
            else if (key == "shift")
                flags |= juce::ModifierKeys::shiftModifier;
            else if (key == "alt" || key == "option")
                flags |= juce::ModifierKeys::altModifier;
        }
    return juce::ModifierKeys(flags);
}

ui::Button buttonFrom(const juce::var& value)
{
    const auto name = value.toString();
    return name == "right" ? ui::Button::right : name == "middle" ? ui::Button::middle : ui::Button::left;
}

/** Windows as a short list for results (did a menu or dialog open?). */
juce::var windowSummary()
{
    juce::Array<juce::var> list;
    const auto all = ui::windows();
    for (size_t index = 0; index < all.size(); ++index)
        list.add(ui::describeWindow(*all[index], static_cast<int>(index)));
    return list;
}

/** Replies after the UI had a moment to react (menus open, async messages run). */
void replyAfter(int milliseconds, Reply reply, std::function<juce::var()> make)
{
    juce::Timer::callAfterDelay(juce::jlimit(0, 10000, milliseconds), [reply = std::move(reply), make = std::move(make)]
    {
        auto data = make();
        if (auto* result = data.getDynamicObject())
            result->setProperty("windows", windowSummary());
        reply(ToolResult::data(data));
    });
}

juce::String trackKind(const daw::Track& track)
{
    return track.isReturn() ? "return" : track.drums ? "drum" : track.midi ? "midi" : "audio";
}

/** A catalog selection from the arguments: the track (1-based index, "selected", "added",
    a kind, or {"remembered": name}) and any other key by name. */
tutorial::Selection selectionFrom(const juce::var& arguments, const std::vector<tutorial::KeySpec>& keys)
{
    tutorial::Selection selection;
    for (const auto& key : keys)
    {
        const auto value = arguments.getProperty(juce::Identifier(key.name), {});
        if (value.isVoid())
            continue;
        if (key.kind != tutorial::KeySpec::Kind::track)
        {
            selection.values[key.name] = value.toString();
            continue;
        }
        tutorial::TrackSelection track;
        if (value.isInt() || value.isInt64() || value.isDouble())
        {
            track.by = tutorial::TrackSelection::By::index;
            track.index = static_cast<int>(value);
        }
        else if (value.toString() == "selected" || value.toString() == "added")
            track.by = value.toString() == "selected" ? tutorial::TrackSelection::By::selected : tutorial::TrackSelection::By::added;
        else
        {
            track.by = tutorial::TrackSelection::By::firstOfKind;
            track.kind = value.toString();
        }
        selection.track = track;
    }
    return selection;
}
} // namespace

void MainComponent::addAutomationTools(automation::McpProtocol& mcp)
{
    juce::Component::SafePointer<MainComponent> self(this);
    // Every tool runs on the message thread; the app may be gone when a late call arrives.
    const auto add = [&mcp, self](automation::Tool tool)
    {
        auto run = std::move(tool.run);
        tool.run = [self, run, input = ! tool.readOnly](const juce::var& arguments, Reply reply)
        {
            if (self == nullptr)
            {
                reply(ToolResult::error("The main window is closed."));
                return;
            }
            if (input)
                ui::bringAppToFront();
            // A modal dialog runs its own message loop inside the tool (a question after a click):
            // a timer that fires while run() has not returned can only come from such a loop. Then
            // the call is answered at once with the windows, so that the agent can answer the dialog.
            struct Call { bool inside = true, replied = false; };
            auto call = std::make_shared<Call>();
            const Reply once = [call, reply](ToolResult result)
            {
                if (std::exchange(call->replied, true))
                    return;
                reply(std::move(result));
            };
            const auto wait = juce::jlimit(300, 5000, static_cast<int>(arguments.getProperty("wait_ms", 200)) + 300);
            juce::Timer::callAfterDelay(wait, [call, once]
            {
                if (call->inside && ! call->replied)
                    once(ToolResult::data(object({ { "dialog_open", true },
                                                   { "note", "A modal dialog opened and waits for an answer: click one of its buttons (get_ui window=..., or dismiss button=...)." },
                                                   { "windows", windowSummary() } })));
            });
            run(arguments, once);
            call->inside = false;
        };
        mcp.add(std::move(tool));
    };
    const auto anchorLookup = [](const juce::String& name) -> std::optional<std::pair<juce::Component*, juce::Rectangle<int>>>
    {
        if (const auto found = tutorial::anchors().find(name))
            return std::make_pair(found->host, found->screen);
        return std::nullopt;
    };
    const auto anchorNames = []
    {
        ui::AnchorNames names;
        tutorial::anchors().forEachComponent([&names](const juce::String& name, juce::Component& component) { names[&component].addIfNotAlreadyThere(name); });
        return names;
    };

    //==========================================================================
    // About the app
    auto* protocol = &mcp;
    add({ "about", "About JamFoundry",
          "What the app is and offers (views, features), its version and platform, where its files are (program, resources, "
          "settings, log, documents, handbook, profile), library sizes, audio device, tutorials and this interface. "
          "Read it to answer questions about the app; help answers from its handbook.",
          schema::object({}),
          [self, protocol](const juce::var&, Reply reply)
          {
              auto& c = *self;
              const auto library = c.tutorialProbe->library();
              int validTutorials = 0;
              for (const auto& entry : c.tutorialManager->entries())
                  validTutorials += entry.valid() ? 1 : 0;
              const auto path = [](const juce::File& file) { return file == juce::File() ? juce::String() : file.getFullPathName(); };
              juce::Array<juce::var> views;
              views.add(object({ { "id", "rig" }, { "tab", "RIG" },
                                 { "what", "The live guitar sound: tuner and input, a signal chain of blocks (noise gate, compressor, wah, drives, "
                                           "NAM amp, IR cabinet, EQ, modulation, delay, reverb, VST3 plugins), presets and own sounds." } }));
              views.add(object({ { "id", "arrangement" }, { "tab", "ARRANGEMENT" },
                                 { "what", "Multitrack recording and editing: audio, drum, MIDI and jam tracks, loops and takes, per-track effects, "
                                           "sends, freeze, chords and accompaniment, piano roll, drum machine, import and export." } }));
              views.add(object({ { "id", "library" }, { "tab", "BIBLIOTHEK" },
                                 { "what", "The NAM models and impulse responses (IRs): import, search, rename, tags." } }));
              reply(ToolResult::data(object({
                  { "name", "JamFoundry" },
                  { "version", JAMFOUNDRY_VERSION },
                  { "summary", "A guitar app for Windows, macOS and Linux: neural amp models (NAM), impulse responses, effects and VST3 "
                               "plugins for the live sound, plus a multitrack arrangement with drums, MIDI, jam tracks and accompaniment "
                               "generated from chords. Guided tutorials teach it inside the app." },
                  { "interface_language", "de" },
                  { "views", views },
                  { "features", strings({ "NAM amps and pedals, IR cabinets, built-in effects, VST3 plugins in the chain",
                                          "presets and own sounds (Sound speichern)",
                                          "tuner (also as the Ton Tuner VST3)",
                                          "multitrack recording with loop takes, re-amping, freeze, send effects",
                                          "drum tracks with styles and a groove library, MIDI tracks with synth, organ and sampler",
                                          "chord sheets, jam-track generator, live transposition",
                                          "import of audio, export of mix and stems (WAV, FLAC ...)",
                                          "tutorials with goals, tips and demonstrations; problem reports for support" }) },
                  { "platform", object({ { "os", juce::SystemStats::getOperatingSystemName() },
                                         { "cpu", juce::SystemStats::getCpuModel() }, { "cores", juce::SystemStats::getNumCpus() },
                                         { "memory_mb", juce::SystemStats::getMemorySizeInMegabytes() },
                                         { "juce", juce::SystemStats::getJUCEVersion() } }) },
                  { "paths", object({ { "program", path(juce::File::getSpecialLocation(juce::File::currentExecutableFile)) },
                                      { "resources", path(c.defaultAssetsDirectory().getParentDirectory()) },
                                      { "data", path(apppaths::dataFolder()) },
                                      { "documents", path(apppaths::documentsFolder()) },
                                      { "settings", path(c.appSettings().settingsFile()) },
                                      { "log", path(c.audioEngine.diagnosticLog().file()) },
                                      { "user_tutorials", path(c.tutorialUserFolder()) },
                                      { "handbook", path(tutorial::handbook()) },
                                      { "profile", path(apppaths::profileFolder()) } }) },
                  { "library", object({ { "nam_models", library.models.count }, { "irs", library.irs.count },
                                        { "own_sounds", c.tutorialProbe->rigExtras().ownSounds } }) },
                  { "audio", object({ { "device", c.audioSummary() }, { "simulated", setup::simulation::enabled() } }) },
                  { "tutorials", object({ { "count", validTutorials }, { "catalog_revision", tutorial::Catalog::revision } }) },
                  { "interface", object({ { "tools", static_cast<int>(protocol->tools().size()) },
                                          { "protocol_versions", strings(automation::McpProtocol::protocolVersions()) },
                                          { "next", "get_state for what is going on now; help for how something works (the handbook); "
                                                    "tutorial action=list for the guided tutorials." } }) },
              })));
          },
          true });

    add({ "help", "Handbook",
          "Answers from the app's handbook (German): without arguments its table of contents; search finds the sections about "
          "something (all words, inflections too, best first, with the matching line); section returns one section in full "
          "with its subsections (by id or heading, as search or the contents give them).",
          schema::object({ { "search", schema::string("Words to look for, e.g. \"einfrieren\", \"loop takes\", \"export stems\".") },
                           { "section", schema::string("A section id or heading, e.g. \"spuren-einfrieren-freeze\" or \"Loop\".") },
                           { "limit", schema::integer("Search: most hits (default 8).") },
                           { "max_chars", schema::integer("Section: longest text (default 20000); longer is cut and says so.") } }),
          [](const juce::var& arguments, Reply reply)
          {
              const auto file = tutorial::handbook();
              if (! file.existsAsFile())
              {
                  reply(ToolResult::error("This installation has no handbook (resources/Handbuch.md, in the source tree docs/Arrangement.md)."));
                  return;
              }
              const auto sections = automation::help::parse(file.loadFileAsString());
              const auto entry = [&sections](int index)
              {
                  const auto& section = sections[static_cast<size_t>(index)];
                  return object({ { "heading", section.heading }, { "id", section.id }, { "level", section.level },
                                  { "in", section.path.joinIntoString(" > ") } });
              };
              if (const auto wanted = arguments.getProperty("section", {}).toString(); wanted.isNotEmpty())
              {
                  const auto index = automation::help::find(sections, wanted);
                  if (index < 0)
                  {
                      reply(ToolResult::error("No section \"" + wanted + "\" in the handbook: help without arguments lists them, search finds them."));
                      return;
                  }
                  auto text = automation::help::fullText(sections, index);
                  const auto limit = juce::jmax(500, static_cast<int>(arguments.getProperty("max_chars", 20000)));
                  const auto cut = text.length() > limit;
                  if (cut)
                      text = text.substring(0, limit);
                  auto result = entry(index);
                  result.getDynamicObject()->setProperty("text", text);
                  result.getDynamicObject()->setProperty("truncated", cut);
                  reply(ToolResult::data(result));
                  return;
              }
              if (const auto query = arguments.getProperty("search", {}).toString(); query.isNotEmpty())
              {
                  bool allWords = true;
                  juce::Array<juce::var> hits;
                  for (const auto& hit : automation::help::search(sections, query, juce::jlimit(1, 50, static_cast<int>(arguments.getProperty("limit", 8))), &allWords))
                  {
                      auto item = entry(hit.section);
                      item.getDynamicObject()->setProperty("score", std::round(hit.score * 10.0) / 10.0);
                      item.getDynamicObject()->setProperty("match", hit.snippet);
                      hits.add(item);
                  }
                  reply(ToolResult::data(object({ { "search", query }, { "all_words", allWords }, { "hits", hits },
                                                  { "next", hits.isEmpty() ? "Nothing found: try other words (the handbook is German) or help without arguments."
                                                                           : "help section=<id> reads a hit in full." } })));
                  return;
              }
              juce::Array<juce::var> contents;
              for (size_t index = 0; index < sections.size(); ++index)
                  contents.add(entry(static_cast<int>(index)));
              reply(ToolResult::data(object({ { "file", file.getFullPathName() }, { "language", "de" }, { "sections", contents },
                                              { "next", "help search=<words> or help section=<id>." } })));
          },
          true });

    //==========================================================================
    // Reading
    add({ "get_state", "App state",
          "The app at a glance: view, project, transport, tracks, live sound, audio device, running tutorial and open windows. "
          "Start here, and read it again after acting.",
          schema::object({ { "clips", schema::boolean("List each track's clips too.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& c = *self;
              const auto& state = c.arrangementController.state();
              const auto transport = c.tutorialProbe->transport();
              const auto grid = c.arrangementController.grid();
              juce::Array<juce::var> tracks;
              for (size_t index = 0; index < state.tracks.size(); ++index)
              {
                  const auto& track = state.tracks[index];
                  auto entry = object({ { "index", static_cast<int>(index) + 1 }, { "id", track.id.toString() }, { "name", track.name },
                                        { "kind", trackKind(track) }, { "armed", track.armed }, { "muted", track.mixer->muted.load() },
                                        { "solo", track.mixer->soloed.load() }, { "volume_db", track.mixer->volumeDb.load() },
                                        { "pan", track.mixer->pan.load() }, { "clips", static_cast<int>(track.clips.size()) },
                                        { "frozen", track.isFrozen(state) } });
                  if (static_cast<bool>(arguments.getProperty("clips", false)))
                  {
                      juce::Array<juce::var> clips;
                      for (const auto& clip : track.clips)
                          clips.add(object({ { "id", clip.id.toString() }, { "name", clip.name },
                                             { "start_bar", 1.0 + static_cast<double>(clip.start) / grid.samplesPerBar() },
                                             { "length_bars", static_cast<double>(clip.length) / grid.samplesPerBar() },
                                             { "file", clip.file.getFullPathName() } }));
                      entry.getDynamicObject()->setProperty("clip_list", clips);
                  }
                  tracks.add(entry);
              }
              const auto& sound = c.tutorialProbe->sound();
              juce::Array<juce::var> chain;
              for (const auto& block : tutorial::Catalog::blocks())
              {
                  const auto query = tutorial::Catalog::instance().query("rig.block.on");
                  tutorial::Selection selection;
                  selection.values["block"] = block;
                  static const std::map<juce::String, int> none;
                  const auto on = query != nullptr ? query->read(tutorial::Context(*c.tutorialProbe, none), selection) : juce::var();
                  chain.add(object({ { "block", block }, { "on", on } }));
              }
              juce::String tutorialId, goal;
              if (c.tutorialHost->isActive())
              {
                  const auto& guide = c.tutorialHost->tutorialGuide();
                  tutorialId = guide.tutorial().id;
                  if (const auto current = guide.currentGoal(); current >= 0)
                      goal = guide.tutorial().goals[static_cast<size_t>(current)].id;
              }
              juce::Array<juce::var> focus;
              if (auto* focused = juce::Component::getCurrentlyFocusedComponent())
                  focus.add(ui::describeComponent(*focused, {}));
              reply(ToolResult::data(object({
                  { "app", object({ { "version", JAMFOUNDRY_VERSION }, { "platform", juce::SystemStats::getOperatingSystemName() },
                                    { "simulated_audio", setup::simulation::enabled() },
                                    { "settings", c.appSettings().settingsFile().getFullPathName() } }) },
                  { "view", c.tutorialProbe->view() },
                  { "project", object({ { "file", c.arrangementController.projectFile().getFullPathName() },
                                        { "unsaved", c.arrangementController.hasUnsavedChanges() },
                                        { "can_undo", c.arrangementController.canUndo() }, { "undo", c.arrangementController.undoDescription() },
                                        { "pending_work", c.arrangementController.pendingWork() },
                                        { "export_progress", c.arrangementController.exportProgress() } }) },
                  { "transport", object({ { "playing", transport.playing }, { "recording", transport.recording },
                                          { "bar", 1.0 + static_cast<double>(transport.position) / grid.samplesPerBar() },
                                          { "position_samples", transport.position }, { "tempo", state.bpm },
                                          { "time_signature", juce::String(state.beatsPerBar) + "/" + juce::String(state.beatUnit) },
                                          { "loop", state.hasLoop() && state.loopEnabled }, { "metronome", transport.metronome },
                                          { "count_in", transport.countIn } }) },
                  { "tracks", tracks },
                  { "selected_track", c.arrangementView.selectedTrackIndex() + 1 },
                  { "sound", object({ { "amp", sound.ampId }, { "configuration", sound.configurationId }, { "model", sound.namId },
                                      { "ir", sound.irId }, { "chain", chain }, { "preset", c.loadedPreset.isNull() ? juce::String() : c.loadedPreset.toString() } }) },
                  { "audio", object({ { "device", c.audioSummary() }, { "input", c.tutorialProbe->audioInput() },
                                      { "source", c.audioEngine.getSourceMode() == AudioEngine::SourceMode::wav ? "file" : "input" } }) },
                  { "tutorial", object({ { "running", tutorialId }, { "goal", goal } }) },
                  { "status", c.status.getText() },
                  { "focus", focus },
                  { "windows", windowSummary() },
              })));
          },
          true });

    add({ "get_ui", "Controls on screen",
          "The windows and their controls: path, type, accessibility role, text, value, tooltip, anchors, screen bounds. "
          "Flat (default) lists interactive or labelled controls only; tree gives everything. Use filter/role/window to keep it short.",
          schema::object({ { "window", schema::integer("Only this window (0 = main window).") },
                           { "filter", schema::string("Text, type, name or anchor contains this.") },
                           { "role", schema::string("Only this role (button, toggleButton, comboBox, slider, editableText, menuItem ...).") },
                           { "tree", schema::boolean("The whole component tree instead of the flat list.") },
                           { "max_depth", schema::integer("Depth limit (default 40).") },
                           { "include_hidden", schema::boolean("Also invisible components.") },
                           { "limit", schema::integer("At most this many controls (default 400).") } }),
          [anchorNames](const juce::var& arguments, Reply reply)
          {
              ui::TreeOptions options;
              options.window = static_cast<int>(arguments.getProperty("window", -1));
              options.filter = arguments.getProperty("filter", {}).toString();
              options.role = arguments.getProperty("role", {}).toString();
              options.flat = ! static_cast<bool>(arguments.getProperty("tree", false));
              options.maxDepth = static_cast<int>(arguments.getProperty("max_depth", 40));
              options.includeHidden = static_cast<bool>(arguments.getProperty("include_hidden", false));
              options.limit = static_cast<int>(arguments.getProperty("limit", 400));
              reply(ToolResult::data(ui::describe(options, anchorNames())));
          },
          true });

    add({ "list_anchors", "Named controls",
          "Tutorial anchors: stable names for the app's controls (e.g. arrangement.record, chain.block/drive, track.arm/<uuid>). "
          "By default those on screen now with their bounds; all=true lists the whole catalog with descriptions and how to bring each on screen.",
          schema::object({ { "all", schema::boolean("The whole catalog, not only what shows.") },
                           { "filter", schema::string("The id contains this.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& c = *self;
              const auto filter = arguments.getProperty("filter", {}).toString();
              const auto everything = static_cast<bool>(arguments.getProperty("all", false));
              juce::Array<juce::var> list;
              juce::StringArray seen;
              const auto note = [&](const juce::String& name, const tutorial::AnchorSpec* spec)
              {
                  if (seen.contains(name) || (filter.isNotEmpty() && ! name.containsIgnoreCase(filter)))
                      return;
                  seen.add(name);
                  const auto found = tutorial::anchors().find(name);
                  if (! found.has_value() && ! everything)
                      return;
                  auto entry = object({ { "anchor", name }, { "showing", found.has_value() } });
                  auto* data = entry.getDynamicObject();
                  if (found.has_value())
                  {
                      data->setProperty("screen", ui::rectangle(found->screen));
                      if (found->host != nullptr)
                          data->setProperty("path", ui::pathOf(*found->host));
                  }
                  if (spec != nullptr)
                  {
                      data->setProperty("place", spec->place);
                      data->setProperty("description", spec->description);
                      if (! spec->route.empty())
                      {
                          juce::StringArray route;
                          for (const auto& action : spec->route)
                              route.add(action);
                          data->setProperty("route", strings(route));
                      }
                      if (spec->shownWhen.isNotEmpty())
                          data->setProperty("shown_when", spec->shownWhen);
                  }
                  list.add(entry);
              };
              for (const auto& spec : tutorial::Catalog::instance().anchors())
              {
                  if (spec.keys.empty())
                  {
                      note(spec.id, &spec);
                      continue;
                  }
                  const auto& key = spec.keys.front();
                  juce::StringArray values;
                  if (key.kind == tutorial::KeySpec::Kind::track)
                      for (const auto& track : c.arrangementController.state().tracks)
                          values.add(track.id.toString());
                  else if (key.kind == tutorial::KeySpec::Kind::choice)
                      values = key.choices;
                  else
                      values = spec.examples;
                  for (const auto& value : values)
                      note(spec.id + "/" + value, &spec);
              }
              // Registered but not in the catalog (or a key the catalog does not list).
              tutorial::anchors().forEachComponent([&](const juce::String& name, juce::Component&)
              {
                  if (! name.endsWith("/*"))
                      note(name, tutorial::Catalog::instance().anchor(name.upToFirstOccurrenceOf("/", false, false)));
              });
              reply(ToolResult::data(object({ { "anchors", list } })));
          },
          true });

    add({ "list_catalog", "Queries, navigation actions, events",
          "What the tutorial catalog offers: queries (read a value with query), actions (navigate with navigate), events, anchors. "
          "Each with its keys and their choices.",
          schema::object({ { "section", schema::string("Which list.", { "queries", "actions", "events", "anchors" }) },
                           { "filter", schema::string("The id contains this.") } }, { "section" }),
          [](const juce::var& arguments, Reply reply)
          {
              const auto& catalog = tutorial::Catalog::instance();
              const auto section = arguments.getProperty("section", "queries").toString();
              const auto filter = arguments.getProperty("filter", {}).toString();
              const auto keysOf = [](const std::vector<tutorial::KeySpec>& keys)
              {
                  juce::Array<juce::var> result;
                  for (const auto& key : keys)
                      result.add(object({ { "name", key.name },
                                          { "kind", key.kind == tutorial::KeySpec::Kind::track ? "track" : key.kind == tutorial::KeySpec::Kind::choice ? "choice" : "text" },
                                          { "choices", strings(key.choices) }, { "description", key.description } }));
                  return result;
              };
              juce::Array<juce::var> list;
              const auto wanted = [&filter](const juce::String& id) { return filter.isEmpty() || id.containsIgnoreCase(filter); };
              if (section == "queries")
                  for (const auto& spec : catalog.queries())
                  {
                      if (! wanted(spec.id))
                          continue;
                      const char* type = spec.type == tutorial::ValueType::boolean ? "boolean" : spec.type == tutorial::ValueType::number ? "number"
                                       : spec.type == tutorial::ValueType::text ? "text" : "choice";
                      list.add(object({ { "id", spec.id }, { "type", type }, { "choices", strings(spec.choices) }, { "keys", keysOf(spec.keys) },
                                        { "description", spec.description } }));
                  }
              else if (section == "actions")
                  for (const auto& spec : catalog.actions())
                  {
                      if (! wanted(spec.id))
                          continue;
                      list.add(object({ { "id", spec.id }, { "runtime", spec.verb + ":" + spec.prefix + (spec.keys.empty() ? juce::String() : "<" + spec.keys.front().name + ">") },
                                        { "keys", keysOf(spec.keys) }, { "description", spec.description } }));
                  }
              else if (section == "events")
                  for (const auto& spec : catalog.events())
                  {
                      if (wanted(spec.id))
                          list.add(object({ { "id", spec.id }, { "keys", keysOf(spec.keys) }, { "description", spec.description } }));
                  }
              else
                  for (const auto& spec : catalog.anchors())
                  {
                      if (wanted(spec.id))
                          list.add(object({ { "id", spec.id }, { "place", spec.place }, { "keys", keysOf(spec.keys) }, { "description", spec.description } }));
                  }
              reply(ToolResult::data(object({ { "section", section }, { "entries", list } })));
          },
          true });

    add({ "query", "Read app values",
          "Reads values the tutorial catalog defines (list_catalog section=queries), e.g. view, transport.tempo, rig.block.on with block=drive, "
          "track.armed with track=1. Keys go next to id; a track is a 1-based index, \"selected\", \"added\" or a kind (audio, drum, midi). "
          "Several at once: queries=[{id, ...}, ...].",
          schema::object({ { "id", schema::string("Query id.") },
                           { "queries", schema::array(schema::any("{\"id\": ..., key: value}"), "Several queries.") },
                           { "track", schema::any("Track key: 1-based index, \"selected\", \"added\" or a kind.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              static const std::map<juce::String, int> noEvents;
              const tutorial::Context context(*self->tutorialProbe, noEvents);
              juce::Array<juce::var> requests;
              if (const auto* several = arguments.getProperty("queries", {}).getArray())
                  requests = *several;
              else
                  requests.add(arguments);
              juce::Array<juce::var> results;
              for (const auto& request : requests)
              {
                  const auto id = request.getProperty("id", {}).toString();
                  const auto* spec = tutorial::Catalog::instance().query(id);
                  if (spec == nullptr)
                  {
                      reply(ToolResult::error("Unknown query \"" + id + "\" (list_catalog section=queries)."));
                      return;
                  }
                  const auto value = spec->read(context, selectionFrom(request, spec->keys));
                  results.add(object({ { "id", id }, { "value", value }, { "exists", ! value.isVoid() } }));
              }
              reply(ToolResult::data(requests.size() == 1 && arguments.getProperty("queries", {}).isVoid()
                                         ? results.getFirst() : object({ { "results", results } })));
          },
          true });

    add({ "get_log", "Diagnostic log",
          "The newest entries of the app's log (also what [Verify]/[MCP] lines write).",
          schema::object({ { "lines", schema::integer("How many (default 60).") },
                           { "level", schema::string("Lowest level.", { "debug", "info", "warning", "error" }) },
                           { "filter", schema::string("Text contains this.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              const auto wantedLevel = juce::StringArray { "debug", "info", "warning", "error" }.indexOf(arguments.getProperty("level", "debug").toString());
              const auto filter = arguments.getProperty("filter", {}).toString();
              const auto count = static_cast<int>(arguments.getProperty("lines", 60));
              juce::StringArray lines;
              for (const auto& entry : self->audioEngine.recentLogEntries())
                  if (static_cast<int>(entry.level) >= juce::jmax(0, wantedLevel) && (filter.isEmpty() || entry.text.containsIgnoreCase(filter)))
                      lines.add(entry.timestamp.formatted("%H:%M:%S ") + juce::StringArray { "D", "I", "W", "E" }[static_cast<int>(entry.level)] + " " + entry.text);
              lines.removeRange(0, juce::jmax(0, lines.size() - count));
              reply(ToolResult::data(object({ { "lines", strings(lines) } })));
          },
          true });

    add({ "screenshot", "Picture of the app",
          "The main window (default), another window, all windows composed, or one control (target), as PNG or JPEG. "
          "save_to writes the file as well; inline=false returns only the path.",
          schema::object({ { "window", schema::any("Window index (0 = main) or \"all\".") },
                           { "target", target("Crop to this control (see click).") },
                           { "scale", schema::number("Size factor, e.g. 0.5 (default 1).") },
                           { "format", schema::string("Image format.", { "png", "jpeg" }) },
                           { "save_to", schema::string("Also write the image to this file (absolute path).") },
                           { "inline", schema::boolean("Return the image (default true).") } }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto scale = juce::jlimit(0.1f, 2.0f, static_cast<float>(static_cast<double>(arguments.getProperty("scale", 1.0))));
              const auto jpeg = arguments.getProperty("format", "png").toString() == "jpeg";
              juce::Image image;
              juce::String what;
              if (const auto targetArgument = arguments.getProperty("target", {}); targetArgument.isObject())
              {
                  const auto found = ui::resolve(targetArgument, anchorLookup);
                  if (! found.ok())
                  {
                      reply(ToolResult::error(found.error));
                      return;
                  }
                  image = ui::snapshotArea(found.area, scale);
                  what = found.description;
              }
              else if (arguments.getProperty("window", {}).toString() == "all")
              {
                  image = ui::snapshot(nullptr, scale);
                  what = "all windows";
              }
              else
              {
                  const auto all = ui::windows();
                  const auto index = static_cast<int>(arguments.getProperty("window", 0));
                  if (! juce::isPositiveAndBelow(index, static_cast<int>(all.size())))
                  {
                      reply(ToolResult::error("No window " + juce::String(index) + "."));
                      return;
                  }
                  image = ui::snapshot(all[static_cast<size_t>(index)], scale);
                  what = "window " + juce::String(index);
              }
              if (! image.isValid())
              {
                  reply(ToolResult::error("Nothing to take a picture of."));
                  return;
              }
              const auto bytes = ui::encode(image, jpeg);
              auto data = object({ { "what", what }, { "width", image.getWidth() }, { "height", image.getHeight() } });
              if (const auto path = arguments.getProperty("save_to", {}).toString(); path.isNotEmpty())
              {
                  const juce::File file(path);
                  file.getParentDirectory().createDirectory();
                  if (! file.replaceWithData(bytes.getData(), bytes.getSize()))
                  {
                      reply(ToolResult::error("Cannot write " + path));
                      return;
                  }
                  data.getDynamicObject()->setProperty("saved", file.getFullPathName());
              }
              auto result = ToolResult::data(data);
              if (static_cast<bool>(arguments.getProperty("inline", true)))
                  result.withImage(bytes, jpeg ? "image/jpeg" : "image/png");
              reply(std::move(result));
          },
          true });

    //==========================================================================
    // Input as from a person
    add({ "click", "Click",
          "A real click (mouse press and release through the window) on a target: an anchor, a path or text from get_ui, or x/y. "
          "button=right opens context menus; count=2 double-clicks; modifiers hold keys (mod = Cmd on macOS, Ctrl elsewhere). "
          "The result names what was hit and lists the windows afterwards (a menu or dialog that opened).",
          schema::object({ { "target", target("What to click.") },
                           { "button", schema::string("Mouse button.", { "left", "right", "middle" }) },
                           { "count", schema::integer("Clicks (2 = double click).") },
                           { "modifiers", schema::array(schema::string("", { "mod", "ctrl", "cmd", "shift", "alt" }), "Keys held.") },
                           { "wait_ms", schema::integer("Time for the UI to react before the reply (default 200).") } }, { "target" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto found = ui::resolve(arguments.getProperty("target", {}), anchorLookup);
              if (! found.ok())
              {
                  reply(ToolResult::error(found.error));
                  return;
              }
              auto* hit = ui::componentAt(found.point);
              const auto hitDescription = hit != nullptr ? ui::describeComponent(*hit, {}) : juce::var();
              if (found.component != nullptr && hit != nullptr && hit != found.component && ! found.component->isParentOf(hit))
                  juce::Logger::writeToLog("[MCP] click on " + found.description + " lands on " + ui::typeName(*hit) + " (covered?)");
              const auto perform = [found, arguments, reply, hitDescription]
              {
                  if (! ui::click(found.point, buttonFrom(arguments.getProperty("button", "left")), static_cast<int>(arguments.getProperty("count", 1)),
                                  modifiersFrom(arguments.getProperty("modifiers", {}))))
                  {
                      reply(ToolResult::error("Nothing of the app at " + found.point.toString() + " (" + found.description + "): off screen or covered by another program."));
                      return;
                  }
                  replyAfter(static_cast<int>(arguments.getProperty("wait_ms", 200)), reply, [found, hitDescription]
                  { return object({ { "clicked", found.description }, { "screen_point", found.point.toString() }, { "hit", hitDescription } }); });
              };
              // A menu ignores a release in its first 250 ms (JUCE): the pointer goes over the entry first.
              if (hit != nullptr && hit->getTopLevelComponent() != nullptr && ui::typeName(*hit->getTopLevelComponent()).contains("PopupMenu"))
              {
                  ui::hover(found.point);
                  juce::Timer::callAfterDelay(300, perform);
              }
              else
                  perform();
          } });

    add({ "drag", "Drag",
          "Press on one target, move to another (or by dx/dy) and release: moves clips, knobs (vertical drag), sliders, blocks of the chain.",
          schema::object({ { "from", target("Where the press starts.") },
                           { "to", target("Where it is released.") },
                           { "dx", schema::integer("Instead of to: pixels to the right.") },
                           { "dy", schema::integer("Instead of to: pixels down.") },
                           { "steps", schema::integer("Intermediate moves (default 12).") },
                           { "button", schema::string("Mouse button.", { "left", "right", "middle" }) },
                           { "modifiers", schema::array(schema::string("", { "mod", "ctrl", "cmd", "shift", "alt" }), "Keys held.") },
                           { "wait_ms", schema::integer("Time to react (default 200).") } }, { "from" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto from = ui::resolve(arguments.getProperty("from", {}), anchorLookup);
              if (! from.ok())
              {
                  reply(ToolResult::error("from: " + from.error));
                  return;
              }
              auto to = from.point + juce::Point<int> { static_cast<int>(arguments.getProperty("dx", 0)), static_cast<int>(arguments.getProperty("dy", 0)) };
              if (const auto toArgument = arguments.getProperty("to", {}); toArgument.isObject())
              {
                  const auto found = ui::resolve(toArgument, anchorLookup);
                  if (! found.ok())
                  {
                      reply(ToolResult::error("to: " + found.error));
                      return;
                  }
                  to = found.point;
              }
              if (! ui::drag(from.point, to, static_cast<int>(arguments.getProperty("steps", 12)), buttonFrom(arguments.getProperty("button", "left")),
                             modifiersFrom(arguments.getProperty("modifiers", {}))))
              {
                  reply(ToolResult::error("Nothing of the app at " + from.point.toString()));
                  return;
              }
              replyAfter(static_cast<int>(arguments.getProperty("wait_ms", 200)), std::move(reply), [from, to]
              { return object({ { "dragged", from.description }, { "from", from.point.toString() }, { "to", to.toString() } }); });
          } });

    add({ "scroll", "Mouse wheel",
          "Turns the mouse wheel over a target (scrolls lists and the timeline; with modifiers e.g. zooms).",
          schema::object({ { "target", target("Where the pointer is.") },
                           { "dy", schema::number("Wheel steps down (negative: up); 1 is one notch.") },
                           { "dx", schema::number("Sideways.") },
                           { "modifiers", schema::array(schema::string("", { "mod", "ctrl", "cmd", "shift", "alt" }), "Keys held.") } }, { "target" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto found = ui::resolve(arguments.getProperty("target", {}), anchorLookup);
              if (! found.ok())
              {
                  reply(ToolResult::error(found.error));
                  return;
              }
              // JUCE: positive deltaY scrolls up; one notch is about 0.14.
              const auto notch = 0.14f;
              ui::wheel(found.point, -notch * static_cast<float>(static_cast<double>(arguments.getProperty("dx", 0.0))),
                        -notch * static_cast<float>(static_cast<double>(arguments.getProperty("dy", 0.0))), modifiersFrom(arguments.getProperty("modifiers", {})));
              replyAfter(100, std::move(reply), [found] { return object({ { "scrolled", found.description } }); });
          } });

    add({ "hover", "Move the pointer",
          "Moves the pointer over a target without pressing (tooltips, hover states).",
          schema::object({ { "target", target("Where to.") } }, { "target" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto found = ui::resolve(arguments.getProperty("target", {}), anchorLookup);
              if (! found.ok() || ! ui::hover(found.point))
              {
                  reply(ToolResult::error(found.ok() ? "Nothing of the app there." : found.error));
                  return;
              }
              replyAfter(100, std::move(reply), [found] { return object({ { "over", found.description } }); });
          } });

    add({ "press_key", "Keys",
          "Presses keys as from the keyboard: to the focused control, else up to the app's shortcuts (list_commands shows them). "
          "Syntax: \"space\", \"mod+s\", \"shift+tab\", \"ctrl+alt+left\", \"f5\", \"escape\"; mod is Cmd on macOS and Ctrl elsewhere. "
          "A target is clicked first to give it the focus.",
          schema::object({ { "keys", schema::any("One key combination or an array of them, pressed in order.") },
                           { "target", target("Clicked first (focus).") },
                           { "wait_ms", schema::integer("Time to react (default 150).") } }, { "keys" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              if (const auto targetArgument = arguments.getProperty("target", {}); targetArgument.isObject())
              {
                  const auto found = ui::resolve(targetArgument, anchorLookup);
                  if (! found.ok())
                  {
                      reply(ToolResult::error(found.error));
                      return;
                  }
                  ui::click(found.point, ui::Button::left, 1, {});
              }
              juce::StringArray combos;
              if (const auto* list = arguments.getProperty("keys", {}).getArray())
                  for (const auto& entry : *list)
                      combos.add(entry.toString());
              else
                  combos.add(arguments.getProperty("keys", {}).toString());
              juce::Array<juce::var> pressed;
              for (const auto& combo : combos)
              {
                  juce::String error;
                  const auto key = ui::parseKey(combo, error);
                  if (! key.has_value())
                  {
                      reply(ToolResult::error(error));
                      return;
                  }
                  pressed.add(object({ { "key", combo }, { "used", ui::pressKey(*key) } }));
              }
              replyAfter(static_cast<int>(arguments.getProperty("wait_ms", 150)), std::move(reply), [pressed] { return object({ { "pressed", pressed } }); });
          } });

    add({ "type_text", "Type text",
          "Types text into a text field (target is clicked first; without one, into the focused field). replace=true clears the field first; "
          "submit=true presses Enter afterwards.",
          schema::object({ { "text", schema::string("The text.") },
                           { "target", target("The field.") },
                           { "replace", schema::boolean("Clear the field first.") },
                           { "submit", schema::boolean("Press Enter afterwards.") } }, { "text" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              if (const auto targetArgument = arguments.getProperty("target", {}); targetArgument.isObject())
              {
                  const auto found = ui::resolve(targetArgument, anchorLookup);
                  if (! found.ok())
                  {
                      reply(ToolResult::error(found.error));
                      return;
                  }
                  ui::click(found.point, ui::Button::left, 1, {});
                  // A label edits on click (or double click): its field appears now.
                  if (found.component != nullptr)
                      if (auto* label = dynamic_cast<juce::Label*>(found.component); label != nullptr && ! label->isBeingEdited())
                          label->showEditor();
              }
              auto* focused = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent());
              if (static_cast<bool>(arguments.getProperty("replace", false)) && focused != nullptr)
                  focused->clear();
              const auto typed = ui::typeText(arguments.getProperty("text", {}).toString());
              if (static_cast<bool>(arguments.getProperty("submit", false)))
                  ui::pressKey(juce::KeyPress(juce::KeyPress::returnKey));
              const auto focusText = focused != nullptr ? focused->getText() : juce::String();
              replyAfter(150, std::move(reply), [typed, focusText, hadField = focused != nullptr]
              { return object({ { "typed", typed }, { "into_field", hadField }, { "field_text", focusText } }); });
          } });

    add({ "set_value", "Set a control's value",
          "Sets a control directly, as its own change would: slider or knob (number), choice box (item text or 1-based number), "
          "toggle (true/false: clicked when it differs), text field or label (text). For exact values where dragging is imprecise.",
          schema::object({ { "target", target("The control (or a component containing one).") },
                           { "value", schema::any("Number, text or boolean.") } }, { "target", "value" }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              const auto found = ui::resolve(arguments.getProperty("target", {}), anchorLookup);
              if (! found.ok() || found.component == nullptr)
              {
                  reply(ToolResult::error(found.ok() ? "The target is not a control." : found.error));
                  return;
              }
              const auto value = arguments.getProperty("value", {});
              // The control itself, or the first of its kind inside it (a knob holds its slider).
              std::function<juce::Component*(juce::Component*, const std::function<bool(juce::Component*)>&)> inside =
                  [&inside](juce::Component* component, const std::function<bool(juce::Component*)>& test) -> juce::Component*
              {
                  if (test(component))
                      return component;
                  for (auto* child : component->getChildren())
                      if (auto* found = inside(child, test))
                          return found;
                  return nullptr;
              };
              juce::String done;
              auto* root = found.component;
              if (auto* slider = dynamic_cast<juce::Slider*>(inside(root, [](auto* c) { return dynamic_cast<juce::Slider*>(c) != nullptr; })))
              {
                  slider->setValue(static_cast<double>(value), juce::sendNotificationSync);
                  done = "slider " + juce::String(slider->getValue());
              }
              else if (auto* box = dynamic_cast<juce::ComboBox*>(inside(root, [](auto* c) { return dynamic_cast<juce::ComboBox*>(c) != nullptr; })))
              {
                  auto chosen = -1;
                  for (int item = 0; item < box->getNumItems(); ++item)
                      if (box->getItemText(item) == value.toString())
                          chosen = item;
                  if (chosen < 0)
                      for (int item = 0; item < box->getNumItems(); ++item)
                          if (box->getItemText(item).containsIgnoreCase(value.toString()))
                          {
                              chosen = item;
                              break;
                          }
                  if (chosen < 0 && (value.isInt() || value.isDouble()))
                      chosen = static_cast<int>(value) - 1;
                  if (! juce::isPositiveAndBelow(chosen, box->getNumItems()))
                  {
                      juce::StringArray items;
                      for (int item = 0; item < box->getNumItems(); ++item)
                          items.add(box->getItemText(item));
                      reply(ToolResult::error("No item \"" + value.toString() + "\"; items: " + items.joinIntoString(" | ")));
                      return;
                  }
                  box->setSelectedItemIndex(chosen, juce::sendNotificationSync);
                  done = "choice " + box->getText();
              }
              else if (auto* editor = dynamic_cast<juce::TextEditor*>(inside(root, [](auto* c) { return dynamic_cast<juce::TextEditor*>(c) != nullptr; })))
              {
                  editor->setText(value.toString(), true);
                  done = "text " + editor->getText();
              }
              else if (auto* button = dynamic_cast<juce::Button*>(root); button != nullptr && value.isBool())
              {
                  if (button->getToggleState() != static_cast<bool>(value))
                      ui::click(button->getScreenBounds().getCentre(), ui::Button::left, 1, {});
                  done = juce::String("toggle ") + (button->getToggleState() ? "on" : "off");
              }
              else if (auto* label = dynamic_cast<juce::Label*>(inside(root, [](auto* c) { return dynamic_cast<juce::Label*>(c) != nullptr; })))
              {
                  label->setText(value.toString(), juce::sendNotificationSync);
                  done = "label " + label->getText();
              }
              else if (auto* handler = root->getAccessibilityHandler(); handler != nullptr && handler->getValueInterface() != nullptr
                                                                        && ! handler->getValueInterface()->isReadOnly())
              {
                  auto* valueInterface = handler->getValueInterface();
                  if (value.isInt() || value.isDouble())
                      valueInterface->setValue(static_cast<double>(value));
                  else
                      valueInterface->setValueAsString(value.toString());
                  done = "value " + valueInterface->getCurrentValueAsString();
              }
              else
              {
                  reply(ToolResult::error("No settable control in " + found.description + " (" + ui::typeName(*root) + ")."));
                  return;
              }
              replyAfter(150, std::move(reply), [found, done] { return object({ { "target", found.description }, { "now", done } }); });
          } });

    add({ "dismiss", "Close menus and extra windows",
          "Closes open menus; with windows=true also every window but the main one (plugin windows, editors). "
          "A modal message box is answered with its button that has the given text, else closed.",
          schema::object({ { "windows", schema::boolean("Also close every other window.") },
                           { "button", schema::string("For a message box: the text of the button to press.") } }),
          [anchorLookup](const juce::var& arguments, Reply reply)
          {
              juce::PopupMenu::dismissAllActiveMenus();
              juce::StringArray closed;
              if (const auto buttonText = arguments.getProperty("button", {}).toString(); buttonText.isNotEmpty())
              {
                  const auto found = ui::resolve(object({ { "text", buttonText }, { "role", "button" } }), anchorLookup);
                  if (! found.ok())
                  {
                      reply(ToolResult::error(found.error));
                      return;
                  }
                  ui::click(found.point, ui::Button::left, 1, {});
                  closed.add("pressed " + buttonText);
              }
              if (static_cast<bool>(arguments.getProperty("windows", false)))
              {
                  std::vector<juce::Component::SafePointer<juce::Component>> others;
                  const auto all = ui::windows();
                  for (size_t index = 1; index < all.size(); ++index)
                      others.emplace_back(all[index]);
                  for (auto& window : others)
                  {
                      if (window == nullptr)
                          continue;
                      closed.add(window->getName());
                      if (auto* document = dynamic_cast<juce::DocumentWindow*>(window.getComponent()))
                          document->closeButtonPressed();
                      else if (window->isCurrentlyModal(false))
                          window->exitModalState(0);
                  }
              }
              replyAfter(150, std::move(reply), [closed] { return object({ { "closed", strings(closed) } }); });
          } });

    //==========================================================================
    // The app's own operations
    add({ "list_commands", "Keyboard commands",
          "Every command of the app with id, name, category, keys and whether it is active now.",
          schema::object({}),
          [self](const juce::var&, Reply reply)
          {
              juce::Array<juce::var> list;
              for (const auto& definition : nam::ui::commandDefinitions())
              {
                  juce::ApplicationCommandInfo info(definition.id);
                  self->getCommandInfo(definition.id, info);
                  juce::StringArray keys;
                  for (const auto& key : self->commandManager.getKeyMappings()->getKeyPressesAssignedToCommand(definition.id))
                      keys.add(key.getTextDescription());
                  list.add(object({ { "id", juce::String::toHexString(definition.id) }, { "name", juce::String::fromUTF8(definition.name) },
                                    { "category", juce::String::fromUTF8(definition.category) },
                                    { "description", juce::String::fromUTF8(definition.description) }, { "keys", strings(keys) },
                                    { "active", (info.flags & juce::ApplicationCommandInfo::isDisabled) == 0 } }));
              }
              reply(ToolResult::data(object({ { "commands", list } })));
          },
          true });

    add({ "run_command", "Run a command",
          "Runs an app command by id (hex from list_commands) or name, as its shortcut would.",
          schema::object({ { "command", schema::string("Hex id (\"2001\") or name (\"Wiedergabe/Stopp\").") },
                           { "wait_ms", schema::integer("Time to react (default 200).") } }, { "command" }),
          [self](const juce::var& arguments, Reply reply)
          {
              const auto wanted = arguments.getProperty("command", {}).toString();
              juce::CommandID id = 0;
              for (const auto& definition : nam::ui::commandDefinitions())
                  if (juce::String::toHexString(definition.id).equalsIgnoreCase(wanted.trimCharactersAtStart("0x"))
                      || juce::String::fromUTF8(definition.name).equalsIgnoreCase(wanted))
                      id = definition.id;
              if (id == 0)
              {
                  reply(ToolResult::error("Unknown command \"" + wanted + "\" (list_commands)."));
                  return;
              }
              const auto ran = self->commandManager.invokeDirectly(id, false);
              replyAfter(static_cast<int>(arguments.getProperty("wait_ms", 200)), std::move(reply), [ran, wanted] { return object({ { "command", wanted }, { "ran", ran } }); });
          } });

    add({ "navigate", "Navigate",
          "Runs navigation actions of the tutorial catalog: \"view:rig\", \"view:arrangement\", \"view:library\", \"open:block:drive\", "
          "\"open:jamTrack\", \"menu:addTrack\" ... (list_catalog section=actions shows them; the runtime form is verb:prefix+value). "
          "They only open views, windows and menus, they never change project or sound.",
          schema::object({ { "action", schema::string("One action.") },
                           { "actions", schema::array(schema::string(""), "Several, in order.") },
                           { "wait_ms", schema::integer("Time to react (default 250).") } }),
          [](const juce::var& arguments, Reply reply)
          {
              juce::StringArray actions;
              if (const auto* list = arguments.getProperty("actions", {}).getArray())
                  for (const auto& entry : *list)
                      actions.add(entry.toString());
              if (const auto one = arguments.getProperty("action", {}).toString(); one.isNotEmpty())
                  actions.add(one);
              juce::Array<juce::var> results;
              auto failed = false;
              for (const auto& action : actions)
              {
                  const auto ran = tutorial::actions().run(action);
                  failed = failed || ! ran;
                  results.add(object({ { "action", action }, { "ran", ran } }));
              }
              if (failed)
              {
                  reply(ToolResult::error("Not run: " + juce::JSON::toString(results, true) + " (unknown action or not possible now)."));
                  return;
              }
              replyAfter(static_cast<int>(arguments.getProperty("wait_ms", 250)), std::move(reply), [results] { return object({ { "actions", results } }); });
          } });

    add({ "transport", "Play, stop, record, locate, tempo",
          "Transport of the arrangement: play, stop, toggle_play, record (toggle), locate to a bar, set tempo or loop.",
          schema::object({ { "action", schema::string("What to do.", { "play", "stop", "toggle_play", "record", "locate", "tempo", "loop" }) },
                           { "bar", schema::number("locate: 1-based bar (fractions allowed); loop: first bar.") },
                           { "bars", schema::number("loop: length in bars (0 switches the loop off).") },
                           { "bpm", schema::number("tempo: beats per minute.") },
                           { "beats_per_bar", schema::integer("tempo: time signature numerator.") },
                           { "beat_unit", schema::integer("tempo: time signature denominator.") } }, { "action" }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& controller = self->arrangementController;
              const auto action = arguments.getProperty("action", {}).toString();
              const auto grid = controller.grid();
              const auto barToSamples = [&grid](double bar) { return static_cast<juce::int64>(std::llround((bar - 1.0) * grid.samplesPerBar())); };
              if (action == "play" && ! controller.engine().isPlaying())
                  controller.togglePlay();
              else if (action == "stop")
                  controller.stop();
              else if (action == "toggle_play")
                  controller.togglePlay();
              else if (action == "record")
                  controller.toggleRecord(self->arrangementView.selectedTrackIndex());
              else if (action == "locate")
                  controller.locate(std::max<juce::int64>(0, barToSamples(static_cast<double>(arguments.getProperty("bar", 1.0)))));
              else if (action == "tempo")
              {
                  const auto& state = controller.state();
                  controller.setTempo(static_cast<double>(arguments.getProperty("bpm", state.bpm)),
                                      static_cast<int>(arguments.getProperty("beats_per_bar", state.beatsPerBar)),
                                      static_cast<int>(arguments.getProperty("beat_unit", state.beatUnit)));
              }
              else if (action == "loop")
              {
                  const auto bars = static_cast<double>(arguments.getProperty("bars", 4.0));
                  const auto start = std::max<juce::int64>(0, barToSamples(static_cast<double>(arguments.getProperty("bar", 1.0))));
                  controller.setLoop(bars > 0.0, start, start + static_cast<juce::int64>(std::llround(bars * grid.samplesPerBar())));
              }
              else if (action != "play")
              {
                  reply(ToolResult::error("Unknown transport action " + action));
                  return;
              }
              replyAfter(150, std::move(reply), [self]
              {
                  if (self == nullptr)
                      return juce::var(new juce::DynamicObject());
                  const auto transport = self->tutorialProbe->transport();
                  return object({ { "playing", transport.playing }, { "recording", transport.recording },
                                  { "bar", 1.0 + static_cast<double>(transport.position) / self->arrangementController.grid().samplesPerBar() },
                                  { "tempo", self->arrangementController.state().bpm } });
              });
          } });

    add({ "project", "Projects: new, open, save, import, export, undo",
          "Project operations without file dialogs (native dialogs cannot be automated): new, open (path), save, save_as (path, "
          "collect_all copies the audio into the project), import_audio (files onto a track at a bar), export (path, format, stems), "
          "add_track (kind), undo, redo.",
          schema::object({ { "action", schema::string("What to do.", { "new", "open", "save", "save_as", "import_audio", "export", "add_track", "undo", "redo" }) },
                           { "path", schema::string("open, save_as, export: absolute path (export with stems: a folder).") },
                           { "collect_all", schema::boolean("save_as: copy every audio file into the project folder.") },
                           { "files", schema::array(schema::string(""), "import_audio: absolute paths.") },
                           { "track", schema::integer("import_audio: 1-based track (default: new track).") },
                           { "bar", schema::number("import_audio: 1-based bar (default 1).") },
                           { "format", schema::string("export: wav16, wav24, wav32Float, aiff24, flac24, oggVorbis, mp3, aacM4a, opus (default wav24).") },
                           { "stems", schema::boolean("export: one file per track into the folder path.") },
                           { "kind", schema::string("add_track: which kind.", { "audio", "drum", "midi", "return" }) },
                           { "name", schema::string("add_track: its name.") } }, { "action" }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& c = *self;
              auto& controller = c.arrangementController;
              const auto action = arguments.getProperty("action", {}).toString();
              const auto path = arguments.getProperty("path", {}).toString();
              const auto done = [&reply, &c](const juce::Result& result, juce::var extra = {})
              {
                  if (result.failed())
                  {
                      reply(ToolResult::error(result.getErrorMessage()));
                      return;
                  }
                  auto data = extra.isObject() ? extra : juce::var(new juce::DynamicObject());
                  data.getDynamicObject()->setProperty("project", c.arrangementController.projectFile().getFullPathName());
                  data.getDynamicObject()->setProperty("unsaved", c.arrangementController.hasUnsavedChanges());
                  reply(ToolResult::data(data));
              };
              const auto needPath = [&path, &reply]
              {
                  if (path.isEmpty() || ! juce::File::isAbsolutePath(path))
                  {
                      reply(ToolResult::error("\"path\" must be an absolute path."));
                      return false;
                  }
                  return true;
              };
              if (action == "new")
              {
                  c.arrangementView.autosave();
                  controller.newProject();
                  done(juce::Result::ok());
              }
              else if (action == "open")
              {
                  if (! needPath())
                      return;
                  c.arrangementView.autosave();
                  const auto result = controller.openProject(juce::File(path));
                  if (result.wasOk())
                      c.setArrangementVisible(true);
                  done(result);
              }
              else if (action == "save")
                  done(controller.projectFile() == juce::File() ? juce::Result::fail("The project has no file yet: use save_as.") : controller.save());
              else if (action == "save_as")
              {
                  if (needPath())
                      done(controller.saveAs(juce::File(path), static_cast<bool>(arguments.getProperty("collect_all", false))));
              }
              else if (action == "undo" || action == "redo")
                  done(juce::Result::ok(), object({ { "done", action == "undo" ? controller.undo() : controller.redo() } }));
              else if (action == "add_track")
              {
                  const auto kind = arguments.getProperty("kind", "audio").toString();
                  const auto name = arguments.getProperty("name", {}).toString();
                  juce::Uuid id;
                  if (kind == "drum")
                      id = controller.addDrumTrack(name);
                  else if (kind == "midi")
                      id = controller.addMidiTrack(name);
                  else if (kind == "return")
                      id = controller.addReturnTrack();
                  else
                      id = controller.addTrack(name.isNotEmpty() ? name : juce::String("Audio"), -1);
                  done(juce::Result::ok(), object({ { "track", id.toString() } }));
              }
              else if (action == "import_audio")
              {
                  juce::Array<juce::File> files;
                  if (const auto* list = arguments.getProperty("files", {}).getArray())
                      for (const auto& entry : *list)
                          files.add(juce::File(entry.toString()));
                  for (const auto& file : files)
                      if (! file.existsAsFile())
                      {
                          reply(ToolResult::error("No file " + file.getFullPathName()));
                          return;
                      }
                  if (files.isEmpty())
                  {
                      reply(ToolResult::error("\"files\" is empty."));
                      return;
                  }
                  const auto bar = static_cast<double>(arguments.getProperty("bar", 1.0));
                  const auto start = static_cast<juce::int64>(std::llround(juce::jmax(0.0, bar - 1.0) * controller.grid().samplesPerBar()));
                  // Decoding runs in the background: wait_for idle=true waits for it.
                  controller.importFiles(files, static_cast<int>(arguments.getProperty("track", 0)) - 1, start);
                  done(juce::Result::ok(), object({ { "importing", files.size() }, { "hint", "wait_for with idle=true waits until the clips are in." } }));
              }
              else if (action == "export")
              {
                  if (! needPath())
                      return;
                  auto format = daw::codecs::ExportFormat::wav24;
                  const auto wanted = arguments.getProperty("format", "wav24").toString();
                  static const std::map<juce::String, daw::codecs::ExportFormat> formats {
                      { "wav16", daw::codecs::ExportFormat::wav16 }, { "wav24", daw::codecs::ExportFormat::wav24 }, { "wav32Float", daw::codecs::ExportFormat::wav32Float },
                      { "aiff24", daw::codecs::ExportFormat::aiff24 }, { "flac24", daw::codecs::ExportFormat::flac24 }, { "oggVorbis", daw::codecs::ExportFormat::oggVorbis },
                      { "mp3", daw::codecs::ExportFormat::mp3 }, { "aacM4a", daw::codecs::ExportFormat::aacM4a }, { "opus", daw::codecs::ExportFormat::opus } };
                  if (const auto found = formats.find(wanted); found != formats.end())
                      format = found->second;
                  else
                  {
                      reply(ToolResult::error("Unknown format " + wanted));
                      return;
                  }
                  const juce::File target(path);
                  controller.exportAudio(target, format, static_cast<bool>(arguments.getProperty("stems", false)),
                                         [reply, target](juce::Result result)
                                         {
                                             if (result.failed())
                                                 reply(ToolResult::error(result.getErrorMessage()));
                                             else
                                                 reply(ToolResult::data(object({ { "exported", target.getFullPathName() },
                                                                                 { "bytes", target.existsAsFile() ? static_cast<juce::int64>(target.getSize()) : juce::int64 { 0 } } })));
                                         });
              }
              else
                  reply(ToolResult::error("Unknown project action " + action));
          },
          false, true, 120000 });

    add({ "get_sound", "The live sound in full",
          "The live rig's whole sound (amp, IR, every block's settings, the chain layout) as JSON: the properties set_sound takes.",
          schema::object({}),
          [self](const juce::var&, Reply reply)
          {
              reply(ToolResult::data(PresetManager::valueTreeToJson(self->captureSoundState(true).toValueTree())));
          },
          true });

    add({ "set_sound", "Change the live sound",
          "Applies sound properties to the live rig, e.g. {\"properties\": {\"driveBypassed\": false, \"driveAmount\": 0.7}} "
          "(names as get_sound returns them), or a whole sound from get_sound in \"sound\".",
          schema::object({ { "properties", schema::any("Top-level properties to change.") },
                           { "sound", schema::any("A whole sound as get_sound returns it.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto tree = self->captureSoundState(true).toValueTree();
              juce::String error;
              if (const auto whole = arguments.getProperty("sound", {}); whole.isObject())
              {
                  const auto parsed = PresetManager::valueTreeFromJson(whole, &error);
                  if (! parsed.has_value())
                  {
                      reply(ToolResult::error(error));
                      return;
                  }
                  tree = *parsed;
              }
              juce::StringArray unknown;
              if (auto* properties = arguments.getProperty("properties", {}).getDynamicObject())
                  for (const auto& property : properties->getProperties())
                  {
                      if (! tree.hasProperty(property.name))
                          unknown.add(property.name.toString());
                      tree.setProperty(property.name, property.value, nullptr);
                  }
              const auto sound = SoundState::fromValueTree(tree, &error);
              if (! sound.has_value())
              {
                  reply(ToolResult::error(error));
                  return;
              }
              self->applySoundState(*sound);
              auto data = object({ { "applied", true } });
              if (! unknown.isEmpty())
                  data.getDynamicObject()->setProperty("new_properties", strings(unknown));
              reply(ToolResult::data(data));
          } });

    add({ "import_models", "Import NAM models or IRs",
          "Imports .nam models or IR files (absolute paths) into the library, as the import dialog does; load=true puts the first one into the rig.",
          schema::object({ { "files", schema::array(schema::string(""), "Absolute paths.") },
                           { "kind", schema::string("What they are.", { "nam", "ir" }) },
                           { "load", schema::boolean("Load into the rig (default true).") } }, { "files", "kind" }),
          [self](const juce::var& arguments, Reply reply)
          {
              juce::Array<juce::File> files;
              if (const auto* list = arguments.getProperty("files", {}).getArray())
                  for (const auto& entry : *list)
                      if (juce::File file(entry.toString()); file.exists())
                          files.add(file);
                      else
                      {
                          reply(ToolResult::error("No file " + entry.toString()));
                          return;
                      }
              const auto nam = arguments.getProperty("kind", "nam").toString() != "ir";
              self->importModels(files, nam, static_cast<bool>(arguments.getProperty("load", true)));
              reply(ToolResult::data(object({ { "imported", files.size() }, { "models", static_cast<int>(self->namLibrary.items().size()) },
                                              { "irs", static_cast<int>(self->irLibrary.items().size()) } })));
          } });

    add({ "play_input", "Feed an audio file as guitar input",
          "Plays a WAV file looped into the rig in place of the instrument input (as tutorials' listening examples do); stop=true ends it. "
          "Useful on simulated devices to hear and record without a guitar.",
          schema::object({ { "file", schema::string("Absolute path of a WAV file.") },
                           { "as_is", schema::boolean("Bypass the rig (the file goes straight out).") },
                           { "stop", schema::boolean("Stop the playback and return to the instrument input.") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& host = *self->tutorialHost;
              if (static_cast<bool>(arguments.getProperty("stop", false)))
              {
                  if (host.stopInput)
                      host.stopInput();
                  reply(ToolResult::data(object({ { "playing", false } })));
                  return;
              }
              const juce::File file(arguments.getProperty("file", {}).toString());
              if (! file.existsAsFile() || host.playInput == nullptr || ! host.playInput(file, static_cast<bool>(arguments.getProperty("as_is", false))))
              {
                  reply(ToolResult::error("Cannot play " + file.getFullPathName()));
                  return;
              }
              reply(ToolResult::data(object({ { "playing", true }, { "file", file.getFullPathName() } })));
          } });

    add({ "tutorial", "Tutorials",
          "list the tutorials, start one (id like jamfoundry.rundgang, or a .tutorial.json path), stop the running one, or status "
          "(current goal and which are reached).",
          schema::object({ { "action", schema::string("What to do.", { "list", "start", "stop", "status" }) },
                           { "id", schema::string("start: tutorial id or absolute file path.") } }, { "action" }),
          [self](const juce::var& arguments, Reply reply)
          {
              auto& c = *self;
              const auto action = arguments.getProperty("action", {}).toString();
              if (action == "list")
              {
                  juce::Array<juce::var> list;
                  for (const auto& entry : c.tutorialManager->entries())
                      list.add(object({ { "id", entry.id }, { "title", entry.title }, { "chapter", entry.chapter }, { "minutes", entry.minutes },
                                        { "valid", entry.valid() }, { "file", entry.file.getFullPathName() } }));
                  reply(ToolResult::data(object({ { "tutorials", list } })));
                  return;
              }
              if (action == "start")
              {
                  const auto id = arguments.getProperty("id", {}).toString();
                  if (! id.endsWithIgnoreCase(tutorial::fileSuffix) && c.tutorialManager->find(id) == nullptr)
                  {
                      reply(ToolResult::error("Not started: no tutorial " + id + " (action=list shows them)."));
                      return;
                  }
                  if (id.endsWithIgnoreCase(tutorial::fileSuffix) && ! juce::File(id).existsAsFile())
                  {
                      reply(ToolResult::error("Not started: no file " + id));
                      return;
                  }
                  const auto started = id.endsWithIgnoreCase(tutorial::fileSuffix) ? c.startTutorialFile(juce::File(id)) : c.startTutorial(id);
                  if (! started)
                  {
                      reply(ToolResult::error("Not started: " + id + " (unknown, broken or its requirements are not met; a dialog may say why)."));
                      return;
                  }
              }
              else if (action == "stop")
                  c.tutorialHost->stop();
              else if (action != "status")
              {
                  reply(ToolResult::error("Unknown tutorial action " + action));
                  return;
              }
              replyAfter(action == "status" ? 0 : 400, std::move(reply), [self]
              {
                  if (self == nullptr || ! self->tutorialHost->isActive())
                      return object({ { "running", false } });
                  const auto& guide = self->tutorialHost->tutorialGuide();
                  juce::Array<juce::var> goals;
                  for (int index = 0; index < guide.numGoals(); ++index)
                      goals.add(object({ { "id", guide.tutorial().goals[static_cast<size_t>(index)].id },
                                         { "reached", guide.state(index) == tutorial::Guide::GoalState::reached },
                                         { "current", index == guide.currentGoal() } }));
                  return object({ { "running", true }, { "id", guide.tutorial().id }, { "title", guide.tutorial().title }, { "goals", goals } });
              });
          } });

    //==========================================================================
    // Waiting
    add({ "wait_for", "Wait for a state",
          "Waits until a condition holds (checked every 50 ms), then replies; an error after timeout_ms (default 5000). Conditions "
          "(all given must hold): anchor (on screen), gone (anchor not on screen), text (a control with this text shows), "
          "no_text, query {id, keys..., equals|not_equals}, idle (no background work: imports, renders, exports), window (title contains).",
          schema::object({ { "anchor", schema::string("This anchor shows.") },
                           { "gone", schema::string("This anchor does not show.") },
                           { "text", schema::string("A control with this text shows.") },
                           { "no_text", schema::string("No control with this text shows.") },
                           { "window", schema::string("A window whose title contains this is open.") },
                           { "query", schema::any("{\"id\": ..., keys..., \"equals\": value} or \"not_equals\".") },
                           { "idle", schema::boolean("No background work in the project.") },
                           { "ms", schema::integer("Just wait this long first.") },
                           { "timeout_ms", schema::integer("Give up after (default 5000, at most 600000).") } }),
          [self](const juce::var& arguments, Reply reply)
          {
              const auto started = juce::Time::getMillisecondCounterHiRes();
              const auto timeout = juce::jlimit(0, 600000, static_cast<int>(arguments.getProperty("timeout_ms", 5000)));
              const auto minimum = static_cast<double>(arguments.getProperty("ms", 0));
              auto check = std::make_shared<std::function<void()>>();
              *check = [self, arguments, reply, started, timeout, minimum, check]
              {
                  if (self == nullptr)
                  {
                      reply(ToolResult::error("The main window closed."));
                      return;
                  }
                  juce::StringArray unmet;
                  const auto elapsed = juce::Time::getMillisecondCounterHiRes() - started;
                  if (elapsed < minimum)
                      unmet.add("ms");
                  if (const auto anchor = arguments.getProperty("anchor", {}).toString(); anchor.isNotEmpty() && ! tutorial::anchors().isShowing(anchor))
                      unmet.add("anchor " + anchor);
                  if (const auto gone = arguments.getProperty("gone", {}).toString(); gone.isNotEmpty() && tutorial::anchors().isShowing(gone))
                      unmet.add("gone " + gone);
                  if (const auto text = arguments.getProperty("text", {}).toString(); text.isNotEmpty() && ui::findByText(text, false, {}, {}, -1).empty())
                      unmet.add("text " + text);
                  if (const auto text = arguments.getProperty("no_text", {}).toString(); text.isNotEmpty() && ! ui::findByText(text, false, {}, {}, -1).empty())
                      unmet.add("no_text " + text);
                  if (const auto title = arguments.getProperty("window", {}).toString(); title.isNotEmpty())
                  {
                      auto open = false;
                      for (auto* window : ui::windows())
                          open = open || window->getName().containsIgnoreCase(title);
                      if (! open)
                          unmet.add("window " + title);
                  }
                  if (static_cast<bool>(arguments.getProperty("idle", false))
                      && (self->arrangementController.pendingWork() > 0 || self->arrangementController.exportProgress() >= 0.0))
                      unmet.add("idle");
                  juce::var queryValue;
                  if (const auto query = arguments.getProperty("query", {}); query.isObject())
                  {
                      const auto* spec = tutorial::Catalog::instance().query(query.getProperty("id", {}).toString());
                      if (spec == nullptr)
                      {
                          reply(ToolResult::error("Unknown query " + query.getProperty("id", {}).toString()));
                          return;
                      }
                      static const std::map<juce::String, int> noEvents;
                      queryValue = spec->read(tutorial::Context(*self->tutorialProbe, noEvents), selectionFrom(query, spec->keys));
                      const auto same = [](const juce::var& a, const juce::var& b)
                      {
                          if ((a.isDouble() || a.isInt() || a.isInt64()) && (b.isDouble() || b.isInt() || b.isInt64()))
                              return std::abs(static_cast<double>(a) - static_cast<double>(b)) < 1.0e-6;
                          if (a.isBool() || b.isBool())
                              return static_cast<bool>(a) == static_cast<bool>(b) && ! a.isVoid() && ! b.isVoid();
                          return a.toString() == b.toString() && a.isVoid() == b.isVoid();
                      };
                      if (query.hasProperty("equals") && ! same(queryValue, query["equals"]))
                          unmet.add("query " + spec->id);
                      if (query.hasProperty("not_equals") && same(queryValue, query["not_equals"]))
                          unmet.add("query " + spec->id);
                      if (! query.hasProperty("equals") && ! query.hasProperty("not_equals") && queryValue.isVoid())
                          unmet.add("query " + spec->id);
                  }
                  if (unmet.isEmpty())
                  {
                      auto data = object({ { "ok", true }, { "waited_ms", juce::roundToInt(elapsed) } });
                      if (! queryValue.isVoid())
                          data.getDynamicObject()->setProperty("value", queryValue);
                      reply(ToolResult::data(data));
                      return;
                  }
                  if (elapsed >= timeout)
                  {
                      reply(ToolResult::error("Still not after " + juce::String(timeout) + " ms: " + unmet.joinIntoString(", ")
                                              + (queryValue.isVoid() ? juce::String() : " (value " + juce::JSON::toString(queryValue, true) + ")")));
                      return;
                  }
                  juce::Timer::callAfterDelay(50, [check] { (*check)(); });
              };
              (*check)();
          },
          true, false, 5000 });

    add({ "quit", "Quit the app",
          "Closes the app as its window's close button would (no questions in --mcp mode beyond the app's own); exit_code sets the process result.",
          schema::object({ { "exit_code", schema::integer("Process exit code (default 0).") } }),
          [](const juce::var& arguments, Reply reply)
          {
              const auto code = static_cast<int>(arguments.getProperty("exit_code", 0));
              reply(ToolResult::data(object({ { "quitting", true } })));
              // After the reply has left.
              juce::Timer::callAfterDelay(300, [code]
              {
                  if (auto* app = juce::JUCEApplicationBase::getInstance())
                  {
                      app->setApplicationReturnValue(code);
                      app->systemRequestedQuit();
                  }
              });
          },
          false, true });
}

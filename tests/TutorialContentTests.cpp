#include <juce_core/juce_core.h>

#include "ui/tutorial/GifDecoder.h"
#include "ui/tutorial/Guide.h"
#include "ui/tutorial/Markup.h"
#include "ui/tutorial/TutorialFormat.h"

namespace
{
using namespace tutorial;

struct QuietProbe final : Probe
{
    SoundState soundState;
    daw::ArrangementState state;
    juce::String view() const override { return "rig"; }
    const SoundState& sound() const override { return soundState; }
    const daw::ArrangementState& arrangement() const override { return state; }
    Transport transport() const override { return {}; }
    bool isShowing(const juce::String&) const override { return false; }
};

/** A GIF with two 2x1 frames: red, then green, the second after 200 ms. A third global colour is unused. */
juce::MemoryBlock twoFrameGif()
{
    juce::MemoryBlock gif;
    const auto put = [&](std::initializer_list<int> bytes)
    {
        for (const auto value : bytes)
        {
            const auto byte = static_cast<char>(value);
            gif.append(&byte, 1);
        }
    };
    gif.append("GIF89a", 6);
    put({ 2, 0, 1, 0, 0x81, 0, 0 });                         // 2x1, global table of 4 colours
    put({ 255, 0, 0,  0, 255, 0,  0, 0, 255,  255, 255, 255 }); // red, green, blue, white
    put({ 0x21, 0xf9, 4, 0x04, 10, 0, 0, 0 });               // graphic control: 100 ms, disposal 1
    put({ 0x2c, 0, 0, 0, 0, 2, 0, 1, 0, 0 });
    // LZW, minimum code size 2: clear(4), 0, 0, end(5) in 3-bit codes: 100 000 000 101
    put({ 2, 2, 0x04, 0x0a, 0 });
    put({ 0x21, 0xf9, 4, 0x04, 20, 0, 0, 0 });               // 200 ms
    put({ 0x2c, 0, 0, 0, 0, 2, 0, 1, 0, 0 });
    // clear(4), 1, 1, end(5)
    put({ 2, 2, 0x4c, 0x0a, 0 });
    put({ 0x3b });
    return gif;
}
} // namespace

class TutorialContentTests final : public juce::UnitTest
{
public:
    TutorialContentTests() : juce::UnitTest("Tutorial content", "Tutorial") {}

    void runTest() override
    {
        marks();
        gif();
        confirmedGoals();
        fileFields();
        translatedLinks();
        practiceProjects();
    }

private:
    static juce::String tutorialJson(const juce::String& goals)
    {
        return R"({"format":1,"catalog":1,"author":{"id":"x","name":"Autor"},"id":"t","description":"D","minutes":5,"difficulty":"beginner","version":1,"keepsProgressFrom":1,"language":"de","title":"T","chapter":"C","order":1,"intro":"I","outro":"O",)"
               R"("offer":"never","practice":{"project":{"from":"current"},"sound":{"from":"current"}},)"
               R"("nudge":{"tipAfterSeconds":30,"showMeAfterSeconds":60,"missedClicks":3},"goals":[)" + goals + "]}";
    }
    static juce::String goalJson(const juce::String& more = {}, const juce::String& done = R"({"type":"never"})", const juce::String& text = "X")
    {
        return R"({"id":"a","title":"G","text":")" + text + R"(","optional":false,"baseline":"tutorialStart","tips":["t"],"done":)" + done + more + "}";
    }
    /** The practice projects of A2-A9 (--tutorial-build-projects): each one is a valid start
        state with its sound, all its audio in its folder, and holds the stand of the song it should. */
    void practiceProjects()
    {
        beginTest("The practice projects of the song are complete");
        const auto tutorials = juce::File(JAMFOUNDRY_RESOURCES_DIR).getChildFile("tutorials");
        const std::pair<const char*, const char*> stands[] {
            { "akkorde", "Gitarre (Rig)|DI / Mikro" },
            { "band", "" },
            { "takes", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)" },
            { "groove", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)" },
            { "midi", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)" },
            { "mischen", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)|Gitarre" },
            { "export", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)|Gitarre|Return A" },
            { "ueben", "Gitarre (Rig)|DI / Mikro" },
            { "schneller", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)|Gitarre" },
            { "leistung", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)|Gitarre" },
            { "projekte", "Drums (Rock)|E-Bass (Akkorde)|Rhythmusgitarre L (Akkorde)|Rhythmusgitarre R (Akkorde)|Gitarre|Return A" },
        };
        for (const auto& [id, names] : stands)
        {
            LoadOptions options;
            options.folder = tutorials.getChildFile(id);
            const auto json = tutorialJson(goalJson()).replace(R"("catalog":1)", R"("catalog":2)")
                                  .replace(R"("practice":{"project":{"from":"current"},"sound":{"from":"current"}})",
                                           R"("practice":{"project":{"from":"file","file":"uebung/Abendlicht.tonproj"},"sound":{"from":"project"}})");
            const auto loaded = parseTutorial(json, Catalog::instance(), options);
            juce::StringArray found;
            for (const auto& d : loaded.diagnostics)
                if (d.severity == Diagnostic::Severity::error)
                    found.add(d.code + ": " + d.message);
            expect(found.isEmpty(), juce::String(id) + ": " + found.joinIntoString(", "));

            const auto xml = juce::XmlDocument::parse(options.folder.getChildFile("uebung/Abendlicht.tonproj"));
            expect(xml != nullptr, id);
            if (xml == nullptr)
                continue;
            const auto project = juce::ValueTree::fromXml(*xml);
            expectEquals(static_cast<double>(project.getProperty("bpm")), 96.0, id);
            juce::StringArray tracks;
            for (const auto& track : project)
                if (track.hasType("Track"))
                    tracks.add(track.getProperty("name").toString());
            expectEquals(tracks.joinIntoString("|"), juce::String(names), id);
            const auto parts = project.getChildWithName("ChordSections").getNumChildren();
            expectEquals(parts, juce::String(id) == "akkorde" || juce::String(id) == "ueben" ? 0 : 3, id);
            expectEquals(project.getProperty("loopEnabled").toString(), juce::String(juce::String(id) == "takes" ? "1" : "0"), id);
        }
    }
    static bool has(const Loaded& loaded, const juce::String& code, const juce::String& path)
    {
        return std::any_of(loaded.diagnostics.begin(), loaded.diagnostics.end(), [&](const Diagnostic& d) { return d.code == code && d.path == path; });
    }
    void expectProblem(const juce::String& json, const juce::String& code, const juce::String& path, const LoadOptions& options = {})
    {
        const auto loaded = parseTutorial(json, Catalog::instance(), options);
        juce::StringArray found;
        for (const auto& d : loaded.diagnostics)
            found.add(d.code + "@" + d.path);
        expect(! loaded.ok() && has(loaded, code, path), "expected " + code + "@" + path + ", got " + found.joinIntoString(", "));
    }

    void marks()
    {
        beginTest("Marks: bold, italic, links, paragraphs and lists");
        const auto parsed = markup::parse("Das ist **fett** und *kursiv* mit [Link](https://example.org/a?b=1).\n\nZweiter Absatz.\n- eins\n- *zwei*");
        expect(parsed.ok(), parsed.error);
        expectEquals(static_cast<int>(parsed.blocks.size()), 4);
        if (parsed.blocks.size() == 4)
        {
            expect(! parsed.blocks[0].bullet && parsed.blocks[2].bullet && parsed.blocks[3].bullet);
            const auto& spans = parsed.blocks[0].spans;
            expect(spans.size() == 7 && spans[1].bold && ! spans[1].italic && spans[3].italic && spans[5].url == "https://example.org/a?b=1");
            expect(parsed.blocks[3].spans.front().italic);
        }
        expect(markup::links("a [x](https://a.de) b [y](https://b.de)") == juce::StringArray({ "https://a.de", "https://b.de" }));
        expectEquals(markup::plain("**a** *b*\n\n- c\n- d"), juce::String("a b\n\n") + juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 c\n\xe2\x80\xa2 d")));
        expect(markup::parse("2 \\* 3 und \\[x]").ok() && markup::plain("2 \\* 3 und \\[x]") == "2 * 3 und [x]", "a backslash makes a mark literal");
        expect(markup::parse("Nur Text, ] und ) und _ bleiben Text.").ok());

        for (const auto* broken : { "**offen", "*offen", "a **b* c", "[Text](http://x.de)", "[Text](https://)", "[Text](https://a b)", "[Text](https://x.de", "[Text] (https://x.de)",
                                    "[](https://x.de)", "[a*b*](https://x.de)", "2 * 3" })
            expect(! markup::parse(broken).ok(), juce::String("invalid: ") + broken);
    }

    void gif()
    {
        beginTest("The GIF decoder reads frames, colours and delays");
        const auto data = twoFrameGif();
        juce::String error;
        const auto animation = decodeGif(data.getData(), data.getSize(), &error);
        expect(animation != nullptr, error);
        if (animation != nullptr)
        {
            expectEquals(animation->width, 2);
            expectEquals(animation->height, 1);
            expectEquals(static_cast<int>(animation->frames.size()), 2);
            expectEquals(animation->frames[0].delayMs, 100);
            expectEquals(animation->frames[1].delayMs, 200);
            const auto pixel = [&](int frame, int x) { return animation->frames[static_cast<size_t>(frame)].image.getPixelAt(x, 0); };
            expect(pixel(0, 0) == juce::Colour(255, 0, 0) && pixel(0, 1) == juce::Colour(255, 0, 0), "first frame red");
            expect(pixel(1, 0) == juce::Colour(0, 255, 0) && pixel(1, 1) == juce::Colour(0, 255, 0), "second frame green");
            expectEquals(animation->totalMs(), 300);
            expectEquals(animation->frameAt(0), 0);
            expectEquals(animation->frameAt(99), 0);
            expectEquals(animation->frameAt(100), 1);
            expectEquals(animation->frameAt(299), 1);
            expectEquals(animation->frameAt(300), 0, "it loops");
        }
        beginTest("The GIF decoder refuses broken files without crashing");
        expect(decodeGif("GIF89", 5, &error) == nullptr && error.isNotEmpty());
        expect(decodeGif("PNG89a\x01\x00\x01\x00", 12, &error) == nullptr);
        for (size_t cut = 0; cut < 48; ++cut) // the first picture is complete at byte 48
            expect(decodeGif(data.getData(), cut) == nullptr, "truncated at " + juce::String(static_cast<int>(cut)));
        auto big = twoFrameGif();
        big[6] = 0; big[7] = 0x20; // 8192 wide
        expect(decodeGif(big.getData(), big.getSize(), &error) == nullptr, "too large");
    }

    void confirmedGoals()
    {
        beginTest("A confirmed goal is reached by \"Weiter\" and by nothing else");
        const auto loaded = parseTutorial(tutorialJson(goalJson(R"(,"reached":"Gut **gemacht**.")", R"({"type":"confirmed"})")
                                                       + "," + goalJson(R"(,"reached":"x")").replace(R"("id":"a")", R"("id":"b")")));
        expect(loaded.ok());
        if (! loaded.ok())
            return;
        expect(loaded.tutorial->goals[0].confirmed && ! loaded.tutorial->goals[1].confirmed);
        expectEquals(loaded.tutorial->goals[0].reachedText, juce::String("Gut **gemacht**."));
        expect(! std::any_of(loaded.diagnostics.begin(), loaded.diagnostics.end(), [](const Diagnostic& d) { return d.code == "noSolution" && d.path == "/goals/0"; }),
               "a confirmed goal needs no solution");
        QuietProbe probe;
        Guide guide;
        guide.start(*loaded.tutorial, probe);
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 0);
        expect(guide.confirmGoal(probe), "the current goal is confirmed");
        expectEquals(guide.currentGoal(), 1);
        {
            const auto progress = guide.progress();
            expect(progress.reached == juce::StringArray { "a" } && progress.currentGoal == "b", "a confirmed goal is part of the saved state (and so of a checkpoint)");
        }
        expect(guide.state(0) == Guide::GoalState::reached && guide.lastReached() == 0);
        expect(! guide.confirmGoal(probe), "an ordinary goal is not reached by Weiter");
        expectEquals(guide.currentGoal(), 1);

        expectProblem(tutorialJson(goalJson({}, R"({"type":"all","of":[{"type":"confirmed"},{"type":"never"}]})")), "invalidValue", "/goals/0/done/of/0/type");
        expectProblem(tutorialJson(goalJson(R"(,"lostIf":{"type":"confirmed"})")), "invalidValue", "/goals/0/lostIf/type");
        expectProblem(tutorialJson(goalJson(R"(,"requires":[{"check":{"type":"confirmed"},"reason":"r"}])")), "invalidValue", "/goals/0/requires/0/check/type");
        expectProblem(tutorialJson(goalJson({}, R"({"type":"confirmed","x":1})")), "unknownField", "/goals/0/done/x");
    }

    void fileFields()
    {
        beginTest("Marks in texts, listen modes, step images and videos are checked");
        expectProblem(tutorialJson(goalJson({}, R"({"type":"never"})", "Ein **offener Text")), "invalidMarkup", "/goals/0/text");
        expectProblem(tutorialJson(goalJson(R"j(,"reached":"[x](http://a.de)")j")), "invalidMarkup", "/goals/0/reached");
        expectProblem(tutorialJson(goalJson(R"(,"steps":[{"say":"Das *hier","advance":{"on":"next"}}])")), "invalidMarkup", "/goals/0/steps/0/say");
        expectProblem(tutorialJson(goalJson().replace(R"("tips":["t"])", R"("tips":["[a](https://x.de"])")), "invalidMarkup", "/goals/0/tips/0");
        expectProblem(tutorialJson(goalJson()).replace(R"("intro":"I")", R"("intro":"*I")"), "invalidMarkup", "/intro");
        expectProblem(tutorialJson(goalJson()).replace(R"("description":"D")", R"("description":"**D")"), "invalidMarkup", "/description");
        expect(parseTutorial(tutorialJson(goalJson()).replace(R"("name":"Autor")", R"("name":"A*B")")).ok(), "author.name is plain text");
        expectEquals(markup::plain("Ein **Test** mit [Link](https://example.org)."), juce::String("Ein Test mit Link."));
        expect(parseTutorial(tutorialJson(goalJson({}, R"({"type":"never"})", "**fett**, [Link](https://example.org) und\\n- Liste"))).ok());

        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialContent");
        folder.deleteRecursively();
        folder.createDirectory();
        const auto data = twoFrameGif();
        expect(folder.getChildFile("anim.gif").replaceWithData(data.getData(), data.getSize()));
        folder.getChildFile("riff.wav").create();
        folder.getChildFile("poster.png").create();
        folder.getChildFile("film.mp4").create();
        folder.getChildFile("kaputt.gif").replaceWithText("GIF89a nope");
        LoadOptions options;
        options.folder = folder;

        const auto media = tutorialJson(goalJson(
            R"(,"image":{"file":"anim.gif","alt":"Ein Bild"},"video":{"file":"film.mp4","alt":"Ein Film","poster":"poster.png"})"
            R"(,"listen":[{"label":"A","file":"riff.wav","play":"asIs"},{"label":"B","file":"riff.wav","play":"throughRig"}])"
            R"(,"steps":[{"say":"S","advance":{"on":"next"},"image":{"file":"anim.gif","alt":"Schritt"},"video":{"file":"film.mp4","alt":"V","poster":"poster.png"}}])"));
        const auto loaded = parseTutorial(media, Catalog::instance(), options);
        juce::StringArray found;
        for (const auto& d : loaded.diagnostics)
            found.add(d.code + "@" + d.path);
        expect(loaded.ok(), found.joinIntoString(", "));
        if (loaded.ok())
        {
            const auto& goal = loaded.tutorial->goals[0];
            expect(goal.image == folder.getChildFile("anim.gif") && goal.imageText == "Ein Bild");
            expect(goal.video.file == folder.getChildFile("film.mp4") && goal.video.poster == folder.getChildFile("poster.png") && goal.video.alt == "Ein Film");
            expect(goal.listen.size() == 2 && goal.listen[0].asIs && ! goal.listen[1].asIs);
            const auto& step = goal.walkthrough[0];
            expect(step.image == folder.getChildFile("anim.gif") && step.imageText == "Schritt" && ! step.video.isEmpty());
        }
        expectProblem(media.replace(R"("play":"asIs")", R"("play":"loud")"), "invalidValue", "/goals/0/listen/0/play", options);
        expectProblem(media.replace(R"(,"play":"asIs")", ""), "missingField", "/goals/0/listen/0/play", options);
        expectProblem(media.replace("film.mp4", "film.avi"), "invalidValue", "/goals/0/video/file", options);
        expectProblem(media.replace(R"(,"poster":"poster.png"})", "}"), "missingField", "/goals/0/video/poster", options);
        expectProblem(media.replace("poster.png", "poster.gif"), "invalidValue", "/goals/0/video/poster", options);
        expectProblem(media.replace(R"("alt":"Ein Film",)", ""), "missingField", "/goals/0/video/alt", options);
        expectProblem(media.replace(R"("file":"anim.gif","alt":"Schritt")", R"("file":"nicht.gif","alt":"Schritt")"), "mediaNotFound", "/goals/0/steps/0/image/file", options);
        expectProblem(media.replace(R"("file":"anim.gif","alt":"Schritt")", R"("file":"kaputt.gif","alt":"Schritt")"), "invalidMedia", "/goals/0/steps/0/image/file", options);
        expectProblem(media.replace(R"("file":"anim.gif","alt":"Schritt")", R"("file":"anim.gif")"), "missingField", "/goals/0/steps/0/image/alt", options);
        // Animations, videos and recordings: up to 50 MB each (sparse files, nothing is read).
        for (const auto* name : { "big.gif", "big.mp4", "big.wav" })
        {
            juce::FileOutputStream out(folder.getChildFile(name));
            expect(out.openedOk() && out.setPosition(51 * 1024 * 1024) && out.writeByte(0));
        }
        expectProblem(media.replace("anim.gif", "big.gif"), "invalidValue", "/goals/0/image/file", options);
        expectProblem(media.replace("film.mp4", "big.mp4"), "invalidValue", "/goals/0/video/file", options);
        expectProblem(media.replace("riff.wav", "big.wav"), "invalidValue", "/goals/0/listen/0/file", options);
        folder.deleteRecursively();
    }

    void translatedLinks()
    {
        beginTest("A translation keeps the links of the original");
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialLinks");
        folder.deleteRecursively();
        folder.createDirectory();
        const auto file = folder.getChildFile("t.tutorial.json");
        file.replaceWithText(tutorialJson(goalJson({}, R"({"type":"never"})", "Siehe [Doku](https://example.org/doku).")));
        juce::var root;
        juce::JSON::parse(file.loadFileAsString(), root);
        const auto translate = [&](const juce::String& goalText)
        {
            juce::DynamicObject::Ptr entries(new juce::DynamicObject());
            for (const auto& pointer : textPointers(root))
                entries->setProperty(pointer, pointer == "/goals/0/text" ? goalText : "EN " + pointer);
            juce::DynamicObject::Ptr translation(new juce::DynamicObject());
            translation->setProperty("format", 1);
            translation->setProperty("translates", "x.t");
            translation->setProperty("version", 1);
            translation->setProperty("language", "en");
            translation->setProperty("texts", juce::var(entries.get()));
            translationFile(file, "en").replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            return loadTutorial(file, Catalog::instance(), "en");
        };
        expect(translate("See [docs](https://example.org/doku).").ok());
        const auto changed = translate("See [docs](https://example.org/other).");
        expect(! changed.ok() && has(changed, "linkMismatch", "/texts/~1goals~10~1text"));
        const auto removed = translate("See the docs.");
        expect(! removed.ok() && has(removed, "linkMismatch", "/texts/~1goals~10~1text"));
        folder.deleteRecursively();
    }
};

static TutorialContentTests tutorialContentTests;

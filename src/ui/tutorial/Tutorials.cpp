#include "Tutorials.h"

namespace tutorial
{
namespace
{
int returnTracks(const Context& context)
{
    const auto& tracks = context.arrangement().tracks;
    return static_cast<int>(std::count_if(tracks.begin(), tracks.end(), [](const daw::Track& track) { return track.isReturn(); }));
}
} // namespace

Tutorial tour()
{
    Tutorial tutorial;
    tutorial.id = "tour";
    tutorial.title = text("Rundgang");
    tutorial.intro = text("Ein kurzer Rundgang durch JamFoundry. Rechts steht, was zu tun ist. "
                          "Kommst du nicht weiter, hilft „Tipp“ – und „Zeig es mir“ führt dich Schritt für Schritt hin.");
    tutorial.outro = text("So funktionieren alle Tutorials: Ziel lesen, ausprobieren, bei Bedarf einen Tipp holen oder es dir zeigen lassen.");

    {
        Goal goal;
        goal.id = "arrangement";
        goal.title = text("Ins Arrangement wechseln");
        goal.text = text("Im Arrangement nimmst du auf, schreibst Akkorde und baust Songs. Das Rig läuft dabei weiter.");
        goal.tips = { text("Oben links in der Leiste stehen die drei Ansichten."),
                      text("Die Tab-Taste wechselt zwischen RIG und ARRANGEMENT.") };
        Hint tab;
        tab.anchor = "tabs/arrangement";
        tab.caption = text("Klick auf ARRANGEMENT – oder drück die Tab-Taste.");
        tab.advance = Advance::click;
        goal.walkthrough = { tab };
        goal.done = when::state([](const Context& context) { return context.view() == "arrangement"; });
        tutorial.goals.push_back(std::move(goal));
    }
    {
        Goal goal;
        goal.id = "drive";
        goal.title = text("Ein Pedal einschalten");
        goal.text = text("Im RIG steht die Signalkette: Jeder Block ist ein Effekt. Schalte den DRIVE-Block ein.");
        goal.tips = { text("Die Signalkette ist die Reihe von Blöcken im RIG, von links (Gitarre) nach rechts (Ausgang)."),
                      text("Die kleine Leuchte oben im Block schaltet ihn ein und aus; ein Klick auf den Block öffnet seine Regler.") };
        Hint block;
        block.anchor = "chain/drive";
        block.before = { "view:rig" };
        block.caption = text("Das ist DRIVE. Klick auf die Leuchte oben im Block, um ihn einzuschalten.");
        block.advance = Advance::condition;
        block.until = when::state([](const Context& context) { return ! context.sound().driveBypassed; });
        goal.walkthrough = { block };
        goal.done = when::state([](const Context& context) { return ! context.sound().driveBypassed; });
        tutorial.goals.push_back(std::move(goal));
    }
    {
        Goal goal;
        goal.id = "return";
        goal.title = text("Eine Hall-Spur anlegen");
        goal.text = text("Eine Return-Spur ist ein gemeinsamer Hall oder Delay: Jede Spur schickt über SEND so viel hinein, wie sie mag.");
        goal.tips = { text("Neue Spuren legst du im Arrangement mit „+ Spur“ an."),
                      text("Im Menü von „+ Spur“ steht ganz unten „Return-Spur“.") };
        Hint add;
        add.anchor = "arrangement.addTrack";
        add.before = { "view:arrangement" };
        add.caption = text("Klick auf „+ Spur“.");
        add.advance = Advance::click;
        Hint entry;
        entry.anchor = "menu:Return-Spur";
        entry.before = { "menu:addTrack" };
        entry.caption = text("Wähle „Return-Spur“.");
        entry.advance = Advance::condition;
        entry.until = when::changed(returnTracks);
        goal.walkthrough = { add, entry };
        goal.done = when::changed(returnTracks);
        goal.beginsWhenCurrent = true;
        tutorial.goals.push_back(std::move(goal));
    }
    {
        Goal goal;
        goal.id = "jamtrack";
        goal.title = text("Das Jam-Track-Fenster ansehen");
        goal.text = text("Aus dem Jam-Track-Fenster entsteht eine ganze Begleitband. Öffne es über „+ Spur“, sieh dich um und schließ es wieder.");
        goal.tips = { text("„Jam-Track erstellen …“ steht ganz oben im Menü von „+ Spur“."),
                      text("Zum Schließen genügt „Abbrechen“.") };
        Hint style, scope, generate;
        style.anchor = "jamtrack.style";
        style.before = { "view:arrangement", "open:jamTrack" };
        style.caption = text("Hier wählst du den Stil: Rock-Band oder sphärische Flächen.");
        style.advance = Advance::next;
        scope.anchor = "jamtrack.scope";
        scope.caption = text("Hier, wie viel entsteht: nur Akkorde, dazu Schlagzeug, oder die ganze Band.");
        scope.advance = Advance::next;
        generate.anchor = "jamtrack.generate";
        generate.caption = text("„Erzeugen“ legt los. Für den Rundgang schließt du das Fenster einfach wieder (Abbrechen).");
        generate.advance = Advance::condition;
        generate.until = when::state([](const Context& context) { return ! context.isShowing("jamtrack.generate"); });
        goal.walkthrough = { style, scope, generate };
        goal.done = when::all({ when::event("window.opened:jamTrack"),
                                when::state([](const Context& context) { return ! context.isShowing("jamtrack.generate"); }) });
        tutorial.goals.push_back(std::move(goal));
    }
    return tutorial;
}

std::vector<Tutorial> builtinTutorials()
{
    return { tour() };
}

std::optional<Tutorial> findTutorial(const juce::String& id)
{
    for (auto& tutorial : builtinTutorials())
        if (tutorial.id == id)
            return tutorial;
    return std::nullopt;
}
} // namespace tutorial

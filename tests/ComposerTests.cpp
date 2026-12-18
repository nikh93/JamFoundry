#include <set>
#include <juce_core/juce_core.h>

#include "daw/Accompaniment.h"
#include "daw/Composer.h"
#include "daw/DawText.h"
#include "daw/GuitarSampler.h"
#include "daw/Harmony.h"

namespace
{
using namespace daw;

// The composed band: one song idea (a seed and how far the riff runs against
// the bar) from which guitars, bass and drums play the same riff through the
// parts of the song.
class ComposerTests final : public juce::UnitTest
{
public:
    ComposerTests() : juce::UnitTest("Composer", "DAW") {}

    /** A song of 32 bars with the whole band on one idea. */
    static ArrangementState band(JamIdea idea, harmony::Dynamics dynamics = harmony::Dynamics::arc, bool clean = false, int tonic = 4)
    {
        juce::Random random(11);
        harmony::AutoOptions options;
        options.tonic = tonic;
        options.mode = harmony::Mode::aeolian;
        options.dynamics = dynamics;
        accompaniment::JamRequest wanted;
        wanted.rock.clean = clean; // (most tests look at the two rhythm guitars alone)
        wanted.chordSections = harmony::autoFill(0, 32, random, options).sections;
        wanted.idea = idea;
        wanted.band = true;
        ArrangementState state;
        accompaniment::buildJam(state, wanted);
        return state;
    }

    static const Track* trackOf(const ArrangementState& state, AccompanimentStyle::Layer layer)
    {
        for (const auto& track : state.tracks)
            if (track.accompaniment && track.accompaniment->style.layer == layer)
                return &track;
        return nullptr;
    }

    static const Track* drumsOf(const ArrangementState& state)
    {
        for (const auto& track : state.tracks)
            if (track.drums)
                return &track;
        return nullptr;
    }

    /** Every hit of every pattern of the drum track, as text to compare. */
    static juce::String hitsOf(const ArrangementState& state)
    {
        juce::String all;
        if (const auto* track = drumsOf(state); track != nullptr)
            for (const auto& pattern : track->patterns)
            {
                all << pattern.name << '/' << pattern.steps << ':';
                for (const auto& lane : pattern.velocity)
                    for (int step = 0; step < pattern.steps; ++step)
                        all << static_cast<int>(lane[static_cast<size_t>(step)]) << ',';
            }
        return all;
    }

    static MidiNotes notesOf(const ArrangementState& state, AccompanimentStyle::Layer layer)
    {
        MidiNotes all;
        if (const auto* track = trackOf(state, layer); track != nullptr)
            for (const auto& clip : track->clips)
                if (clip.notes != nullptr)
                    all.insert(all.end(), clip.notes->begin(), clip.notes->end());
        return all;
    }

    /** The sixteenths of a bar on which a note starts (bit n). */
    static int onsets(const MidiNotes& notes, int bar)
    {
        auto bits = 0;
        for (const auto& note : notes)
        {
            const auto step = static_cast<int>(std::floor((note.start + 0.06) * 4.0)) - bar * 16;
            if (step >= 0 && step < 16)
                bits |= 1 << step;
        }
        return bits;
    }

    static int count(int bits)
    {
        auto total = 0;
        for (; bits != 0; bits &= bits - 1)
            ++total;
        return total;
    }

    void runTest() override
    {
        beginTest("The default band is composed: one idea for guitars, bass and drums");
        {
            const auto state = band({ 7, 0 });
            expect(state.idea == JamIdea { 7, 0 });
            const auto* guitar = trackOf(state, AccompanimentStyle::Layer::guitar);
            const auto* bass = trackOf(state, AccompanimentStyle::Layer::rockBass);
            const auto* drums = drumsOf(state);
            expect(guitar != nullptr && bass != nullptr && drums != nullptr);
            if (guitar == nullptr || bass == nullptr || drums == nullptr)
                return;
            expectEquals(guitar->accompaniment->style.riff, accompaniment::composedRiff);
            expectEquals(bass->accompaniment->style.riff, accompaniment::composedRiff);
            expect(drums->drumFollow.has_value() && drums->drumFollow->genre == composer::drumStyle());
            expect(accompaniment::drumStyles().contains(composer::drumStyle()));
            expectEquals(composer::polyNames().size(), composer::maxPoly + 1);
            expect(composer::describe(state.idea).isNotEmpty());

            // The same idea gives the same band, another one another riff.
            const auto again = band({ 7, 0 });
            expect(notesOf(again, AccompanimentStyle::Layer::guitar) == notesOf(state, AccompanimentStyle::Layer::guitar));
            expect(notesOf(again, AccompanimentStyle::Layer::rockBass) == notesOf(state, AccompanimentStyle::Layer::rockBass));
            expect(hitsOf(again) == hitsOf(state) && drumsOf(again)->drumSections == drums->drumSections);
            std::set<int> verses;
            for (int seed = 1; seed <= 12; ++seed)
            {
                const auto other = band({ seed, 0 });
                const auto plan = accompaniment::songForm(other).plan;
                expect(plan != nullptr);
                if (plan != nullptr)
                    for (const auto& bar : plan->bars)
                        if (bar.kind == composer::Kind::verse)
                        {
                            verses.insert(bar.onsets);
                            break;
                        }
            }
            expectGreaterThan(static_cast<int>(verses.size()), 8); // twelve ideas, hardly a rhythm twice
        }

        beginTest("The band plays the riff together: bass and drums on its accents");
        {
            for (int seed = 1; seed <= 6; ++seed)
            {
                const auto state = band({ seed, 0 });
                const auto form = accompaniment::songForm(state);
                expect(form.plan != nullptr);
                if (form.plan == nullptr)
                    continue;
                const auto guitar = notesOf(state, AccompanimentStyle::Layer::guitar);
                const auto bass = notesOf(state, AccompanimentStyle::Layer::rockBass);
                const auto* drums = drumsOf(state);
                auto accents = 0, withKick = 0, withBass = 0, verseBars = 0, sameAsPlan = 0;
                for (int index = 0; index < static_cast<int>(form.plan->bars.size()); ++index)
                {
                    const auto& bar = form.plan->bars[static_cast<size_t>(index)];
                    if (bar.kind != composer::Kind::verse || bar.tail != composer::Tail::none)
                        continue;
                    ++verseBars;
                    // What the guitar track holds is what the plan says.
                    if ((onsets(guitar, index) & bar.onsets) == bar.onsets)
                        ++sameAsPlan;
                    const auto bassBits = onsets(bass, index);
                    auto kickBits = 0;
                    for (const auto& section : drums->drumSections)
                        if (index >= section.firstBar && index < section.firstBar + section.bars)
                            for (const auto& pattern : drums->patterns)
                                if (pattern.name == section.groove)
                                    for (int step = 0; step < 16; ++step)
                                        for (const auto lane : { 0, 1 }) // the bass drum, and the snare where an accent falls on the backbeat
                                            if (pattern.velocity[static_cast<size_t>(lane)][static_cast<size_t>(((index - section.firstBar) * 16 + step) % pattern.steps)] > 0)
                                                kickBits |= 1 << step;
                    accents += count(bar.hits);
                    withKick += count(bar.hits & kickBits);
                    withBass += count(bar.hits & bassBits);
                }
                expectGreaterThan(verseBars, 2);
                expectEquals(sameAsPlan, verseBars);
                expectGreaterThan(accents, 0);
                expectGreaterOrEqual(withKick * 10, accents * 9, "bass drum or snare on the accents, seed " + juce::String(seed));
                expectGreaterOrEqual(withBass * 10, accents * 9, "bass on the accents, seed " + juce::String(seed));
            }
        }

        beginTest("Riff, answer and the parts of the song differ; phrases end with a turn");
        {
            const auto state = band({ 3, 0 });
            const auto plan = accompaniment::songForm(state).plan;
            expect(plan != nullptr);
            if (plan == nullptr)
                return;
            std::set<composer::Kind> kinds;
            std::set<composer::Tail> tails;
            std::set<int> verseBars, chorusBars;
            for (const auto& bar : plan->bars)
            {
                kinds.insert(bar.kind);
                if (bar.tail != composer::Tail::none)
                    tails.insert(bar.tail);
                if (bar.kind == composer::Kind::verse && bar.tail == composer::Tail::none)
                    verseBars.insert(bar.onsets);
                if (bar.kind == composer::Kind::chorus && bar.tail == composer::Tail::none)
                    chorusBars.insert(bar.onsets);
            }
            expect(kinds.count(composer::Kind::verse) == 1 && kinds.count(composer::Kind::chorus) == 1 && kinds.count(composer::Kind::ending) == 1);
            expectGreaterOrEqual(static_cast<int>(tails.size()), 2);     // not the same turn every time
            expectGreaterOrEqual(static_cast<int>(verseBars.size()), 2); // the second bar answers the first
            for (const auto verse : verseBars)
                expect(chorusBars.count(verse) == 0);                    // the chorus is no verse played louder
        }

        beginTest("Notes stay in the key and on the instruments");
        {
            for (int poly = 0; poly <= composer::maxPoly; poly += 2)
            {
                const auto state = band({ 5, poly });
                const auto key = harmony::keyAtBar(state.chordSections, 0.0);
                expect(key.has_value());
                if (! key.has_value())
                    continue;
                auto scale = 0;
                for (const auto interval : harmony::scaleOf(key->mode))
                    scale |= 1 << ((key->tonic + interval) % 12);
                auto outside = 0, total = 0;
                for (const auto layer : { AccompanimentStyle::Layer::guitar, AccompanimentStyle::Layer::rockBass })
                    for (const auto& note : notesOf(state, layer))
                    {
                        ++total;
                        outside += ((scale >> (note.pitch % 12)) & 1) == 0 ? 1 : 0;
                        expect(note.pitch >= 28 && note.pitch <= 88);
                        expect(note.velocity >= 1 && note.velocity <= 127);
                        expect(note.length > 0.0);
                    }
                expectGreaterThan(total, 200);
                expectLessThan(outside * 50, total); // chord tones outside the scale are rare
            }
        }

        beginTest("Polyrhythm: from accents in threes to cycles across eight bars");
        {
            const auto verseCycle = [](int poly)
            {
                const auto state = band({ 9, poly });
                const auto plan = accompaniment::songForm(state).plan;
                auto cycle = 0;
                std::set<int> shapes;
                if (plan != nullptr)
                    for (const auto& bar : plan->bars)
                        if (bar.kind == composer::Kind::verse)
                        {
                            cycle = std::max(cycle, bar.cycle);
                            if (bar.tail == composer::Tail::none)
                                shapes.insert(bar.onsets);
                        }
                return std::pair { cycle, static_cast<int>(shapes.size()) };
            };
            expectEquals(verseCycle(0).first, 0);
            expectEquals(verseCycle(1).first, 0);
            const auto medium = verseCycle(2), strong = verseCycle(3), insane = verseCycle(4);
            expect(medium.first >= 5 && medium.first <= 7);
            expect(strong.first == 5 || strong.first == 7 || strong.first == 9);
            expect(insane.first >= 7 && insane.first % 2 == 1);
            // The longer the cycle, the more bars before the riff meets the bar line again.
            expectGreaterOrEqual(strong.second, medium.second);
            expectGreaterOrEqual(insane.second, 4);
            // Every level is a different band of the same idea, and each is the same every time.
            std::set<juce::String> prints;
            for (int poly = 0; poly <= composer::maxPoly; ++poly)
            {
                const auto state = band({ 9, poly });
                juce::String print;
                for (const auto& note : notesOf(state, AccompanimentStyle::Layer::guitar))
                    print << juce::String(note.start, 3) << ':' << note.pitch << ' ';
                prints.insert(print);
                expect(notesOf(band({ 9, poly }), AccompanimentStyle::Layer::guitar) == notesOf(state, AccompanimentStyle::Layer::guitar));
                expect(composer::describe({ 9, poly }).isNotEmpty());
            }
            expectEquals(static_cast<int>(prints.size()), composer::maxPoly + 1);
            // Out of range: the nearest level.
            expect(notesOf(band({ 9, 99 }), AccompanimentStyle::Layer::guitar) == notesOf(band({ 9, composer::maxPoly }), AccompanimentStyle::Layer::guitar));
        }

        beginTest("A new idea: every linked track follows, a freed one keeps its notes; saved with the song");
        {
            auto state = band({ 2, 1 });
            const auto guitarBefore = notesOf(state, AccompanimentStyle::Layer::guitar);
            const auto bassBefore = notesOf(state, AccompanimentStyle::Layer::rockBass);
            const auto drumsBefore = hitsOf(state);

            const auto loaded = fromValueTree(toValueTree(state, {}), {});
            expect(loaded.idea == JamIdea { 2, 1 });
            expectEquals(trackOf(loaded, AccompanimentStyle::Layer::guitar)->accompaniment->style.riff, accompaniment::composedRiff);
            auto same = loaded;
            accompaniment::update(same);
            expect(notesOf(same, AccompanimentStyle::Layer::guitar) == guitarBefore);
            expect(hitsOf(same) == drumsBefore);

            for (auto& track : state.tracks)
                if (track.accompaniment && track.accompaniment->style.layer == AccompanimentStyle::Layer::rockBass)
                    track.accompaniment->linked = false;
            state.idea.seed = 3;
            accompaniment::update(state);
            expect(notesOf(state, AccompanimentStyle::Layer::guitar) != guitarBefore);
            expect(hitsOf(state) != drumsBefore);
            expect(notesOf(state, AccompanimentStyle::Layer::rockBass) == bassBefore);

            // A song without an idea of its own is saved as before.
            ArrangementState plain;
            expect(! toValueTree(plain, {}).hasProperty("ideaSeed"));
        }

        beginTest("The arranger: the band comes in, the second guitar has parts of its own, room for the player");
        {
            // Without a curve the song starts with the riff: somebody waits, and nobody waits for ever.
            std::set<juce::String> entrances;
            auto ownParts = 0;
            for (int seed = 1; seed <= 12; ++seed)
            {
                juce::Random random(11);
                harmony::AutoOptions options;
                options.tonic = 9;
                options.mode = harmony::Mode::aeolian;
                options.dynamics = harmony::Dynamics::none;
                accompaniment::JamRequest wanted;
                wanted.chordSections = harmony::autoFill(0, 32, random, options).sections;
                wanted.idea = JamIdea { seed, 0 };
                wanted.band = true;
                wanted.rock.clean = false;
                ArrangementState state;
                accompaniment::buildJam(state, wanted);
                const auto plan = accompaniment::songForm(state).plan;
                expect(plan != nullptr);
                if (plan == nullptr)
                    continue;
                const auto& first = plan->bars.front();
                entrances.insert(juce::String(first.second ? 1 : 0) + (first.bassOut ? "b" : "") + juce::String(first.drumRole));
                expect(! first.second);                          // the doubling guitar comes in later
                expect(plan->bars[4].drumRole == 0 && ! plan->bars[4].bassOut);
                const auto bass = notesOf(state, AccompanimentStyle::Layer::rockBass);
                if (first.bassOut)
                    expectEquals(onsets(bass, 0), 0);
                const auto* drums = drumsOf(state);
                if (first.drumRole == 2 && ! drums->drumSections.empty())
                    for (const auto& pattern : drums->patterns)
                        if (pattern.name == drums->drumSections.front().groove)
                            expectEquals(static_cast<int>(pattern.velocity[0][0]), 0); // no bass drum on the one
                for (const auto& bar : plan->bars)
                    ownParts += bar.other.empty() ? 0 : 1;
                // The two guitars are no longer the same part twice.
                MidiNotes left, right;
                for (const auto& track : state.tracks)
                    if (track.accompaniment && track.accompaniment->style.layer == AccompanimentStyle::Layer::guitar)
                        for (const auto& clip : track.clips)
                            (track.accompaniment->style.take % 2 == 0 ? left : right).insert((track.accompaniment->style.take % 2 == 0 ? left : right).end(), clip.notes->begin(), clip.notes->end());
                expect(! left.empty() && ! right.empty());
                expectGreaterThan(count(onsets(left, 0)), count(onsets(right, 0)));
            }
            expectGreaterOrEqual(static_cast<int>(entrances.size()), 2);
            expectGreaterThan(ownParts, 12);

            // Question and answer: every second bar of the verse is the player's, bass and drums go on.
            const auto full = band({ 4, 0, 0 }), answer = band({ 4, 0, 1 }), stage = band({ 4, 0, 2 });
            expect(answer.idea.solo == 1 && composer::soloNames().size() == composer::maxSolo + 1);
            const auto plan = accompaniment::songForm(answer).plan;
            expect(plan != nullptr);
            if (plan != nullptr)
            {
                const auto guitar = notesOf(answer, AccompanimentStyle::Layer::guitar), bass = notesOf(answer, AccompanimentStyle::Layer::rockBass);
                auto answers = 0;
                for (int index = 0; index < static_cast<int>(plan->bars.size()); ++index)
                {
                    const auto& bar = plan->bars[static_cast<size_t>(index)];
                    if (! bar.answer || bar.tail != composer::Tail::none)
                        continue;
                    ++answers;
                    expectLessOrEqual(count(onsets(guitar, index)), 2); // a chord rings (and a chord change is struck)
                    expectGreaterThan(count(onsets(bass, index)), 2);
                    expect(bar.kind != composer::Kind::chorus && bar.kind != composer::Kind::pre);
                }
                expectGreaterThan(answers, 1);
            }
            const auto strokes = [](const ArrangementState& state) { return static_cast<int>(notesOf(state, AccompanimentStyle::Layer::guitar).size()); };
            expectGreaterThan(strokes(full), strokes(answer));
            expectGreaterThan(strokes(answer), strokes(stage));
            expect(notesOf(full, AccompanimentStyle::Layer::rockBass) == notesOf(answer, AccompanimentStyle::Layer::rockBass)); // the rhythm section is the same
            const auto loaded = fromValueTree(toValueTree(stage, {}), {});
            expect(loaded.idea == JamIdea { 4, 0, 2 });
        }

        beginTest("The clean guitar: the quiet parts are its own, with chords that are more than fifths");
        {
            const auto notesIn = [](const ArrangementState& state, bool clean)
            {
                MidiNotes all;
                for (const auto& track : state.tracks)
                    if (track.accompaniment && track.accompaniment->style.layer == AccompanimentStyle::Layer::guitar && track.accompaniment->style.isClean() == clean)
                        for (const auto& clip : track.clips)
                            all.insert(all.end(), clip.notes->begin(), clip.notes->end());
                return all;
            };
            // Off: the band as before, nothing planned for it.
            const auto without = band({ 3, 0, 0 });
            expect(notesIn(without, true).empty());
            for (const auto& bar : accompaniment::songForm(without).plan->bars)
                expect(! bar.clean);

            auto cleanBars = 0, songsWithCleanVerse = 0, songsWithDistortedBridge = 0;
            std::set<int> coloursHeard;
            for (int seed = 1; seed <= 12; ++seed)
            {
                const auto state = band({ seed, seed % 3, 0 }, harmony::Dynamics::arc, true, 9);
                const auto form = accompaniment::songForm(state);
                expect(form.clean && form.plan != nullptr);
                if (form.plan == nullptr)
                    continue;
                const auto clean = notesIn(state, true), distorted = notesIn(state, false);
                const auto drumBars = composer::drums(*form.plan, form, 0);
                expect(! clean.empty());
                auto verse = false, bridge = false;
                for (int index = 0; index < static_cast<int>(form.plan->bars.size()); ++index)
                {
                    const auto& bar = form.plan->bars[static_cast<size_t>(index)];
                    const auto mask = (1 << std::min(16, bar.from)) - 1;
                    if (! bar.clean)
                    {
                        expectEquals(onsets(clean, index), 0, "bar " + juce::String(index + 1));
                        bridge = bridge || bar.kind == composer::Kind::bridge;
                        continue;
                    }
                    ++cleanBars;
                    verse = verse || bar.kind == composer::Kind::verse;
                    // The rhythm guitars rest until the tail; the clean guitar plays up to it.
                    expectEquals(onsets(distorted, index) & mask, 0, "seed " + juce::String(seed) + " bar " + juce::String(index + 1));
                    expect((onsets(clean, index) & mask) != 0 || bar.from == 0);
                    expectEquals(onsets(clean, index) & ~mask, 0);
                    // The stick lies across the snare.
                    for (int step = 0; step < std::min(16, bar.from); ++step)
                        expect(drumBars[static_cast<size_t>(index)][1][static_cast<size_t>(step)] < 60);
                }
                songsWithCleanVerse += verse ? 1 : 0;
                songsWithDistortedBridge += bridge ? 1 : 0;
                // Every note belongs to the key or to the chord as written, and a chord is more than root and fifth.
                for (const auto& chord : state.chords)
                {
                    const auto tones = accompaniment::parse(chord.name);
                    if (! tones)
                        continue;
                    const auto barIndex = static_cast<int>(std::floor(chord.bar + 1.0e-6)) - form.firstBar;
                    const auto scale = form.scales[static_cast<size_t>(barIndex)];
                    std::set<int> classes;
                    for (const auto& note : clean)
                        if (const auto at = note.start / 4.0; at >= chord.bar - 0.02 && at < chord.end() - 0.02)
                        {
                            const auto interval = ((note.pitch - tones->root) % 12 + 12) % 12;
                            classes.insert(interval);
                            const auto written = std::any_of(tones->intervals.begin(), tones->intervals.end(), [&](int own) { return own % 12 == interval; });
                            expect(written || ((scale >> (note.pitch % 12)) & 1u) != 0, chord.name + " " + juce::String(note.pitch));
                            expect(interval != 1, "no flat ninth: " + chord.name);
                            expect(note.velocity >= 64 && note.pitch >= 40 && note.pitch <= 84);
                        }
                    if (classes.size() >= 3)
                        for (const auto interval : classes)
                            if (interval == 2 || interval == 10 || interval == 11)
                                coloursHeard.insert(interval);
                    if (form.plan->bars[static_cast<size_t>(barIndex)].clean && form.plan->bars[static_cast<size_t>(barIndex)].from >= 16 && chord.length >= 1.0)
                        expectGreaterOrEqual(static_cast<int>(classes.size()), 3, chord.name);
                }
            }
            expectGreaterThan(cleanBars, 12 * 4);
            expect(songsWithCleanVerse > 0 && songsWithCleanVerse < 12);       // some songs open their verse clean, some do not
            expect(songsWithDistortedBridge > 0 && songsWithDistortedBridge < 12);
            expect(coloursHeard.count(2) != 0 && (coloursHeard.count(10) != 0 || coloursHeard.count(11) != 0)); // ninths and sevenths

            // Room for the player: the clean guitar steps back like the others.
            {
                const auto full = band({ 3, 0, 0 }, harmony::Dynamics::arc, true, 9), answer = band({ 3, 0, 1 }, harmony::Dynamics::arc, true, 9),
                           stage = band({ 3, 0, 2 }, harmony::Dynamics::arc, true, 9);
                expectGreaterThan(notesIn(full, true).size(), notesIn(answer, true).size());
                expectGreaterThan(notesIn(answer, true).size(), notesIn(stage, true).size());
                expect(! notesIn(stage, true).empty());
            }

            // The voicings: the same chord keeps its colour, a written seventh is played, low to high within the guitar's range.
            const juce::uint16 aMinor = (1 << 9) | (1 << 11) | (1 << 0) | (1 << 2) | (1 << 4) | (1 << 5) | (1 << 7);
            std::set<juce::String> shapes;
            for (int seed = 1; seed <= 20; ++seed)
            {
                const auto chord = composer::voicing(*accompaniment::parse("Am"), aMinor, seed);
                expect(chord == composer::voicing(*accompaniment::parse("Am"), aMinor, seed));
                expect(chord[0] % 12 == 9 && chord[0] >= 40 && chord[0] <= 56 && chord[3] <= 79);
                expect(chord[1] > chord[0] && chord[2] > chord[1] && chord[3] >= chord[2]);
                shapes.insert(juce::String(chord[1] - chord[0]) + "," + juce::String(chord[2] - chord[0]) + "," + juce::String(chord[3] - chord[0]));
                const auto phrygian = composer::voicing(*accompaniment::parse("Em"), aMinor, seed);
                for (const auto pitch : phrygian)
                    expect((pitch - phrygian[0]) % 12 != 1 && (pitch - phrygian[0]) % 12 != 2); // E minor in A minor: neither F nor F sharp
                const auto dominant = composer::voicing(*accompaniment::parse("G7"), aMinor, seed);
                expect(std::any_of(dominant.begin(), dominant.end(), [&](int pitch) { return (pitch - dominant[0]) % 12 == 10; }));
            }
            expectGreaterOrEqual(static_cast<int>(shapes.size()), 3);

            // A fixed riff has no plan: the clean guitar is not made.
            accompaniment::JamRequest fixed;
            juce::Random random(11);
            fixed.chordSections = harmony::autoFill(0, 16, random, harmony::AutoOptions {}).sections;
            fixed.band = true;
            fixed.rock.riff = 3;
            ArrangementState plain;
            const auto made = accompaniment::buildJam(plain, fixed);
            expect(made.guitarClean == juce::Uuid() || plain.findTrack(made.guitarClean) == nullptr);
        }

        beginTest("The drummer: five players, grooves that are playable, fills made for the bar");
        {
            // Every variant is the next player at the kit; five variants are five players and five different drum tracks.
            std::set<juce::String> names, tracks;
            const auto withVariant = [](int variant, int seed = 3)
            {
                auto state = band({ seed, 0 });
                for (const auto& track : state.tracks)
                    if (track.drums)
                    {
                        accompaniment::addDrums(state, composer::drumStyle(), track.id, variant);
                        break;
                    }
                return state;
            };
            for (int variant = 0; variant < 5; ++variant)
            {
                names.insert(composer::drummerName({ 3, 0 }, variant));
                const auto state = withVariant(variant);
                tracks.insert(hitsOf(state));
                expect(hitsOf(withVariant(variant)) == hitsOf(state)); // the same every time
            }
            expectEquals(static_cast<int>(names.size()), 5);
            expectEquals(static_cast<int>(tracks.size()), 5);
            expectEquals(composer::drummerName({ 3, 0 }, 5), composer::drummerName({ 3, 0 }, 0));

            // Whoever plays: never more than two hands at once, never an open and a closed hi-hat together.
            auto fills = 0;
            std::set<juce::String> fillShapes;
            for (int seed = 1; seed <= 5; ++seed)
                for (int variant = 0; variant < 5; ++variant)
                {
                    const auto state = band({ seed, seed % 5 });
                    const auto form = accompaniment::songForm(state);
                    expect(form.plan != nullptr);
                    if (form.plan == nullptr)
                        continue;
                    const auto bars = composer::drums(*form.plan, form, variant);
                    expectEquals(bars.size(), form.plan->bars.size());
                    for (size_t index = 0; index < bars.size(); ++index)
                    {
                        const auto& lanes = bars[index];
                        for (size_t step = 0; step < 16; ++step)
                        {
                            auto hands = 0;
                            for (const auto lane : { 1, 2, 3, 4, 6, 7, 8, 9, 10, 11 })
                                hands += lanes[static_cast<size_t>(lane)][step] > 0 ? 1 : 0;
                            expectLessOrEqual(hands, 2);
                            expect(! (lanes[4][step] > 0 && lanes[6][step] > 0));
                        }
                        const auto& bar = form.plan->bars[index];
                        if (bar.tail == composer::Tail::fill || bar.tail == composer::Tail::run)
                        {
                            ++fills;
                            juce::String shape;
                            auto strokes = 0;
                            for (size_t step = 8; step < 16; ++step)
                                for (const auto lane : { 0, 1, 7, 8, 9 })
                                    if (lanes[static_cast<size_t>(lane)][step] > 0)
                                    {
                                        shape << static_cast<int>(step) << ':' << lane << ' ';
                                        strokes += step >= 12 ? 1 : 0;
                                    }
                            expectGreaterOrEqual(strokes, 2); // the last beat is never empty
                            fillShapes.insert(shape);
                        }
                    }
                }
            expectGreaterThan(fills, 20);
            expectGreaterThan(static_cast<int>(fillShapes.size()), fills / 3); // made for the bar, not taken from a list of eight
        }

        beginTest("Other metres and quiet songs: the composed band falls back and steps back");
        {
            // 3/4: no composed riff, the band still plays.
            juce::Random random(5);
            accompaniment::JamRequest wanted;
            wanted.chordSections = harmony::autoFill(0, 16, random, 4, harmony::Mode::aeolian).sections;
            wanted.idea = JamIdea { 4, 2 };
            wanted.band = true;
            ArrangementState waltz;
            waltz.beatsPerBar = 3;
            accompaniment::buildJam(waltz, wanted);
            expect(accompaniment::songForm(waltz).plan == nullptr);
            expectGreaterThan(static_cast<int>(notesOf(waltz, AccompanimentStyle::Layer::guitar).size()), 20);
            expect(drumsOf(waltz) != nullptr && ! drumsOf(waltz)->clips.empty());

            // A song whose curve starts in silence: the composed band rests there too.
            const auto swell = band({ 6, 0 }, harmony::Dynamics::build);
            const auto form = accompaniment::songForm(swell);
            expect(form.plan != nullptr && form.hasDynamics());
            if (form.plan != nullptr)
            {
                const auto guitar = notesOf(swell, AccompanimentStyle::Layer::guitar);
                for (int index = 0; index < static_cast<int>(form.plan->bars.size()); ++index)
                    if (form.plan->bars[static_cast<size_t>(index)].kind == composer::Kind::rest)
                        expectEquals(onsets(guitar, index), 0);
                auto loudest = 0, softest = 127;
                for (const auto& note : guitar)
                {
                    loudest = std::max(loudest, static_cast<int>(note.velocity));
                    softest = std::min(softest, static_cast<int>(note.velocity));
                }
                expectGreaterThan(loudest - softest, 30);
            }
        }
    }
};

ComposerTests composerTests;
} // namespace

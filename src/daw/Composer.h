#pragma once

#include "Accompaniment.h"

/** The composer of the rock band: instead of looking up a pattern per bar it
    makes a song idea first and lets every instrument play that idea.

    1. The idea (JamIdea::seed): a riff of two bars - a rhythm with its accents
       (the skeleton) and a contour on the notes of the chord. Many candidates
       are made, a critic keeps the best (syncopation, density, a breath).
    2. The form: within a part the riff is stated, repeated and answered
       (a b a b'), and the end of each phrase gets a turn of its own - a run
       into the next chord, a stop, a pushed chord, a build-up. Chorus,
       pre-chorus and bridge are the riff transformed (opened into chords on
       its skeleton, as stop time, at half speed), not other patterns.
    3. The players: guitars, bass and drums are derived from the same bars -
       the bass doubles the riff or walks under the chords, the kick drum
       plays the skeleton, fills follow the turns.
    JamIdea::poly adds metres against the bar: accents in threes and hemiolas
    (1), riff cells of five to seven sixteenths that run across the bar lines
    while snare and cymbals keep 4/4 (2, 3), up to cells of thirteen over eight
    bars, a cymbal in a third metre and tuplets of five against four (4).

    The rhythm depends only on the idea and the form of the song; the chords
    decide the pitches. So a chord typed anew keeps the riff. */
namespace daw::composer
{
constexpr int maxPoly = 4;
/** The steps of polyrhythm and polymetre, for menus: off, light, medium, strong, insane. */
[[nodiscard]] juce::StringArray polyNames();
constexpr int maxSolo = 2;
/** How much room the band leaves the player, for menus: the full band, question and answer, the stage is yours. */
[[nodiscard]] juce::StringArray soloNames();
/** DrumFollow::genre of drums that play the idea (not a style of grooves::genres). */
[[nodiscard]] juce::String drumStyle();
/** Who sits at the drums of the style drumStyle(): one of five players, by the idea and the variant ("der Treibende"). */
[[nodiscard]] juce::String drummerName(const JamIdea&, int variant);
/** The idea in a few words: "Pedal-Riff · 7/16 gegen 4/4 über 4 Takte". */
[[nodiscard]] juce::String describe(const JamIdea&);

/** How a stroke of the riff is played. */
enum class Art
{
    mute,    // palm-muted: root and fifth, a single note on other degrees
    note,    // one string, open
    chord,   // power chord: root, fifth, octave
    stab,    // a power chord, choked at once
    dyad,    // root and fifth, open
    octave,  // a note and its octave
    down,    // strummed down across the chord, rings
    up,      // upstroke on the high strings
    damp     // the hand stops the strings
};
struct Event
{
    double at = 0.0;       // sixteenths from the start of the bar (fractions: tuplets)
    Art art = Art::mute;
    int degree = 0;        // step on the ladder of the chord: 0 root, 3 fifth, 5 octave (see ladder)
    double level = 0.8;
    double length = 0.0;   // sixteenths; 0: until the next stroke
    bool accent = false;   // part of the skeleton: the kick drum plays it too
    int approach = 0;      // not 0: a note so many steps of the scale from the root of the next bar's chord (below: negative)
    bool ahead = false;    // the chord of the next bar, struck early
};
/** What a bar is in the song, as the band plays it. */
enum class Kind { rest, whisper, quiet, verse, loud, chorus, pre, bridge, ending };
/** How a phrase ends. */
enum class Tail { none, fill, run, stop, push, build, hemiola, triplets, quintuplets, five };
struct Bar
{
    Kind kind = Kind::rest;
    Tail tail = Tail::none;
    bool big = false;        // the tail ends a part
    int from = 16;           // the sixteenth the tail starts at
    int mode = 0;            // pre-chorus: 1 stop time; bridge: 0 half time, 1 breakdown
    int cycle = 0;           // sixteenths of the riff cell that runs against the bar (0: none)
    int phase = 0;           // where in its span of bars this bar starts, in sixteenths
    bool second = true;      // the doubling guitar plays
    bool clean = false;      // the clean guitar's bar: the two rhythm guitars rest up to the tail
    bool answer = false;     // the guitars leave this bar to the player: a chord rings, the rhythm section goes on
    bool bassOut = false;    // the bass rests (up to the tail)
    int drumRole = 0;        // 0 the whole kit, 1 cymbals only, 2 rests (up to the tail)
    bool tied = false;       // its first chord was struck at the end of the bar before
    juce::uint16 hits = 0;   // sixteenths with an accent of the riff (bit n)
    juce::uint16 onsets = 0; // sixteenths where the guitar strikes
    std::vector<Event> guitar, bass;
    std::vector<Event> other; // the doubling guitar, where it has a part of its own (empty: it plays what the first plays)
};
struct Plan
{
    JamIdea idea;
    int firstBar = 0;
    std::vector<Bar> bars;
    [[nodiscard]] const Bar* at(int bar) const noexcept;
};
/** The band's bars for a song (4/4). The form's own plan is not read. */
[[nodiscard]] std::shared_ptr<const Plan> compose(const accompaniment::SongForm&);

/** The notes of the guitar or the bass over these chords, as accompaniment::generate gives them. */
[[nodiscard]] MidiNotes notes(const Plan&, const accompaniment::SongForm&, const std::vector<ChordSymbol>&, const AccompanimentStyle&,
                              double quartersPerBar, double fromBar);

/** The drums, bar by bar: velocities per lane (drumLanes) and sixteenth. variant: another roll of cymbals, ghost notes and fills. */
/** The clean guitar of a composed song (AccompanimentStyle::isClean): arpeggios and ringing chords in the
    bars the plan marks as clean, with the colours voicing() gives the chords. */
[[nodiscard]] MidiNotes clean(const Plan&, const accompaniment::SongForm&, const std::vector<ChordSymbol>&, const AccompanimentStyle&, double quartersPerBar, double fromBar);
/** A chord as the clean guitar holds it, low to high: four notes with a colour from the key - an added ninth,
    a seventh, a suspended second - chosen by the idea, the same for the same chord throughout the song.
    Never a note outside the scale that the chord itself does not name. */
[[nodiscard]] std::array<int, 4> voicing(const accompaniment::ChordTones&, juce::uint16 scale, int seed);

using DrumBar = std::array<std::array<juce::uint8, 16>, numDrumLanes>;
[[nodiscard]] std::vector<DrumBar> drums(const Plan&, const accompaniment::SongForm&, int variant);

/** The notes a riff uses over a chord: five steps above the root (minor or major pentatonic by
    the chord's third, its own fifth and seventh), moved into the key where they are not chord
    tones. scale: the pitch classes of the key (bit n), 0 if unknown. */
[[nodiscard]] std::array<int, 5> ladder(const accompaniment::ChordTones&, juce::uint16 scale);
} // namespace daw::composer

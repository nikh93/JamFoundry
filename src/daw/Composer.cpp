#include "Composer.h"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "DawText.h"
#include "DrumStyles.h"

namespace daw::composer
{
using accompaniment::ChordTones;
using accompaniment::Energy;
using accompaniment::SongForm;

namespace
{
enum Lane { kick, snare, rim, clap, closedHat, pedalHat, openHat, lowTom, midTom, highTom, crash, ride };
constexpr int steps = 16;                 // sixteenths of a bar in 4/4
constexpr double strokeGap = 0.03;        // quarters, as in the pattern riffs (Accompaniment.cpp)
constexpr double chordLift = 0.04;
constexpr double stabLength = 0.34;
constexpr double tolerance = 1.0e-6;

//==============================================================================
// Chance that repeats: the same idea gives the same song on every machine.

juce::uint64 mix(juce::uint64 a, juce::uint64 b) noexcept
{
    auto z = a * 0x9e3779b97f4a7c15ull + b + 0x7f4a7c159e3779b9ull;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

struct Rng
{
    explicit Rng(juce::uint64 seed) noexcept : state(mix(seed, 0x51ed270b)) {}
    juce::uint64 next() noexcept
    {
        state += 0x9e3779b97f4a7c15ull;
        return mix(state, 0);
    }
    int below(int count) noexcept { return count <= 1 ? 0 : static_cast<int>(next() % static_cast<juce::uint64>(count)); }
    double unit() noexcept { return static_cast<double>(next() >> 11) / 9007199254740992.0; }
    bool chance(double probability) noexcept { return unit() < probability; }
    /** An index, each as likely as its weight. */
    int pick(std::initializer_list<int> weights) noexcept
    {
        const auto total = std::accumulate(weights.begin(), weights.end(), 0);
        auto roll = below(std::max(1, total));
        int index = 0;
        for (const auto weight : weights)
        {
            if (roll < weight)
                return index;
            roll -= weight;
            ++index;
        }
        return 0;
    }
    juce::uint64 state;
};

/** Small differences of timing and force, the same at the same place every time (as the pattern riffs). */
double noise(int take, juce::int64 position, int salt) noexcept
{
    auto hash = static_cast<juce::uint64>(position) * 0x9e3779b97f4a7c15ull
              + static_cast<juce::uint64>(take + 1) * 0xbf58476d1ce4e5b9ull + static_cast<juce::uint64>(salt + 1) * 0x94d049bb133111ebull;
    hash ^= hash >> 30;
    hash *= 0xbf58476d1ce4e5b9ull;
    hash ^= hash >> 27;
    hash *= 0x94d049bb133111ebull;
    hash ^= hash >> 31;
    return static_cast<double>(hash >> 11) / 4503599627370496.0 - 1.0;
}

//==============================================================================
// A bar of the riff on sixteenths.
//   X power chord   S a chord choked at once   N a single note   O a note and its octave
//   x root and fifth, open   m palm mute   n a lighter palm mute (the quick notes)
//   D d strummed down (strong, lighter)   U upstroke   _ the hand stops the strings   - nothing new

struct Slot
{
    char kind = '-';
    int degree = 0;
    bool accent = false;
    int approach = 0;
    bool ahead = false;
    double level = 0.0; // 0: the level of its kind
};
using Grid = std::array<Slot, steps>;

bool sounds(char kind) noexcept { return kind != '-' && kind != '_'; }
bool isOpen(char kind) noexcept { return kind == 'X' || kind == 'S' || kind == 'N' || kind == 'O' || kind == 'x' || kind == 'D' || kind == 'd' || kind == 'U'; }

juce::uint16 onsetsOf(const Grid& grid) noexcept
{
    juce::uint16 mask = 0;
    for (int step = 0; step < steps; ++step)
        if (sounds(grid[static_cast<size_t>(step)].kind))
            mask = static_cast<juce::uint16>(mask | (1u << step));
    return mask;
}

juce::uint16 accentsOf(const Grid& grid) noexcept
{
    juce::uint16 mask = 0;
    for (int step = 0; step < steps; ++step)
        if (grid[static_cast<size_t>(step)].accent && sounds(grid[static_cast<size_t>(step)].kind))
            mask = static_cast<juce::uint16>(mask | (1u << step));
    return mask;
}

int countBits(juce::uint32 mask) noexcept
{
    int count = 0;
    for (; mask != 0; mask &= mask - 1)
        ++count;
    return count;
}

/** How strong a sixteenth is in the bar: the one, the three, the beats, the eighths. */
int weightOf(int step) noexcept
{
    step %= steps;
    return step == 0 ? 4 : step == 8 ? 3 : step % 4 == 0 ? 2 : step % 2 == 0 ? 1 : 0;
}

/** Syncopation of two bars: every onset that is followed by a stronger place left silent counts by the difference. */
int syncopation(juce::uint32 onsets) noexcept
{
    int sum = 0;
    for (int at = 0; at < 2 * steps; ++at)
    {
        if (((onsets >> at) & 1u) == 0)
            continue;
        int most = 0;
        for (int later = at + 1; later < 2 * steps && ((onsets >> later) & 1u) == 0; ++later)
            most = std::max(most, weightOf(later) - weightOf(at));
        sum += most;
    }
    return sum;
}

//==============================================================================
// The idea of a song.

/** What kind of riff it is. */
struct Character
{
    const char* name;
    std::array<int, 9> gaps;      // how likely each distance between two accents is, in sixteenths
    int accentsLow, accentsHigh;  // per bar
    int onsetsLow, onsetsHigh;
    int syncLow, syncHigh;        // of the accents of both bars
    double hold;                  // an accent rings on instead of the next chug
    double runIn;                 // a quick chug into an accent
    double melodic;               // accents that are notes of the ladder
    double moving;                // accents that are chords on other degrees
};
const Character characters[] {
    //                    0  1  2   3   4  5   6  7   8
    { "Pedal-Riff",     { 0, 0, 6, 26, 24, 4, 28, 0, 12 }, 3, 5, 7, 12, 2, 8, 0.3, 0.4, 0.55, 0.2 },
    { "Linien-Riff",    { 0, 0, 10, 18, 30, 0, 26, 0, 16 }, 2, 4, 5, 10, 1, 7, 0.0, 0.0, 1.0, 0.0 },
    { "Stopp-Riff",     { 0, 0, 8, 34, 18, 8, 24, 0, 8 }, 3, 5, 3, 8, 3, 10, 0.0, 0.0, 0.15, 0.35 },
    { "Galopp-Riff",    { 0, 0, 0, 6, 50, 0, 12, 0, 32 }, 2, 4, 9, 13, 0, 4, 0.0, 0.0, 0.3, 0.25 },
};
constexpr int numCharacters = 4;

/** A riff cell that is shorter or longer than its bars and runs against them. */
struct Cycle
{
    int length = 0;          // sixteenths; 0: none
    int span = 1;            // bars after which it starts anew
    std::vector<Slot> cell;
};

struct Idea
{
    int character = 0;
    std::array<Grid, 2> riff {};
    int chorusMode = 0;      // 0: chords on the skeleton that ring, 1: strummed
    int preMode = 0;         // 0: driving, 1: stop time, 2: stop time first, then driving
    int bridgeMode = 0;      // 0: half time, the riff at half speed; 1: breakdown
    double pops = 0.5;       // the chorus bass: octaves off the beat
    Cycle verse, drive, chorus;
    int cymbal = 0;          // a cymbal every so many sixteenths (insane only)
};

int pickGap(Rng& rng, const std::array<int, 9>& weights) noexcept
{
    const auto total = std::accumulate(weights.begin(), weights.end(), 0);
    auto roll = rng.below(std::max(1, total));
    for (size_t gap = 0; gap < weights.size(); ++gap)
    {
        if (roll < weights[gap])
            return static_cast<int>(gap);
        roll -= weights[gap];
    }
    return 4;
}

/** The accents after from, up to the end of the bar. */
std::vector<int> accentsAfter(Rng& rng, const std::array<int, 9>& weights, int from)
{
    std::vector<int> accents;
    for (auto at = from;;)
    {
        at += std::max(2, pickGap(rng, weights));
        if (at >= steps)
            break;
        accents.push_back(at);
    }
    return accents;
}

/** The next step of a melody on the ladder: mostly to a neighbour, never onto the root (that is the pedal's). */
int walk(Rng& rng, int degree) noexcept
{
    if (rng.chance(0.1))
        return rng.chance(0.5) ? 5 : 3; // the octave, the fifth
    static const int moves[] { 1, 1, 1, -1, -1, -1, 2, -2, 0 };
    auto next = degree + moves[rng.below(9)];
    if (next < 1)
        next = degree <= 1 ? 2 : 1;
    return std::min(next, 6);
}

void write(Grid& grid, int from, const char* cell)
{
    for (int index = 0; cell[index] != 0 && from + index < steps; ++index)
        grid[static_cast<size_t>(from + index)] = Slot { cell[index] };
}

/** One try at a riff of two bars: the second bar starts as the first and ends in its own way. */
std::array<Grid, 2> candidate(Rng& rng, int character, int poly)
{
    const auto& kind = characters[character];
    auto weights = kind.gaps;
    if (poly >= 1)
    {
        weights[3] += 22; // threes against the fours of the bar
        weights[6] += 14;
    }
    if (poly >= 2)
        weights[5] += 12;
    std::array<std::vector<int>, 2> accents;
    accents[0] = { 0 };
    for (const auto at : accentsAfter(rng, weights, 0))
        accents[0].push_back(at);
    for (const auto at : accents[0])
        if (at < steps / 2)
            accents[1].push_back(at);
    for (const auto at : accentsAfter(rng, weights, accents[1].back()))
        accents[1].push_back(at);

    std::array<Grid, 2> riff {};
    // What plays between the accents.
    if (character == 0)
    {
        for (auto& bar : riff)
            for (int step = 0; step < steps; step += 2)
                bar[static_cast<size_t>(step)].kind = 'm';
    }
    else if (character == 1)
    {
        static const char* cells[] { "N-N-", "N---", "--N-", "N-NN", "NNN-", "N--N", "----" };
        const auto cell = [&](bool first)
        {
            for (;;)
            {
                const auto index = rng.pick({ 30, 18, 10, 12, 8, 10, 4 });
                if (! first || cells[index][0] == 'N')
                    return cells[index];
            }
        };
        const char* chosen[] { cell(true), cell(false), cell(false) };
        static const int orders[][4] { { 0, 1, 0, 2 }, { 0, 0, 1, 2 }, { 0, 1, 2, 1 }, { 0, 1, 0, 1 } };
        const auto& order = orders[rng.below(4)];
        for (int beat = 0; beat < 4; ++beat)
        {
            write(riff[0], beat * 4, chosen[order[beat]]);
            write(riff[1], beat * 4, beat < 2 ? chosen[order[beat]] : cell(false));
        }
    }
    else if (character == 3)
    {
        static const char* cells[] { "m-nn", "mnm-", "m-m-" };
        const auto main = rng.pick({ 50, 25, 25 });
        const auto other = main == 2 ? rng.below(2) : 2;
        static const int orders[][4] { { 0, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 0 }, { 0, 0, 0, 0 } };
        const auto& order = orders[rng.below(4)];
        for (int beat = 0; beat < 4; ++beat)
        {
            write(riff[0], beat * 4, cells[order[beat] == 0 ? main : other]);
            write(riff[1], beat * 4, cells[(beat == 3 ? 1 - order[beat] : order[beat]) == 0 ? main : other]);
        }
    }

    // The accents: what they are, and on which note.
    auto degree = 0;
    for (size_t bar = 0; bar < 2; ++bar)
    {
        auto& grid = riff[bar];
        for (const auto at : accents[bar])
        {
            auto& slot = grid[static_cast<size_t>(at)];
            if (bar == 1 && at < steps / 2)
                continue; // the start of the answer is copied below
            slot = {};
            slot.accent = true;
            const auto roll = rng.unit();
            if (at == 0)
                slot.kind = character == 2 ? 'S' : character == 1 && rng.chance(0.5) ? 'N' : 'X';
            else if (roll < kind.melodic)
            {
                slot.kind = 'N';
                slot.degree = degree = walk(rng, degree);
            }
            else if (roll < kind.melodic + kind.moving)
            {
                slot.kind = character == 2 ? 'S' : 'X';
                slot.degree = degree = std::min(4, walk(rng, degree));
            }
            else
                slot.kind = character == 2 ? 'S' : 'X';
        }
        if (bar == 1)
        {
            for (size_t step = 0; step < steps / 2; ++step)
                grid[step] = riff[0][step];
            // The riff comes to rest, or asks to go on.
            if (auto& last = grid[static_cast<size_t>(accents[1].back())]; last.kind == 'N' && accents[1].back() >= steps / 2 && rng.chance(0.5))
                last.degree = rng.chance(0.5) ? 3 : rng.chance(0.5) ? 5 : 1;
        }
        const auto from = bar == 0 ? 0 : steps / 2;
        if (character == 1)
        {
            // The notes between: the line moves on, or falls back on the muted root.
            for (int step = std::max(1, from); step < steps; ++step)
            {
                auto& slot = grid[static_cast<size_t>(step)];
                if (slot.kind != 'N' || slot.accent)
                    continue;
                if (rng.chance(0.4))
                    slot = Slot { 'm' };
                else
                    slot.degree = degree = walk(rng, degree);
            }
            // A note before a longer pause is short: the pause is silence, not a note left ringing.
            for (int step = from; step + 3 < steps; ++step)
                if (grid[static_cast<size_t>(step)].kind == 'N' && ! sounds(grid[static_cast<size_t>(step + 1)].kind)
                    && ! sounds(grid[static_cast<size_t>(step + 2)].kind) && ! sounds(grid[static_cast<size_t>(step + 3)].kind) && rng.chance(0.5))
                    grid[static_cast<size_t>(step + 2)].kind = '_';
        }
        if (character == 0 || character == 3)
            for (const auto at : accents[bar])
            {
                if (at < from)
                    continue;
                const auto kindAt = [&](int step) -> char& { return grid[static_cast<size_t>(step)].kind; };
                if (at % 2 == 1 && at + 1 < steps && ! grid[static_cast<size_t>(at + 1)].accent && (kindAt(at + 1) == 'm' || kindAt(at + 1) == 'n'))
                    kindAt(at + 1) = '-'; // pushed ahead of the eighth: it rings over it
                else if (at % 2 == 0 && at + 2 < steps && ! grid[static_cast<size_t>(at + 2)].accent && kindAt(at + 2) == 'm' && rng.chance(kind.hold))
                    kindAt(at + 2) = '-';
                if (at % 2 == 0 && at >= 2 && kindAt(at - 1) == '-' && kindAt(at - 2) == 'm' && rng.chance(kind.runIn))
                    kindAt(at - 1) = 'n'; // chug, chugga - chord
            }
    }
    if (character == 2 && rng.chance(0.55))
    {
        // Stop time answered: palm mutes run into the next bar.
        const auto from = 8 + 2 * rng.below(3);
        for (int step = from; step < steps; step += 2)
            if (! sounds(riff[1][static_cast<size_t>(step)].kind))
                riff[1][static_cast<size_t>(step)].kind = 'm';
    }
    return riff;
}

double outside(int value, int low, int high) noexcept
{
    return value < low ? low - value : value > high ? value - high : 0.0;
}

/** The critic: how good a riff is for its kind. */
double judge(const std::array<Grid, 2>& riff, int character, Rng& rng)
{
    const auto& kind = characters[character];
    double score = 0.0;
    juce::uint32 onsets = 0, accents = 0;
    juce::uint32 degrees = 0;
    for (size_t bar = 0; bar < 2; ++bar)
    {
        const auto played = onsetsOf(riff[bar]), stressed = accentsOf(riff[bar]);
        score -= 2.0 * outside(countBits(played), kind.onsetsLow, kind.onsetsHigh);
        score -= 3.0 * outside(countBits(stressed), kind.accentsLow, kind.accentsHigh);
        onsets |= static_cast<juce::uint32>(played) << (bar * steps);
        accents |= static_cast<juce::uint32>(stressed) << (bar * steps);
        for (const auto& slot : riff[bar])
            if (sounds(slot.kind) && slot.degree > 0)
                degrees |= 1u << slot.degree;
    }
    score -= 1.5 * outside(syncopation(accents), kind.syncLow, kind.syncHigh);
    // Not a machine gun, and a place to breathe - but no hole either.
    int run = 0, longest = 0, gap = 0, widest = 0;
    for (int at = 0; at < 4 * steps; ++at)
    {
        const auto on = ((onsets >> (at % (2 * steps))) & 1u) != 0;
        run = on ? run + 1 : 0;
        gap = on ? 0 : gap + 1;
        longest = std::max(longest, run);
        widest = std::max(widest, gap);
    }
    if (longest > 4)
        score -= longest - 4;
    if (widest >= 2)
        score += 1.0;
    if (widest > 7)
        score -= 0.5 * (widest - 7);
    // A riff has notes to remember, and its answer is not its echo.
    if (kind.melodic + kind.moving > 0.3 && countBits(degrees) < 2)
        score -= 3.0;
    if (onsetsOf(riff[0]) == onsetsOf(riff[1]) && accentsOf(riff[0]) == accentsOf(riff[1]))
        score -= 2.5;
    return score + 0.8 * rng.unit(); // among the good ones chance decides
}

/** A cell of so many sixteenths: groups of two and three, each with a head. */
Cycle makeCycle(Rng& rng, int length, int span)
{
    Cycle best;
    auto bestScore = -1.0e9;
    for (int attempt = 0; attempt < 24; ++attempt)
    {
        Cycle cycle;
        cycle.length = length;
        cycle.span = span;
        cycle.cell.assign(static_cast<size_t>(length), Slot {});
        auto degree = 0;
        int accents = 0, onsets = 0;
        for (int at = 0, left = length; left > 0;)
        {
            const auto group = left == 2 || left == 4 ? 2 : left == 3 ? 3 : rng.chance(0.6) ? 3 : 2;
            auto& head = cycle.cell[static_cast<size_t>(at)];
            const auto roll = rng.unit();
            if (at == 0)
                head = { 'X', 0, true };
            else if (roll < 0.4)
                head = { 'N', degree = walk(rng, degree), true };
            else if (roll < 0.62)
                head = { 'X', degree = std::min(4, walk(rng, degree)), true };
            else
                head = { 'm' };
            accents += head.accent ? 1 : 0;
            ++onsets;
            if (group == 3)
            {
                if (rng.chance(0.3))
                    cycle.cell[static_cast<size_t>(at + 1)].kind = 'n', ++onsets;
                if (rng.chance(0.7))
                    cycle.cell[static_cast<size_t>(at + 2)].kind = 'm', ++onsets;
            }
            else if (rng.chance(0.3))
                cycle.cell[static_cast<size_t>(at + 1)].kind = 'm', ++onsets;
            at += group;
            left -= group;
        }
        auto score = rng.unit();
        score -= 2.0 * outside(accents, length >= 5 ? 2 : 1, std::max(2, length / 3 + 1));
        score -= 2.0 * outside(onsets, (length + 1) / 2, length - 1);
        if (score > bestScore)
        {
            bestScore = score;
            best = cycle;
        }
    }
    return best;
}

Idea roll(const JamIdea& wanted)
{
    Idea idea;
    const auto poly = juce::jlimit(0, maxPoly, wanted.poly);
    Rng rng(mix(static_cast<juce::uint64>(static_cast<juce::int64>(wanted.seed)), 0xC0FFEE));
    idea.character = rng.pick({ 34, 24, 22, 20 });
    auto bestScore = -1.0e9;
    for (int attempt = 0; attempt < 48; ++attempt)
    {
        const auto riff = candidate(rng, idea.character, poly);
        if (const auto score = judge(riff, idea.character, rng); score > bestScore)
        {
            bestScore = score;
            idea.riff = riff;
        }
    }
    idea.chorusMode = rng.pick({ 60, 40 });
    idea.preMode = rng.pick({ 30, 30, 40 });
    idea.bridgeMode = rng.pick({ 55, 45 });
    idea.pops = 0.25 + 0.5 * rng.unit();
    // Metres against the bar: the verse first, then the parts between, at last even the chorus.
    const auto other = [&](std::initializer_list<int> lengths, int than)
    {
        std::vector<int> free;
        for (const auto length : lengths)
            if (length != than)
                free.push_back(length);
        return free[static_cast<size_t>(rng.below(static_cast<int>(free.size())))];
    };
    if (poly == 2)
        idea.verse = makeCycle(rng, other({ 6, 5, 7 }, 0), 2);
    else if (poly == 3)
    {
        idea.verse = makeCycle(rng, other({ 5, 7, 9 }, 0), 4);
        idea.drive = makeCycle(rng, other({ 5, 6, 7 }, idea.verse.length), 4);
    }
    else if (poly >= 4)
    {
        idea.verse = makeCycle(rng, other({ 7, 9, 11, 13 }, 0), 8);
        idea.drive = makeCycle(rng, other({ 5, 7, 9, 11 }, idea.verse.length), 4);
        idea.chorus = makeCycle(rng, other({ 5, 7 }, idea.drive.length), 4);
        idea.cymbal = other({ 3, 5, 6 }, 0);
    }
    return idea;
}

//==============================================================================
// The bars of the song.

Grid cycleBar(const Cycle& cycle, int partBar)
{
    Grid grid {};
    const auto offset = (partBar % cycle.span) * steps;
    for (int step = 0; step < steps; ++step)
        grid[static_cast<size_t>(step)] = cycle.cell[static_cast<size_t>((offset + step) % cycle.length)];
    return grid;
}

Grid verseBar(const Idea& idea, int partBar)
{
    return idea.verse.length > 0 ? cycleBar(idea.verse, partBar) : idea.riff[static_cast<size_t>(partBar % 2)];
}

/** The chorus: the chords of the lead sheet, struck on the skeleton of the riff. */
Grid chorusBar(const Idea& idea, int partBar, bool busy)
{
    const auto source = idea.chorus.length > 0 ? cycleBar(idea.chorus, partBar) : idea.riff[static_cast<size_t>(partBar % 2)];
    Grid grid {};
    if ((idea.chorusMode == 1 || busy) && idea.chorus.length == 0)
        write(grid, 0, "D---d-U---U-d-U-");
    for (int step = 0; step < steps; ++step)
        if (source[static_cast<size_t>(step)].accent && sounds(source[static_cast<size_t>(step)].kind))
        {
            grid[static_cast<size_t>(step)] = { 'D', 0, true };
            // A chord pushed ahead of the eighth takes its place.
            if (step % 2 == 1 && step + 1 < steps && ! source[static_cast<size_t>(step + 1)].accent)
                grid[static_cast<size_t>(step + 1)] = {};
            // ... and no filling stroke crowds it from the other side.
            if (step % 2 == 1 && ! grid[static_cast<size_t>(step - 1)].accent)
                grid[static_cast<size_t>(step - 1)] = {};
        }
    if (idea.chorus.length == 0 || partBar % idea.chorus.span == 0)
        grid[0] = { 'D', 0, true };
    if (countBits(onsetsOf(grid)) < 2 && ! sounds(grid[8].kind))
        grid[8] = { 'd' };
    return grid;
}

/** The pre-chorus: the skeleton as stop time, or driven in open eighths. */
Grid preBar(const Idea& idea, int partBar, bool stops)
{
    const auto source = idea.drive.length > 0 ? cycleBar(idea.drive, partBar) : idea.riff[static_cast<size_t>(partBar % 2)];
    Grid grid {};
    if (! stops)
        for (int step = 0; step < steps; step += 2)
            grid[static_cast<size_t>(step)].kind = 'x';
    for (int step = 0; step < steps; ++step)
        if (source[static_cast<size_t>(step)].accent && sounds(source[static_cast<size_t>(step)].kind))
        {
            grid[static_cast<size_t>(step)] = { stops ? 'S' : 'X', 0, true };
            if (step % 2 == 1 && step + 1 < steps && ! source[static_cast<size_t>(step + 1)].accent)
                grid[static_cast<size_t>(step + 1)] = {};
        }
    if (idea.drive.length == 0 && ! sounds(grid[0].kind))
        grid[0] = { stops ? 'S' : 'X', 0, true };
    return grid;
}

/** The bridge: the riff at half speed, its chords ringing - or only its accents, the rest silence. */
Grid bridgeBar(const Idea& idea, int partBar)
{
    Grid grid {};
    if (idea.drive.length > 0)
    {
        grid = cycleBar(idea.drive, partBar);
        if (idea.bridgeMode == 1)
            for (auto& slot : grid)
                slot = slot.accent ? Slot { slot.kind == 'N' ? 'N' : 'S', slot.degree, true } : Slot {};
        return grid;
    }
    if (idea.bridgeMode == 0)
    {
        for (int step = 0; step < steps; ++step)
        {
            const auto& slot = idea.riff[0][static_cast<size_t>(step)];
            if (! slot.accent || ! sounds(slot.kind) || (2 * step) / steps != partBar % 2)
                continue;
            grid[static_cast<size_t>((2 * step) % steps)] = { slot.kind == 'N' ? 'N' : 'D', slot.degree, true };
        }
        if (! sounds(grid[0].kind))
            grid[0] = { 'D', 0, true };
        return grid;
    }
    const auto& source = idea.riff[static_cast<size_t>(partBar % 2)];
    for (int step = 0; step < steps; ++step)
        if (const auto& slot = source[static_cast<size_t>(step)]; slot.accent && sounds(slot.kind))
            grid[static_cast<size_t>(step)] = { slot.kind == 'N' ? 'N' : 'S', slot.degree, true };
    return grid;
}

/** Under the palm: what was open is muted, the notes stay. */
Grid muted(Grid grid, bool accentsOnly)
{
    for (auto& slot : grid)
    {
        if (! sounds(slot.kind))
        {
            slot = {};
            continue;
        }
        if (accentsOnly && ! slot.accent)
        {
            slot = {};
            continue;
        }
        if (isOpen(slot.kind))
        {
            slot.kind = 'm';
            slot.level = accentsOnly ? 0.72 : 0.9;
        }
    }
    return grid;
}

Kind kindOf(const SongForm& form, int index)
{
    const auto bar = form.firstBar + index;
    const auto energy = form.bars[static_cast<size_t>(index)];
    if (energy == Energy::ending)
        return Kind::ending;
    const auto dynamic = form.hasDynamics();
    const auto steady = dynamic ? form.steadyLevel(bar) : 1.0;
    if (dynamic && steady < accompaniment::dynamicsSilent)
        return Kind::rest;
    if (dynamic && steady < accompaniment::dynamicsSparse)
        return Kind::whisper;
    const auto quiet = dynamic && steady < accompaniment::dynamicsQuiet;
    using Role = grooves::PartRole;
    const auto role = static_cast<size_t>(index) < form.roles.size() ? static_cast<Role>(form.roles[static_cast<size_t>(index)]) : Role::unknown;
    auto kind = energy == Energy::verse ? Kind::verse : energy == Energy::chorus ? Kind::chorus : Kind::pre;
    switch (role)
    {
        case Role::intro:
        case Role::verse: kind = Kind::verse; break;
        case Role::chorus:
        case Role::outro: kind = Kind::chorus; break;
        case Role::preChorus: kind = Kind::pre; break;
        case Role::bridge: kind = Kind::bridge; break;
        case Role::unknown: break;
    }
    // A quiet pre-chorus or bridge keeps its own figure, only the band around it steps back.
    if (quiet && (kind == Kind::verse || kind == Kind::chorus))
        return Kind::quiet;
    if (kind == Kind::verse && dynamic && steady >= accompaniment::dynamicsLoud)
        return Kind::loud;
    return kind;
}

bool plays(Kind kind) noexcept { return kind != Kind::rest && kind != Kind::ending; }

/** How a phrase of this kind ends. */
Tail chooseTail(Rng& rng, Kind kind, bool big, int poly, bool nextPlays, bool nextQuieter, bool intoEnding)
{
    if (nextQuieter)
        return rng.chance(0.5) ? Tail::stop : Tail::none; // nothing announces what is quieter
    const auto on = [](bool yes, int weight) { return yes ? weight : 0; };
    const auto chorus = kind == Kind::chorus;
    static const Tail tails[] { Tail::none, Tail::fill, Tail::run, Tail::stop, Tail::push, Tail::hemiola, Tail::triplets, Tail::quintuplets, Tail::five };
    return tails[rng.pick({ big ? 0 : 12,
                            big ? 12 : 30,
                            on(nextPlays || intoEnding, big ? 30 : 22),
                            big ? 22 : 9,
                            on(nextPlays, big ? 14 : 16),
                            on(poly >= 1, big ? 18 : 12),
                            on(poly >= 3, chorus ? 20 : 12),
                            on(poly >= 4, 14),
                            on(poly >= 4 && (chorus || kind == Kind::bridge), 16) })];
}

void clearFrom(Grid& grid, int from)
{
    for (int step = std::max(0, from); step < steps; ++step)
        grid[static_cast<size_t>(step)] = {};
}

/** What a guitar makes of the bar's riff. */
enum class Voice
{
    riff,     // as written
    skeleton, // only its accents
    hold,     // one chord on the one, ringing
    high,     // its accents as a note and its octave: a second line above the riff
    rest
};
struct Voicing
{
    Voice lead = Voice::riff, other = Voice::riff;
    bool bassOut = false, answer = false, clean = false;
    int drums = 0;
};

/** The riff as one guitar plays it; from the tail on every guitar plays what is written. */
Grid voiced(const Grid& grid, Voice voice, int from, Kind kind, bool tied)
{
    if (voice == Voice::riff)
        return grid;
    auto result = grid;
    for (int step = 0; step < std::min(from, steps); ++step)
    {
        auto& slot = result[static_cast<size_t>(step)];
        const auto keep = slot.accent && sounds(slot.kind);
        switch (voice)
        {
            case Voice::skeleton:
                if (! keep)
                    slot = {};
                break;
            case Voice::high:
                if (! keep)
                    slot = {};
                else if (slot.kind == 'X' || slot.kind == 'S' || slot.kind == 'N' || slot.kind == 'x' || slot.kind == 'm')
                {
                    slot.kind = 'O';
                    slot.level = 0.8;
                }
                break;
            case Voice::hold:
            case Voice::rest:
            case Voice::riff:
                slot = {};
                break;
        }
    }
    if (voice == Voice::hold && from > 0 && ! tied)
    {
        result[0] = { kind == Kind::chorus ? 'D' : 'X', 0, true };
        result[0].level = 0.86;
    }
    return result;
}

/** Writes the end of a phrase into the bar; tuplets go to extras. */
void applyTail(Bar& bar, Grid& grid, std::vector<Event>& extras, Rng& rng)
{
    const auto kind = bar.kind;
    const auto soft = kind == Kind::quiet || kind == Kind::whisper;
    const auto wide = kind == Kind::chorus || kind == Kind::pre || kind == Kind::loud || kind == Kind::bridge;
    const auto chordKind = kind == Kind::chorus ? 'D' : 'X';
    const auto noteKind = wide ? 'O' : 'N';
    const auto accent = [&](int step, char symbol, int degree = 0)
    {
        auto& slot = grid[static_cast<size_t>(step)];
        slot = { soft && isOpen(symbol) ? 'm' : symbol, degree, true };
        if (soft)
            slot.level = 0.9;
        return &slot;
    };
    switch (bar.tail)
    {
        case Tail::none:
            break;
        case Tail::fill:
        {
            const auto shape = rng.below(4);
            if (bar.big)
            {
                bar.from = 8;
                clearFrom(grid, 8);
                if (shape == 0)
                    for (int step = 8; step < steps; step += 2)
                        accent(step, chordKind)->level = 0.84 + 0.02 * (step - 8);
                else if (shape == 1)
                    for (int step = 8; step < steps; step += 3)
                        accent(step, 'S'); // three against the last two beats
                else if (shape == 2)
                    for (int step = 8; step < steps; step += 2)
                        accent(step, noteKind, 4 - (step - 8) / 2); // down the ladder onto the next root
                else
                {
                    write(grid, 8, "mnmn");
                    accent(12, chordKind);
                    accent(14, chordKind);
                }
            }
            else
            {
                bar.from = 12;
                clearFrom(grid, 12);
                if (shape == 0)
                    accent(12, chordKind), accent(14, chordKind);
                else if (shape == 1)
                    write(grid, 12, "mn"), accent(14, chordKind);
                else if (shape == 2)
                    accent(12, noteKind, 2), accent(14, noteKind, 1);
                else
                    accent(12, 'x'), accent(14, 'x'), accent(15, 'x');
            }
            break;
        }
        case Tail::run:
        case Tail::build:
        {
            // A run through the scale into the root of the next chord, or the chord itself, harder and harder.
            const auto build = bar.tail == Tail::build;
            const auto quick = ! build && rng.chance(bar.big ? 0.3 : 0.4);
            const auto count = build || bar.big ? 4 : quick ? 4 : 2;
            const auto stride = quick ? 1 : 2;
            bar.from = steps - count * stride;
            clearFrom(grid, bar.from);
            const auto sign = rng.chance(0.68) ? -1 : 1;
            const auto chords = build && ! soft && rng.chance(0.45);
            for (int index = 0; index < count; ++index)
            {
                auto* slot = accent(bar.from + index * stride, chords ? chordKind : kind == Kind::whisper ? 'm' : noteKind);
                if (! chords)
                    slot->approach = sign * (count - index);
                const auto grow = static_cast<double>(index) / std::max(1, count - 1);
                slot->level = build ? (soft ? 0.62 : 0.8) + (soft ? 0.34 : 0.2) * grow : 0.84 + 0.12 * grow;
            }
            break;
        }
        case Tail::stop:
        {
            // One last hit, then nothing: the hole belongs to the drums, or to nobody.
            const auto at = bar.big ? (rng.chance(0.5) ? 4 : 8) : (rng.chance(0.5) ? 8 : 12);
            clearFrom(grid, at);
            accent(at, 'S');
            bar.from = at;
            break;
        }
        case Tail::push:
        {
            bar.from = 14;
            clearFrom(grid, 14);
            accent(14, chordKind)->ahead = true;
            break;
        }
        case Tail::hemiola:
        {
            // Dotted eighths across the bar: four against three.
            bar.from = 0;
            clearFrom(grid, 0);
            for (int step = 0; step < steps - 1; step += 3)
                accent(step, kind == Kind::chorus ? 'D' : kind == Kind::bridge ? 'X' : 'S');
            break;
        }
        case Tail::triplets:
        {
            // Three chords spread evenly over two beats or the whole bar, against the drums' sixteenths.
            bar.from = bar.big && rng.chance(0.4) ? 0 : 8;
            clearFrom(grid, bar.from);
            for (int index = 0; index < 3; ++index)
                extras.push_back({ bar.from + index * (steps - bar.from) / 3.0, kind == Kind::chorus ? Art::down : Art::chord, 0, 0.95, 0.0, true });
            break;
        }
        case Tail::quintuplets:
        {
            // Five notes on the last beat, into the next root.
            bar.from = 12;
            clearFrom(grid, 12);
            const auto sign = rng.chance(0.68) ? -1 : 1;
            for (int index = 0; index < 5; ++index)
                extras.push_back({ 12.0 + index * 0.8, wide ? Art::octave : Art::note, 0, 0.82 + 0.035 * index, 0.0, true, sign * (5 - index) });
            break;
        }
        case Tail::five:
        {
            // Five chords spread evenly over the four beats.
            bar.from = 0;
            clearFrom(grid, 0);
            for (int index = 0; index < 5; ++index)
                extras.push_back({ index * 3.2, kind == Kind::chorus ? Art::down : Art::chord, 0, index == 0 ? 1.0 : 0.93, 0.0, true });
            break;
        }
    }
}

Event eventOf(const Slot& slot, int step)
{
    Event event;
    event.at = step;
    event.degree = slot.degree;
    event.accent = slot.accent;
    event.approach = slot.approach;
    event.ahead = slot.ahead;
    switch (slot.kind)
    {
        case 'X': event.art = Art::chord; event.level = 0.95; break;
        case 'S': event.art = Art::stab; event.level = 0.95; break;
        case 'N': event.art = Art::note; event.level = 0.9; break;
        case 'O': event.art = Art::octave; event.level = 0.92; break;
        case 'x': event.art = Art::dyad; event.level = 0.78; break;
        case 'm': event.art = Art::mute; event.level = 0.8; break;
        case 'n': event.art = Art::mute; event.level = 0.66; break;
        case 'D': event.art = Art::down; event.level = step == 0 ? 1.0 : 0.92; break;
        case 'd': event.art = Art::down; event.level = 0.82; break;
        case 'U': event.art = Art::up; event.level = 0.6; break;
        default: event.art = Art::damp; event.level = 0.0; break;
    }
    if (slot.level > 0.0)
        event.level = slot.level;
    return event;
}

/** The bass of a bar: with the riff note for note, or under the chorus with a line of its own. */
std::vector<Event> bassOf(const Bar& bar, const Grid& grid, const std::vector<Event>& extras, const Idea& idea, bool busy, bool approach, Rng& rng)
{
    std::vector<Event> notes;
    const auto note = [&](double at, int degree, double level, double length = 0.0)
    {
        Event event;
        event.at = at;
        event.art = Art::note;
        event.degree = degree;
        event.level = level;
        event.length = length;
        notes.push_back(event);
        return &notes.back();
    };
    if (bar.kind == Kind::ending)
    {
        note(0.0, 0, 0.95);
        return notes;
    }
    const auto own = bar.kind == Kind::chorus;
    if (bar.kind == Kind::whisper)
        note(0.0, 0, 0.75, std::min(bar.from, steps) - 0.4);
    for (int step = bar.kind == Kind::whisper ? bar.from : 0; step < steps; ++step)
    {
        const auto& slot = grid[static_cast<size_t>(step)];
        if (slot.kind == '_')
        {
            Event stop;
            stop.at = step;
            stop.art = Art::damp;
            notes.push_back(stop);
            continue;
        }
        if (! sounds(slot.kind))
            continue;
        if (own && step < bar.from)
        {
            // Under ringing chords: the root on the beats, the octave where the chords push, the fifth to turn.
            if (slot.kind != 'D')
                continue;
            const auto degree = step == 0 ? 0 : step % 4 == 0 ? (step == 8 && rng.chance(0.3) ? 3 : 0) : rng.chance(idea.pops) ? 5 : 0;
            note(step, degree, step == 0 ? 0.95 : 0.88);
            continue;
        }
        switch (slot.kind)
        {
            case 'X': case 'S': case 'D': case 'd': case 'N': case 'O':
            {
                auto* played = note(step, slot.degree, slot.level > 0.0 ? slot.level : slot.accent ? 0.92 : 0.84, slot.kind == 'S' ? 1.6 : 0.0);
                played->approach = slot.approach;
                played->ahead = slot.ahead;
                break;
            }
            case 'x':
                if (step % 2 == 0)
                    note(step, 0, slot.level > 0.0 ? slot.level : 0.8);
                break;
            case 'm':
                if (step % 2 == 0)
                {
                    auto* played = note(step, slot.degree, slot.level > 0.0 ? std::min(0.9, slot.level) : 0.78, 1.3);
                    played->approach = slot.approach;
                }
                break;
            default:
                break;
        }
    }
    if (own && busy)
        for (int step = 2; step < std::min(bar.from, steps); step += 2)
            if (std::none_of(notes.begin(), notes.end(), [&](const Event& event) { return std::abs(event.at - step) < 0.5; }))
                note(step, 0, 0.76, 1.5);
    for (const auto& extra : extras)
    {
        auto* played = note(extra.at, extra.degree, extra.level);
        played->approach = extra.approach;
        played->ahead = extra.ahead;
    }
    if (own && approach && bar.tail == Tail::none)
    {
        // Into the next chord: the two notes below or above its root.
        notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Event& event) { return event.at >= 11.5; }), notes.end());
        const auto sign = rng.chance(0.6) ? -1 : 1;
        if (rng.chance(0.55))
            note(12.0, 0, 0.84)->approach = sign * 2;
        note(14.0, 0, 0.88)->approach = sign;
    }
    std::stable_sort(notes.begin(), notes.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
    return notes;
}

int partLengthAt(const SongForm& form, int index)
{
    if (static_cast<size_t>(index) < form.partLengths.size() && form.partLengths[static_cast<size_t>(index)] > 0)
        return form.partLengths[static_cast<size_t>(index)];
    // Not said: the bars up to the next part.
    const auto count = static_cast<int>(form.partBars.size());
    auto end = index + 1;
    while (end < count && form.partBars[static_cast<size_t>(end)] > form.partBars[static_cast<size_t>(end - 1)])
        ++end;
    return (index < count ? form.partBars[static_cast<size_t>(index)] : 0) + end - index;
}
} // namespace

//==============================================================================

const Bar* Plan::at(int bar) const noexcept
{
    const auto index = bar - firstBar;
    return juce::isPositiveAndBelow(index, static_cast<int>(bars.size())) ? &bars[static_cast<size_t>(index)] : nullptr;
}

juce::StringArray polyNames()
{
    return { text("Aus – alles im Takt"), text("Leicht – Akzente in Dreiern, Hemiolen"), text("Mittel – Riff-Zellen laufen gegen den Takt"),
             text("Stark – 5er, 7er, 9er über vier Takte, Triolen gegen Sechzehntel"), text("Insane – drei Metren zugleich, 5 gegen 4") };
}

juce::StringArray soloNames()
{
    return { text("Volle Band – das Riff läuft durch"), text("Frage und Antwort – jeder zweite Takt gehört dir"), text("Bühne frei – die Band begleitet nur") };
}

juce::String drumStyle()
{
    return text("Zum Riff");
}

juce::String describe(const JamIdea& wanted)
{
    const auto idea = roll(wanted);
    auto words = text(characters[idea.character].name);
    const auto dot = juce::String(juce::CharPointer_UTF8(" \xc2\xb7 "));
    const auto poly = juce::jlimit(0, maxPoly, wanted.poly);
    if (poly == 1)
        words << dot << text("Akzente in Dreiern");
    else if (idea.verse.length > 0)
    {
        words << dot << idea.verse.length << text("/16 gegen 4/4");
        if (idea.drive.length > 0)
            words << text(", dazu ") << idea.drive.length << "/16";
        if (idea.chorus.length > 0)
            words << text(" und ") << idea.chorus.length << "/16";
        if (idea.cymbal > 0)
            words << dot << text("Becken alle ") << idea.cymbal << text(" Sechzehntel");
    }
    if (const auto solo = juce::jlimit(0, maxSolo, wanted.solo); solo > 0)
        words << dot << (solo == 1 ? text("Frage und Antwort") : text("Bühne frei"));
    return words;
}

std::shared_ptr<const Plan> compose(const SongForm& form)
{
    auto plan = std::make_shared<Plan>();
    plan->idea = form.idea;
    plan->firstBar = form.firstBar;
    const auto count = static_cast<int>(form.bars.size());
    plan->bars.resize(static_cast<size_t>(count));
    if (count == 0)
        return plan;
    const auto idea = roll(form.idea);
    const auto poly = juce::jlimit(0, maxPoly, form.idea.poly);
    const auto dynamic = form.hasDynamics();
    const auto seed = static_cast<juce::uint64>(static_cast<juce::int64>(form.idea.seed));
    std::vector<Grid> grids(static_cast<size_t>(count));
    std::vector<std::vector<Event>> extras(static_cast<size_t>(count));
    const auto partBarAt = [&](int index) { return static_cast<size_t>(index) < form.partBars.size() ? form.partBars[static_cast<size_t>(index)] : 0; };
    const auto numberAt = [&](int index) { return static_cast<size_t>(index) < form.partNumbers.size() ? form.partNumbers[static_cast<size_t>(index)] : 0; };

    // What every bar is, and the riff as its part plays it.
    for (int index = 0; index < count; ++index)
    {
        auto& bar = plan->bars[static_cast<size_t>(index)];
        auto& grid = grids[static_cast<size_t>(index)];
        bar.kind = kindOf(form, index);
        const auto partBar = partBarAt(index), partLength = partLengthAt(form, index);
        const auto steady = dynamic ? form.steadyLevel(form.firstBar + index) : 1.0;
        const Cycle* cycle = nullptr;
        switch (bar.kind)
        {
            case Kind::rest:
                break;
            case Kind::whisper:
                grid = muted(verseBar(idea, partBar), true);
                bar.second = false;
                cycle = &idea.verse;
                break;
            case Kind::quiet:
                grid = muted(verseBar(idea, partBar), false);
                cycle = &idea.verse;
                break;
            case Kind::verse:
                grid = verseBar(idea, partBar);
                cycle = &idea.verse;
                break;
            case Kind::loud:
                grid = verseBar(idea, partBar);
                for (auto& slot : grid)
                    if (slot.kind == 'N' && slot.accent)
                        slot.kind = 'O'; // the notes of the riff in octaves
                cycle = &idea.verse;
                break;
            case Kind::chorus:
                grid = chorusBar(idea, partBar, dynamic && steady >= 0.9);
                cycle = &idea.chorus;
                break;
            case Kind::pre:
                bar.mode = idea.preMode == 1 || (idea.preMode == 2 && partBar < partLength / 2) ? 1 : 0;
                grid = preBar(idea, partBar, bar.mode == 1);
                cycle = &idea.drive;
                break;
            case Kind::bridge:
                bar.mode = idea.bridgeMode;
                grid = bridgeBar(idea, partBar);
                cycle = &idea.drive;
                break;
            case Kind::ending:
                grid[0] = { 'D', 0, true };
                grid[0].level = 1.0;
                break;
        }
        if (cycle != nullptr && cycle->length > 0)
        {
            bar.cycle = cycle->length;
            bar.phase = (partBar % cycle->span) * steps;
        }
    }

    // How the phrases end: within a part not twice the same way.
    auto before = Tail::none;
    for (int index = 0; index < count; ++index)
    {
        auto& bar = plan->bars[static_cast<size_t>(index)];
        if (partBarAt(index) == 0)
            before = Tail::none;
        if (! plays(bar.kind))
            continue;
        const auto barNumber = form.firstBar + index;
        const auto partBar = partBarAt(index), partLength = partLengthAt(form, index);
        const auto next = index + 1 < count ? plan->bars[static_cast<size_t>(index + 1)].kind : Kind::rest;
        const auto last = partBar == partLength - 1 || next == Kind::ending;
        Rng rng(mix(mix(seed, 0x7A11), static_cast<juce::uint64>((static_cast<int>(bar.kind) * 131 + numberAt(index)) * 4099 + partBar)));
        if (form.lift(barNumber))
            bar.tail = Tail::build;
        else if ((form.variation(barNumber) || next == Kind::ending) && bar.kind != Kind::whisper && bar.kind != Kind::quiet)
        {
            // A cell that runs across the phrase is not cut short in its middle.
            const auto span = bar.cycle > 0 ? (bar.kind == Kind::chorus ? idea.chorus.span : bar.kind == Kind::pre || bar.kind == Kind::bridge ? idea.drive.span : idea.verse.span) : 1;
            if (last || (partBar + 1) % span == 0)
            {
                const auto quieter = dynamic && index + 1 < count && form.level(barNumber + 1) < form.level(barNumber) - 0.1;
                for (int attempt = 0; attempt < 4; ++attempt)
                {
                    bar.tail = chooseTail(rng, bar.kind, last, poly, plays(next) && next != Kind::whisper, quieter || next == Kind::rest, next == Kind::ending);
                    if (bar.tail != before || bar.tail == Tail::none)
                        break;
                }
                if (bar.tail != Tail::none)
                    before = bar.tail;
            }
        }
        bar.big = last;
        if (bar.tail != Tail::none)
            applyTail(bar, grids[static_cast<size_t>(index)], extras[static_cast<size_t>(index)], rng);
    }

    // The arranger: who plays what. A song that starts with the riff lets the band come in,
    // the second guitar gets parts of its own, and the player gets the room asked for.
    std::vector<Voicing> voicings(static_cast<size_t>(count));
    {
        const auto solo = juce::jlimit(0, maxSolo, form.idea.solo);
        auto part = -1, entrance = 0, verseOther = 0;
        auto drop = false;
        for (int index = 0; index < count; ++index)
        {
            const auto& bar = plan->bars[static_cast<size_t>(index)];
            const auto partBar = partBarAt(index), partLength = partLengthAt(form, index);
            if (partBar == 0 || part < 0)
            {
                ++part;
                Rng rng(mix(mix(seed, 0xA22A), static_cast<juce::uint64>(part)));
                entrance = rng.below(3);
                verseOther = rng.below(2);
                drop = rng.chance(0.4);
            }
            auto& voicing = voicings[static_cast<size_t>(index)];
            if (! plays(bar.kind))
                continue;
            const auto verseLike = bar.kind == Kind::verse || bar.kind == Kind::quiet || bar.kind == Kind::loud;
            const auto firstHalf = partBar < std::max(1, partLength / 2);
            // The clean guitar's parts: whatever is quiet, the intro, and - by the idea - the first half of
            // the first verse and the bridge. The rhythm guitars rest there and come back with the tail.
            if (form.clean)
            {
                using Role = grooves::PartRole;
                const auto role = static_cast<size_t>(index) < form.roles.size() ? static_cast<Role>(form.roles[static_cast<size_t>(index)]) : Role::unknown;
                Rng taste(mix(seed, 0xC1EA));
                const auto cleanVerse = taste.chance(0.5), cleanBridge = taste.chance(0.65), cleanIntro = taste.chance(0.7);
                const auto opening = taste.below(3);
                if (bar.kind == Kind::whisper || bar.kind == Kind::quiet
                    || (role == Role::intro && bar.kind == Kind::verse && cleanIntro)
                    || (bar.kind == Kind::verse && role != Role::intro && numberAt(index) == 0 && cleanVerse && firstHalf && partLength >= 4)
                    || (bar.kind == Kind::bridge && cleanBridge))
                {
                    voicing.clean = true;
                    voicing.lead = voicing.other = Voice::rest;
                    if (role == Role::intro && bar.kind == Kind::verse && firstHalf && partLength >= 4 && opening > 0)
                    {
                        voicing.bassOut = true; // the song opens with the clean guitar alone or over the cymbals
                        voicing.drums = opening == 1 ? 2 : 1;
                    }
                    continue;
                }
            }
            if (bar.kind == Kind::whisper)
                continue;
            if (verseLike && part == 0 && partLength >= 4)
            {
                if (firstHalf)
                    switch (entrance)
                    {
                        case 0: // one guitar states the riff alone
                            voicing.other = Voice::rest;
                            voicing.bassOut = true;
                            voicing.drums = 2;
                            break;
                        case 1: // bass and drums play it, the guitar marks its accents
                            voicing.lead = Voice::skeleton;
                            voicing.other = Voice::rest;
                            break;
                        default: // a guitar over the cymbals
                            voicing.other = Voice::rest;
                            voicing.bassOut = true;
                            voicing.drums = 1;
                            break;
                    }
            }
            else if (verseLike && bar.kind != Kind::loud)
            {
                if (numberAt(index) == 0)
                {
                    if (firstHalf)
                        voicing.other = verseOther == 0 ? Voice::rest : Voice::hold; // the second guitar comes in halfway
                }
                else
                {
                    voicing.other = Voice::high; // a later verse: a line above the riff
                    if (drop && partBar < 2 && partLength >= 8)
                    {
                        voicing.bassOut = true; // ... and it starts thin
                        voicing.drums = 1;
                    }
                }
            }
            else if (bar.kind == Kind::bridge && firstHalf)
                voicing.other = Voice::hold;

            if (solo >= 1 && (verseLike || bar.kind == Kind::bridge))
            {
                if (partBar % 2 == 1)
                {
                    voicing.lead = Voice::hold; // the answer is the player's
                    voicing.other = Voice::rest;
                    voicing.answer = true;
                }
                else if (solo >= 2)
                {
                    voicing.lead = Voice::skeleton;
                    voicing.other = Voice::rest;
                }
            }
            if (solo >= 2 && bar.kind == Kind::chorus)
                voicing.other = Voice::hold;
        }
    }

    // A chord struck early is not struck again; then the players' notes.
    for (int index = 0; index < count; ++index)
    {
        auto& bar = plan->bars[static_cast<size_t>(index)];
        auto& grid = grids[static_cast<size_t>(index)];
        if (bar.tail == Tail::push)
        {
            auto tied = false;
            if (index + 1 < count)
            {
                auto& nextBar = plan->bars[static_cast<size_t>(index + 1)];
                auto& first = grids[static_cast<size_t>(index + 1)][0];
                if (plays(nextBar.kind) && (first.kind == 'X' || first.kind == 'D' || first.kind == 'd') && first.degree == 0)
                {
                    first = {};
                    nextBar.tied = tied = true;
                }
            }
            if (! tied)
                grid[14].ahead = false; // nothing to tie to: an accent on the chord that is there
        }
    }
    for (int index = 0; index < count; ++index)
    {
        auto& bar = plan->bars[static_cast<size_t>(index)];
        const auto& grid = grids[static_cast<size_t>(index)];
        if (bar.kind == Kind::rest)
            continue;
        const auto& voicing = voicings[static_cast<size_t>(index)];
        bar.hits = accentsOf(grid); // the riff itself: bass and drums go on playing it
        bar.answer = voicing.answer;
        bar.clean = voicing.clean;
        bar.bassOut = voicing.bassOut;
        bar.drumRole = voicing.drums;
        const auto eventsOf = [&](Voice voice, bool tied)
        {
            const auto own = voiced(grid, voice, bar.from, bar.kind, tied);
            std::vector<Event> events;
            for (int step = 0; step < steps; ++step)
                if (own[static_cast<size_t>(step)].kind != '-')
                    events.push_back(eventOf(own[static_cast<size_t>(step)], step));
            for (const auto& extra : extras[static_cast<size_t>(index)])
                events.push_back(extra);
            std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
            return events;
        };
        const auto restedBefore = index > 0 && voicings[static_cast<size_t>(index - 1)].other == Voice::rest;
        bar.onsets = onsetsOf(voiced(grid, voicing.lead, bar.from, bar.kind, bar.tied));
        bar.guitar = eventsOf(voicing.lead, bar.tied);
        if (voicing.clean)
            bar.second = bar.kind != Kind::whisper || bar.from < steps; // (whispered bars had one guitar; it rests now)
        if (voicing.other == Voice::rest && bar.from >= steps)
            bar.second = false;
        else if (voicing.other != voicing.lead || (bar.tied && restedBefore))
            bar.other = eventsOf(voicing.other, bar.tied && ! restedBefore);
        Rng rng(mix(mix(seed, 0xBA55), static_cast<juce::uint64>(index)));
        const auto steady = dynamic ? form.steadyLevel(form.firstBar + index) : 1.0;
        const auto nextPlays = index + 1 < count && plan->bars[static_cast<size_t>(index + 1)].kind != Kind::rest;
        bar.bass = bassOf(bar, grid, extras[static_cast<size_t>(index)], idea, idea.chorusMode == 1 || (dynamic && steady >= 0.9), nextPlays && rng.chance(0.6), rng);
        if (bar.bassOut)
            bar.bass.erase(std::remove_if(bar.bass.begin(), bar.bass.end(), [&](const Event& event) { return event.at < bar.from; }), bar.bass.end());
    }
    return plan;
}

//==============================================================================
// The players.

std::array<int, 5> ladder(const ChordTones& chord, juce::uint16 scale)
{
    const auto has = [&](int interval)
    {
        return std::any_of(chord.intervals.begin(), chord.intervals.end(), [&](int own) { return own % 12 == interval; });
    };
    const auto inScale = [&](int interval) { return scale == 0 || ((scale >> ((chord.root + interval) % 12)) & 1u) != 0; };
    // The third decides; a chord without one (E5, sus) takes what the key has there.
    const auto minor = has(3) || (! has(4) && (scale != 0 ? inScale(3) || ! inScale(4) : true));
    std::array<int, 5> notes = minor ? std::array<int, 5> { 0, 3, 5, 7, 10 } : std::array<int, 5> { 0, 2, 4, 7, 9 };
    if (! has(7))
        notes[3] = has(6) ? 6 : has(8) ? 8 : 7;
    if (has(11))
        notes[4] = minor ? 11 : 9;
    else if (has(10))
        notes[4] = 10;
    else if (has(9) && minor && ! has(10))
        notes[4] = 9;
    // Notes that are neither the chord's nor the key's move to the key's nearest.
    for (size_t index = 1; index < notes.size(); ++index)
    {
        if (has(notes[index]) || inScale(notes[index]))
            continue;
        for (const auto move : { -1, 1 })
        {
            const auto moved = notes[index] + move;
            if (inScale(moved) && moved > notes[index - 1] && (index + 1 == notes.size() ? moved < 12 : moved < notes[index + 1]))
            {
                notes[index] = moved;
                break;
            }
        }
    }
    return notes;
}

namespace
{
int ladderNote(const std::array<int, 5>& notes, int degree) noexcept
{
    degree = std::max(0, degree);
    return notes[static_cast<size_t>(degree % 5)] + 12 * (degree / 5);
}

/** The note so many steps of the scale from a root (below: negative); without a key a semitone, then whole tones. */
int approachNote(int root, int stepsAway, juce::uint16 scale, int lowest) noexcept
{
    const auto go = [&](int away)
    {
        auto pitch = root;
        const auto direction = away < 0 ? -1 : 1;
        for (int index = 0; index < std::abs(away); ++index)
        {
            if (scale == 0)
                pitch += direction * (index == 0 ? 1 : 2);
            else
                do
                    pitch += direction;
                while (((scale >> (((pitch % 12) + 12) % 12)) & 1u) == 0);
        }
        return pitch;
    };
    const auto pitch = go(stepsAway);
    return pitch < lowest ? go(-stepsAway) : pitch; // below the lowest string: from above
}

int powerFifth(const ChordTones& chord)
{
    const auto has = [&](int interval) { return std::find(chord.intervals.begin(), chord.intervals.end(), interval) != chord.intervals.end(); };
    return has(7) ? 7 : has(6) ? 6 : has(8) ? 8 : 7;
}
} // namespace

MidiNotes notes(const Plan& plan, const SongForm& form, const std::vector<ChordSymbol>& chords, const AccompanimentStyle& style,
                double quartersPerBar, double fromBar)
{
    MidiNotes out;
    const auto guitar = style.layer == AccompanimentStyle::Layer::guitar;
    struct Chord
    {
        double from, to;
        ChordTones tones;
    };
    std::vector<Chord> parsed;
    for (const auto& symbol : chords)
        if (const auto tones = accompaniment::parse(symbol.name); tones && symbol.length > 0.0)
            parsed.push_back({ symbol.bar, symbol.end(), *tones });
    if (parsed.empty())
        return out;
    const auto chordAt = [&](double bar) -> const Chord*
    {
        for (const auto& chord : parsed)
            if (bar >= chord.from - tolerance && bar < chord.to - tolerance)
                return &chord;
        return nullptr;
    };
    const auto scaleAt = [&](int bar) -> juce::uint16
    {
        const auto index = bar - form.firstBar;
        return juce::isPositiveAndBelow(index, static_cast<int>(form.scales.size())) ? form.scales[static_cast<size_t>(index)] : juce::uint16 { 0 };
    };
    const auto toQuarters = [&](double bar) { return (bar - fromBar) * quartersPerBar; };
    const auto sixteenth = quartersPerBar / steps;
    const auto dynamic = form.hasDynamics();
    const auto force = [&](double bar) { return dynamic ? 0.8 + 0.28 * form.level(bar) : 1.0; };
    const auto take = guitar ? style.take : style.take + 16;
    const auto doubling = guitar && style.take % 2 == 1;

    // Every stroke of the song in its order.
    struct Stroke
    {
        double position; // bars
        int bar;
        Event event;
        Kind kind;
    };
    std::vector<Stroke> strokes;
    const auto firstBar = static_cast<int>(std::floor(parsed.front().from + tolerance));
    const auto lastBar = static_cast<int>(std::ceil(parsed.back().to - tolerance));
    const auto restsIn = [&](const Bar* bar)
    {
        return bar == nullptr || bar->kind == Kind::rest || (doubling && ! bar->second) || (! guitar && bar->bassOut && bar->bass.empty())
               || (guitar && bar->clean && bar->guitar.empty());
    };
    for (int bar = firstBar; bar < lastBar; ++bar)
    {
        const auto* planned = plan.at(bar);
        if (restsIn(planned))
        {
            Event stop;
            stop.art = Art::damp; // nothing rings into a bar of rest
            strokes.push_back({ static_cast<double>(bar), bar, stop, Kind::rest });
            continue;
        }
        if (guitar && planned->clean)
        {
            Event stop;
            stop.art = Art::damp; // the clean guitar's bar: only the tail is played
            strokes.push_back({ static_cast<double>(bar), bar, stop, Kind::rest });
        }
        for (const auto& event : ! guitar ? planned->bass : doubling && ! planned->other.empty() ? planned->other : planned->guitar)
            if (const auto position = bar + event.at / steps; chordAt(position) != nullptr)
                strokes.push_back({ position, bar, event, planned->kind });
    }
    // A chord that starts where the riff has no stroke is struck where it stands, so that it is heard.
    for (const auto& chord : parsed)
    {
        const auto bar = static_cast<int>(std::floor(chord.from + tolerance));
        const auto* planned = plan.at(bar);
        if (restsIn(planned))
            continue;
        const auto at = (chord.from - bar) * steps;
        if (guitar && planned->clean && at < planned->from)
            continue; // the clean guitar plays the chord
        if (at < 1.0e-3 && (planned->tied || planned->cycle > 0))
            continue; // struck early, or the cell runs across the bar line
        const auto near = [&](const Stroke& stroke) { return stroke.bar == bar && stroke.event.art != Art::damp && std::abs(stroke.event.at - at) < 0.3; };
        if (std::any_of(strokes.begin(), strokes.end(), near))
            continue;
        strokes.erase(std::remove_if(strokes.begin(), strokes.end(), [&](const Stroke& stroke)
                                     { return stroke.bar == bar && stroke.event.at > at && stroke.event.at < at + 0.6; }), strokes.end());
        Event event;
        event.at = at;
        event.accent = true;
        event.level = 0.92;
        const auto soft = planned->kind == Kind::whisper || planned->kind == Kind::quiet;
        event.art = ! guitar ? Art::note : soft ? Art::mute : planned->kind == Kind::chorus || planned->kind == Kind::ending ? Art::down : Art::chord;
        strokes.push_back({ chord.from, bar, event, planned->kind });
    }
    std::stable_sort(strokes.begin(), strokes.end(), [](const Stroke& a, const Stroke& b) { return a.position < b.position; });

    std::vector<size_t> ringing;
    const auto cut = [&](double at)
    {
        for (const auto index : ringing)
            out[index].length = std::max(0.05, std::min(out[index].length, at - out[index].start));
        ringing.clear();
    };
    for (size_t number = 0; number < strokes.size(); ++number)
    {
        const auto& stroke = strokes[number];
        const auto& event = stroke.event;
        const auto id = static_cast<juce::int64>(std::llround(stroke.position * 960.0));
        const auto time = toQuarters(stroke.position);
        if (event.art == Art::damp)
        {
            cut(std::max(0.0, time - strokeGap));
            continue;
        }
        const auto* here = chordAt(stroke.position);
        if (here == nullptr)
            continue;
        // A pushed chord and the notes that lead to it belong to the chord of the next bar.
        const auto* after = chordAt(stroke.bar + 1.0 + 1.0e-4);
        const auto leads = event.ahead || event.approach != 0;
        const auto* target = leads && after != nullptr ? after : here;
        const auto scale = scaleAt(leads && after != nullptr ? stroke.bar + 1 : stroke.bar);
        const auto rungs = ladder(target->tones, scale);
        const auto ends = toQuarters((event.ahead && after != nullptr ? after : here)->to) - chordLift;
        const auto level = event.level * force(stroke.position);

        if (! guitar)
        {
            const auto at = std::max(0.0, time + 0.004 * noise(take, id, 0));
            const auto root = 28 + ((target->tones.root - 28) % 12 + 12) % 12;
            auto pitch = event.approach != 0 ? approachNote(28 + ((target->tones.bass - 28) % 12 + 12) % 12, event.approach, scale, 28)
                       : event.degree == 0 ? 28 + ((target->tones.bass - 28) % 12 + 12) % 12 : root + ladderNote(rungs, event.degree);
            if (pitch > 52)
                pitch -= 12;
            // One string: a note sounds until the next one, or until the hand stops it.
            auto until = ends;
            if (number + 1 < strokes.size())
                until = std::min(until, toQuarters(strokes[number + 1].position) - 0.02);
            if (event.length > 0.0)
                until = std::min(until, at + event.length * sixteenth);
            out.push_back({ at, std::max(0.08, until - at), pitch, accompaniment::openVelocity(level * (1.0 + 0.06 * noise(take, id, 1))) });
            continue;
        }

        auto art = event.art;
        if (stroke.kind != Kind::ending && style.rhythm == 0 && art != Art::mute)
            art = Art::mute; // all under the palm
        else if (stroke.kind != Kind::ending && style.rhythm == 2 && art == Art::mute)
            art = event.degree == 0 && event.approach == 0 ? Art::dyad : Art::note;
        const auto root = 40 + ((target->tones.root - 40) % 12 + 12) % 12; // E2 ... D#3: the two low strings
        const auto base = event.approach != 0 ? approachNote(root, event.approach, scale, 40) : root + ladderNote(rungs, event.degree);
        const auto plain = event.degree == 0 && event.approach == 0;
        // A chord on another degree keeps its fifth only where the key has it.
        const auto fifth = plain ? powerFifth(target->tones) : scale == 0 || ((scale >> ((base + 7) % 12)) & 1u) != 0 ? 7 : 0;
        std::vector<int> strings;
        switch (art)
        {
            case Art::mute: strings = plain ? std::vector<int> { base, base + fifth } : std::vector<int> { base }; break;
            case Art::note: strings = { base }; break;
            case Art::dyad: strings = { base, base + (fifth != 0 ? fifth : 12) }; break;
            case Art::octave: strings = { base, base + 12 }; break;
            case Art::up: strings = { base + 12, base + (fifth != 0 ? fifth : 12) }; break;
            case Art::chord:
            case Art::stab:
            case Art::down: strings = fifth != 0 ? std::vector<int> { base, base + fifth, base + 12 } : std::vector<int> { base, base + 12 }; break;
            case Art::damp: break;
        }
        if (art == Art::up && strings[0] == strings[1])
            strings.pop_back();
        const auto isMuted = art == Art::mute;
        const auto at = std::max(0.0, time + 0.011 * 0.5 * (noise(take, id, 0) + noise(take, id, 1)));
        if (art == Art::up)
        {
            // The strings struck again start anew; the others ring on.
            for (auto index = ringing.begin(); index != ringing.end();)
                if (std::find(strings.begin(), strings.end(), out[*index].pitch) != strings.end())
                {
                    out[*index].length = std::max(0.05, std::min(out[*index].length, at - out[*index].start));
                    index = ringing.erase(index);
                }
                else
                    ++index;
        }
        else
            cut(std::max(0.0, at - (isMuted ? strokeGap : 0.0)));
        const auto spread = art == Art::down ? (stroke.kind == Kind::ending ? 0.02 : 0.018) : art == Art::up ? 0.012
                          : art == Art::chord || art == Art::stab || art == Art::octave ? 0.01 : 0.006;
        const auto hand = level * (1.0 + 0.09 * noise(take, id, 2));
        for (size_t string = 0; string < strings.size(); ++string)
        {
            const auto start = at + (strings.size() > 1 ? spread * static_cast<double>(string) / static_cast<double>(strings.size() - 1) : 0.0);
            // The pick loses force across the strings.
            const auto struck = hand * std::pow(0.92, static_cast<double>(string)) * (1.0 + 0.03 * noise(take, id, 3 + static_cast<int>(string)));
            if (isMuted)
            {
                out.push_back({ start, 0.45, strings[string], accompaniment::mutedVelocity(struck) });
                continue;
            }
            const auto fixed = art == Art::stab ? stabLength : event.length > 0.0 ? event.length * sixteenth : 0.0;
            if (fixed <= 0.0)
                ringing.push_back(out.size());
            out.push_back({ start, std::max(0.05, fixed > 0.0 ? std::min(fixed, ends - start) : ends - start), strings[string], accompaniment::openVelocity(struck) });
        }
    }
    return out;
}

//==============================================================================
// The clean guitar.

std::array<int, 4> voicing(const ChordTones& chord, juce::uint16 scale, int seed)
{
    const auto has = [&](int interval)
    {
        return std::any_of(chord.intervals.begin(), chord.intervals.end(), [&](int own) { return own % 12 == interval; });
    };
    const auto inScale = [&](int interval) { return scale != 0 && ((scale >> ((chord.root + interval) % 12)) & 1u) != 0; };
    // What the chord says comes first; what it leaves open, the key decides.
    const auto third = has(4) ? 4 : has(3) ? 3 : has(5) ? 5 : has(2) ? 2 : inScale(3) && ! inScale(4) ? 3 : 4;
    const auto fifth = has(7) ? 7 : has(6) ? 6 : has(8) ? 8 : 7;
    const auto seventh = has(10) ? 10 : has(11) ? 11 : inScale(11) ? 11 : inScale(10) ? 10 : 0;
    const auto named = has(10) || has(11);
    const auto ninth = has(2) || inScale(2); // never the flat ninth
    auto root = 45 + ((chord.root - 45) % 12 + 12) % 12; // A2 ... G#3: the A and D strings
    if (root > 54)
        root -= 12; // high roots an octave down, on the low E string
    enum Colour { add9, seven, sus2, spread };
    Rng rng(mix(mix(static_cast<juce::uint64>(static_cast<juce::int64>(seed)), 0xC0102), static_cast<juce::uint64>(chord.root * 16 + third)));
    const auto colour = named ? seven
                              : static_cast<Colour>(rng.pick({ ninth ? 36 : 0, seventh != 0 && fifth == 7 ? 28 : 0, ninth && fifth == 7 ? 14 : 0, 22 }));
    switch (colour)
    {
        case add9: return { root, root + fifth, root + 14, root + 12 + third };
        case seven: return { root, root + fifth, root + seventh, root + 12 + third };
        case sus2: return { root, root + 7, root + 14, root + 19 };
        case spread: break;
    }
    return { root, root + fifth, root + 12, root + 12 + third };
}

MidiNotes clean(const Plan& plan, const SongForm& form, const std::vector<ChordSymbol>& chords, const AccompanimentStyle& style, double quartersPerBar, double fromBar)
{
    MidiNotes out;
    struct Chord
    {
        double from, to;
        ChordTones tones;
    };
    std::vector<Chord> parsed;
    for (const auto& symbol : chords)
        if (const auto tones = accompaniment::parse(symbol.name); tones && symbol.length > 0.0)
            parsed.push_back({ symbol.bar, symbol.end(), *tones });
    if (parsed.empty())
        return out;
    const auto chordAt = [&](double bar) -> const Chord*
    {
        for (const auto& chord : parsed)
            if (bar >= chord.from - tolerance && bar < chord.to - tolerance)
                return &chord;
        return nullptr;
    };
    const auto dynamic = form.hasDynamics();
    const auto sixteenth = quartersPerBar / steps;
    const auto seed = static_cast<juce::uint64>(static_cast<juce::int64>(plan.idea.seed));
    // The hand's figure over the four notes, in eighths; the answering bar takes the next one.
    static const int figures[][8] { { 0, 1, 2, 3, 2, 1, 2, 3 }, { 0, 2, 1, 2, 3, 2, 1, 2 }, { 0, 1, 3, 2, 0, 1, 3, 2 }, { 0, 3, 2, 3, 1, 3, 2, 3 } };
    Rng taste(mix(seed, 0xC1EA2));
    const auto figure = taste.below(4);
    const auto firstBar = static_cast<int>(std::floor(parsed.front().from + tolerance));
    const auto lastBar = static_cast<int>(std::ceil(parsed.back().to - tolerance));
    juce::uint32 id = 0;
    for (int barNumber = firstBar; barNumber < lastBar; ++barNumber)
    {
        const auto* bar = plan.at(barNumber);
        if (bar == nullptr || ! bar->clean)
            continue;
        const auto index = barNumber - form.firstBar;
        const auto scale = juce::isPositiveAndBelow(index, static_cast<int>(form.scales.size())) ? form.scales[static_cast<size_t>(index)] : juce::uint16 { 0 };
        const auto partBar = form.partBar(barNumber);
        const auto level = dynamic ? 0.8 + 0.28 * form.level(barNumber) : 1.0;
        const auto until = std::min(bar->from, steps);
        const auto& shape = figures[(figure + partBar % 2) % 4];
        const Chord* sounding = nullptr;
        const auto strike = [&](int step, int string, double force, double spread = 0.0)
        {
            const auto position = barNumber + static_cast<double>(step) / steps;
            const auto* chord = chordAt(position);
            if (chord == nullptr)
                return;
            if (chord != sounding)
                string = spread > 0.0 ? string : 0; // a new chord is heard from its root
            sounding = chord;
            const auto notes = voicing(chord->tones, scale, plan.idea.seed);
            // It rings until the chord goes or the band comes back, two bars at most.
            const auto ends = std::min({ chord->to, barNumber + static_cast<double>(until) / steps + (until >= steps ? 1.0 : 0.0), position + 2.0 });
            const auto start = (position - fromBar) * quartersPerBar + spread + 0.006 * noise(style.take, id, 0);
            const auto length = std::max(sixteenth, (ends - position) * quartersPerBar - spread);
            const auto struck = force * level * (1.0 + 0.07 * noise(style.take, id, 1));
            out.push_back({ std::max(0.0, start), length, notes[static_cast<size_t>(juce::jlimit(0, 3, string))], std::max(66, accompaniment::openVelocity(struck)) });
            ++id;
        };
        // Room for the player: in the answering bar the chord is left to ring, on the stage every bar.
        const auto solo = juce::jlimit(0, maxSolo, form.idea.solo);
        const auto leaves = bar->kind != Kind::whisper && (solo >= 2 || (solo == 1 && partBar % 2 == 1));
        if (leaves)
        {
            if (until > 0)
                for (int string = 0; string < 4; ++string)
                    strike(0, string, 0.8 - 0.04 * string, 0.035 * string);
            if (solo >= 2 && partBar % 2 == 0 && until > 10)
                strike(10, 3, 0.66); // one note of its own in the bars that were the riff's
        }
        else if (bar->kind == Kind::whisper)
        {
            // Barely there: one note a beat, the chord from the bottom up.
            for (int step = 0; step < until; step += 4)
                strike(step, shape[step / 4 * 2 % 8] == 0 && step > 0 ? 2 : (step / 4) % 4, step == 0 ? 0.46 : 0.42);
        }
        else if (bar->kind == Kind::bridge)
        {
            // The chord strummed and left to ring, single notes above it on the riff's accents.
            if (until > 0)
                for (int string = 0; string < 4; ++string)
                    strike(0, string, 0.78 - 0.04 * string, 0.035 * string);
            auto high = 0;
            for (int step = 4; step < until; ++step)
                if ((bar->hits >> step) & 1u || (step % 4 == 0 && step >= 8))
                    strike(step, 3 - (high++ % 3), 0.64);
        }
        else
        {
            // The riff's rhythm, played as an arpeggio: eighths, and where the riff has an accent off the
            // eighths, the top note comes early and the next eighth is left out.
            auto skip = -1;
            for (int step = 0; step < until; ++step)
            {
                const auto accent = ((bar->hits >> step) & 1u) != 0;
                if (step % 2 == 1)
                {
                    if (accent && step + 1 < until)
                    {
                        strike(step, 3, 0.86);
                        skip = step + 1;
                    }
                    continue;
                }
                if (step == skip)
                    continue;
                const auto string = shape[step / 2];
                strike(step, string, (string == 0 ? 0.9 : 0.78) + (accent ? 0.08 : 0.0) + (bar->kind == Kind::quiet ? -0.06 : 0.0));
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const MidiNote& a, const MidiNote& b) { return a.start < b.start; });
    return out;
}

//==============================================================================
// The drummer: a player with habits, not a table of grooves.

struct Drummer
{
    const char* name;
    double busy;  // ghost notes, pickups on the bass drum, how full the fills are
    int hat;      // the verse: 0 eighths with the beat, 1 broad quarters, 2 eighths pushed on the offbeat, 3 sixteenths with one hand
    int fills;    // 0 down the toms, 1 a snare roll into the toms, 2 linear with the bass drum, 3 heavy toms, 4 on the snare with accents
    bool barks;   // opens the hi-hat on the riff's offbeat accents
    int chorus;   // 0 ride, 1 open hi-hat, 2 crashes on every beat when it is loud, 3 ride with the bell on the beat
};
const Drummer drummers[] {
    { "der Solide", 0.2, 0, 0, false, 0 },
    { "der Treibende", 0.5, 2, 1, true, 1 },
    { "der Verspielte", 0.85, 3, 2, true, 0 },
    { "der Wuchtige", 0.35, 1, 3, false, 2 },
    { "der Feine", 0.6, 0, 4, true, 3 },
};

juce::uint64 drumSeed(const JamIdea& idea) noexcept { return mix(static_cast<juce::uint64>(static_cast<juce::int64>(idea.seed)), 0xD12); }

const Drummer& drummerOf(const JamIdea& idea, int variant)
{
    // The idea brings its drummer; every other variant is the next one at the kit.
    Rng feel(mix(drumSeed(idea), 0xD0D0));
    const auto players = static_cast<int>(std::size(drummers));
    return drummers[static_cast<size_t>(((feel.below(players) + variant) % players + players) % players)];
}

juce::String drummerName(const JamIdea& idea, int variant)
{
    return text(drummerOf(idea, variant).name);
}

std::vector<DrumBar> drums(const Plan& plan, const SongForm& form, int variant)
{
    std::vector<DrumBar> out(plan.bars.size());
    const auto idea = roll(plan.idea);
    const auto poly = juce::jlimit(0, maxPoly, plan.idea.poly);
    const auto seed = drumSeed(plan.idea);
    const auto& drummer = drummerOf(plan.idea, variant);
    Rng feel(mix(seed, static_cast<juce::uint64>(variant)));
    // The drummer's habits: what the hi-hat does in the verse, where the ghost notes fall, the cymbal of the chorus.
    const auto chorusCymbal = drummer.chorus;
    const auto preToms = feel.chance(0.5);
    const auto dynamic = form.hasDynamics();
    const auto count = static_cast<int>(plan.bars.size());
    const auto bandOf = [&](int index)
    {
        if (! dynamic)
            return 4;
        const auto level = form.steadyLevel(form.firstBar + index);
        return level < accompaniment::dynamicsSilent ? 0 : level < accompaniment::dynamicsSparse ? 1 : level < 0.4 ? 2 : level < 0.62 ? 3 : level < 0.85 ? 4 : 5;
    };
    const auto bit = [](juce::uint16 mask, int step) { return step >= 0 && step < steps && ((mask >> step) & 1u) != 0; };

    auto part = -1;
    for (int index = 0; index < count; ++index)
    {
        const auto& bar = plan.bars[static_cast<size_t>(index)];
        auto& lanes = out[static_cast<size_t>(index)];
        if (index == 0 || form.partBar(form.firstBar + index) == 0)
            ++part;
        if (bar.kind == Kind::rest)
            continue;
        const auto put = [&](Lane lane, int step, int velocity)
        {
            if (step >= 0 && step < steps)
                lanes[lane][static_cast<size_t>(step)] = static_cast<juce::uint8>(juce::jlimit(1, 127, velocity));
        };
        const auto clear = [&](Lane lane, int from, int to = steps)
        {
            for (int step = std::max(0, from); step < std::min(steps, to); ++step)
                lanes[lane][static_cast<size_t>(step)] = 0;
        };
        if (bar.kind == Kind::ending)
        {
            put(kick, 0, 120);
            put(crash, 0, 120);
            continue;
        }
        const auto barNumber = form.firstBar + index;
        const auto partBar = form.partBar(barNumber);
        const auto band = bandOf(index);
        Rng rng(mix(mix(seed, static_cast<juce::uint64>(variant) + 77), static_cast<juce::uint64>(index)));
        const auto verseLike = bar.kind == Kind::verse || bar.kind == Kind::loud || bar.kind == Kind::quiet || bar.kind == Kind::whisper;
        const auto stops = bar.kind == Kind::pre && bar.mode == 1;
        const auto breakdown = bar.kind == Kind::bridge && bar.mode == 1;
        // Half time keeps the bar readable where everything else leaves it.
        const auto halfTime = (bar.kind == Kind::bridge && bar.mode == 0) || (poly >= 4 && bar.cycle > 0 && verseLike);
        const juce::uint16 backbeat = halfTime ? juce::uint16 { 1u << 8 } : breakdown ? juce::uint16 { 1u << 12 } : juce::uint16 { (1u << 4) | (1u << 12) };

        // The kick drum plays the skeleton of the riff.
        auto kicks = bar.hits;
        if (bar.tail != Tail::hemiola && ! stops)
            kicks = static_cast<juce::uint16>(kicks & ~backbeat);
        kicks |= 1u;
        for (int step = 1; step < steps; step += 2)
            if (bit(kicks, step) && (bit(kicks, step - 1) || bit(kicks, step + 1)))
                kicks = static_cast<juce::uint16>(kicks & ~(1u << step));
        if (countBits(kicks) < 2 && ! stops)
            kicks |= bit(backbeat, 8) ? (1u << 10) : (1u << 8);
        if (bar.kind == Kind::pre && ! stops && preToms)
            kicks |= 0x1111; // on every beat under the toms
        // The answering bar gets a pickup: a sixteenth on the bass drum into one of the riff's accents.
        Rng habit(mix(mix(seed, static_cast<juce::uint64>(variant) + 0x6057), static_cast<juce::uint64>(part * 2 + partBar % 2)));
        const auto partLength = partLengthAt(form, index);
        const auto secondHalf = partLength >= 4 && partBar >= partLength / 2;
        auto pickup = -1;
        if (partBar % 2 == 1 && ! stops && ! breakdown && band >= 3 && habit.chance(0.25 + 0.6 * drummer.busy))
            for (int step = 15; step >= 3 && pickup < 0; --step)
                if (bit(kicks, step) && step % 2 == 0 && ! bit(kicks, step - 1) && ! bit(kicks, step - 2) && ! bit(backbeat, step - 1))
                    pickup = step - 1;
        for (int step = 0; step < steps; ++step)
            if (bit(kicks, step))
                put(kick, step, step == 0 ? 118 : bit(bar.hits, step) ? 112 : 102);
        if (pickup >= 0)
            put(kick, pickup, 88);

        // Ghost notes: where the hand has time - dragged into the backbeat, after it, and where the riff leaves a gap.
        // The same in every two bars of a part, so that it is a groove, and others in the next part.
        juce::uint16 ghosts = 0;
        {
            auto wanted = static_cast<int>(std::lround(drummer.busy * 3.4)) + (secondHalf ? 1 : 0);
            if (band <= 2)
                wanted = std::min(wanted, 1);
            std::array<int, steps> weight {};
            for (int step = 1; step < steps; ++step)
            {
                if (bit(kicks, step) || bit(backbeat, step) || step == pickup)
                    continue;
                auto value = step % 2 == 1 ? 3 : 1;
                if (bit(backbeat, step + 1))
                    value += 5;
                if (bit(backbeat, step - 1))
                    value += 3;
                if (! bit(bar.onsets, step))
                    value += 2;
                if (bit(kicks, step - 1) || bit(kicks, step + 1))
                    value = std::max(1, value / 2);
                weight[static_cast<size_t>(step)] = value;
            }
            for (int chosen = 0; chosen < wanted; ++chosen)
            {
                const auto total = std::accumulate(weight.begin(), weight.end(), 0);
                if (total <= 0)
                    break;
                auto roll = habit.below(total);
                for (int step = 0; step < steps; ++step)
                {
                    if (roll < weight[static_cast<size_t>(step)])
                    {
                        ghosts = static_cast<juce::uint16>(ghosts | (1u << step));
                        weight[static_cast<size_t>(step)] = 0;
                        if (step > 0)
                            weight[static_cast<size_t>(step - 1)] = 0; // no two in a row
                        if (step + 1 < steps)
                            weight[static_cast<size_t>(step + 1)] = 0;
                        break;
                    }
                    roll -= weight[static_cast<size_t>(step)];
                }
            }
        }

        if (stops)
        {
            // Stop time: the whole kit on the hits, the foot keeps the beat.
            for (int step = 0; step < steps; ++step)
                if (bit(bar.hits, step))
                    put(snare, step, 104);
            for (int step = 0; step < steps; step += 4)
                put(pedalHat, step, 72);
        }
        else
        {
            for (int step = 0; step < steps; ++step)
                if (bit(backbeat, step))
                    put(snare, step, bar.kind == Kind::chorus ? 118 : 110);
            if (verseLike || halfTime)
                for (int step = 0; step < steps; ++step)
                    if (bit(ghosts, step))
                        put(snare, step, bit(backbeat, step + 1) ? 44 : 34);
        }

        // Cymbals.
        const auto eighths = [&](Lane lane, int strong, int weak)
        {
            for (int step = 0; step < steps; step += 2)
                put(lane, step, step % 4 == 0 ? strong : weak);
        };
        if (stops)
        {
        }
        else if (breakdown)
        {
            for (int step = 2; step < steps; step += 2)
                if (! bit(kicks, step) && ! bit(backbeat, step))
                    put(step < 8 ? midTom : lowTom, step, 84);
        }
        else if (bar.cycle > 0 && idea.cymbal > 0 && bar.kind != Kind::chorus)
        {
            // A third metre: the cymbal counts for itself.
            for (int step = 0; step < steps; ++step)
                if ((bar.phase + step) % idea.cymbal == 0)
                    put(ride, step, 108);
            for (int step = 0; step < steps; step += 4)
                put(pedalHat, step, 64);
        }
        else if (bar.kind == Kind::chorus)
        {
            if (chorusCymbal == 2 && band >= 5)
                for (int step = 0; step < steps; step += 4)
                    put(crash, step, 100);
            else if (chorusCymbal == 1)
                eighths(openHat, 92, 72);
            else if (chorusCymbal == 3)
                eighths(ride, 118, 70); // the bell on the beat
            else
                eighths(ride, 100, 74);
        }
        else if (bar.kind == Kind::pre)
        {
            if (preToms)
                for (int step = 0; step < steps; step += 2)
                    put(lowTom, step, bit(bar.hits, step) ? 106 : 90);
            else
                for (int step = 0; step < steps; step += 2)
                {
                    // Light and up: every third eighth is the loud one, across the bar lines.
                    const auto third = poly >= 1 && ((bar.phase + partBar * steps + step) / 2) % 3 == 0;
                    put(openHat, step, poly >= 1 ? (third ? 108 : 62) : step % 4 == 0 ? 90 : 72);
                }
        }
        else if (bar.kind == Kind::bridge)
            eighths(ride, 94, 64);
        else if (bar.kind == Kind::loud)
            eighths(openHat, 88, 70);
        else
        {
            // The verse: the hand on the hi-hat as this drummer holds it, a little firmer in the second half of the part.
            const auto lift = secondHalf ? 6 : 0;
            switch (drummer.hat)
            {
                case 1:
                    for (int step = 0; step < steps; step += 4)
                        put(closedHat, step, 102 + lift);
                    break;
                case 2:
                    eighths(closedHat, 72, 98 + lift);
                    break;
                case 3:
                    // Sixteenths with one hand: it leaves the hi-hat for the backbeat.
                    for (int step = 0; step < steps; ++step)
                        if (! bit(backbeat, step))
                            put(closedHat, step, step % 4 == 0 ? 96 + lift : step % 2 == 0 ? 66 : 46);
                    break;
                default:
                    eighths(closedHat, 98 + lift, 70);
                    break;
            }
            // The hi-hat barks with the riff: open on an accent off the beat, closed by the foot on the next eighth.
            auto barked = false;
            if (drummer.barks && band >= 3)
                for (int step = 2; step < steps; step += 4)
                    if (bit(bar.hits, step) && ! bit(backbeat, step))
                    {
                        clear(closedHat, step, step + 1);
                        put(openHat, step, 96);
                        if (step + 2 < steps && lanes[closedHat][static_cast<size_t>(step + 2)] == 0)
                            put(pedalHat, step + 2, 70);
                        barked = true;
                    }
            // ... or it opens at the end of every second bar.
            if (! barked && partBar % 2 == 1 && bar.tail == Tail::none && habit.chance(0.35 + 0.4 * drummer.busy))
            {
                clear(closedHat, 14);
                put(openHat, 14, 84);
            }
        }

        // As loud as the song is there.
        if (band != 4)
        {
            DrumPattern pattern;
            pattern.steps = steps;
            for (size_t lane = 0; lane < numDrumLanes; ++lane)
                std::copy(lanes[lane].begin(), lanes[lane].end(), pattern.velocity[lane].begin());
            pattern = grooves::atLevel(pattern, band);
            for (size_t lane = 0; lane < numDrumLanes; ++lane)
                std::copy(pattern.velocity[lane].begin(), pattern.velocity[lane].begin() + steps, lanes[lane].begin());
        }
        const auto soft = band <= 2 ? 0.74 : band == 3 ? 0.88 : 1.0;
        const auto hit = [&](Lane lane, int step, int velocity) { put(lane, step, static_cast<int>(std::lround(velocity * soft))); };
        const auto silence = [&](int from)
        {
            for (const auto lane : { kick, snare, rim, clap, closedHat, pedalHat, openHat, lowTom, midTom, highTom, crash, ride })
                clear(lane, from);
        };

        // The end of the phrase: the drums go with the band, or fill what it leaves open.
        switch (bar.tail)
        {
            case Tail::none:
            case Tail::hemiola:
            case Tail::triplets:
            case Tail::quintuplets:
            case Tail::five:
                break;
            case Tail::fill:
            case Tail::run:
            {
                // A fill of this drummer's kind, made for this bar: it plays what the band plays there and fills the gaps.
                const auto from = bar.from <= 8 ? 8 : 12;
                const auto length = steps - from;
                silence(from);
                const auto density = 0.6 * drummer.busy + (band >= 5 ? 0.25 : band >= 4 ? 0.15 : 0.0) + (from == 8 ? 0.1 : 0.0);
                std::array<bool, steps> on {};
                for (int step = from; step < steps; ++step)
                    on[static_cast<size_t>(step)] = bit(bar.onsets, step) || (step % 2 == 0 ? rng.chance(0.5 + 0.5 * density) : rng.chance(0.85 * density));
                on[static_cast<size_t>(from)] = true;
                on[14] = true;
                if (drummer.fills == 3)
                    for (int step = from + 1; step < 13; step += 2)
                        on[static_cast<size_t>(step)] = false; // heavy: eighths, the sixteenths only at the very end
                auto played = 0;
                for (int step = from; step < steps; ++step)
                {
                    if (! on[static_cast<size_t>(step)])
                        continue;
                    const auto along = static_cast<double>(step - from) / length;
                    const auto quarter = (step - from) * 4 / length;
                    auto lane = snare;
                    switch (drummer.fills)
                    {
                        case 0: lane = quarter == 0 ? snare : quarter == 1 ? highTom : quarter == 2 ? midTom : lowTom; break;
                        case 1: lane = step < 12 ? snare : step == 12 ? highTom : step == 13 ? midTom : lowTom; break;
                        case 2:
                        {
                            // Linear: never two limbs at once, every third stroke is the foot.
                            static const Lane hands[] { snare, highTom, snare, midTom, snare, lowTom };
                            lane = played % 3 == 2 ? kick : hands[(played - played / 3) % 6];
                            break;
                        }
                        case 3: lane = step >= 14 ? lowTom : (step / 2) % 2 == 0 ? midTom : lowTom; break;
                        default: lane = step == 15 && from == 8 ? lowTom : snare; break;
                    }
                    const auto accent = bit(bar.hits, step) || step == from;
                    const auto level = drummer.fills == 4 && ! accent ? 54 + static_cast<int>(20 * along) // a roll with accents
                                                                      : 88 + static_cast<int>(20 * along) + (accent ? 8 : 0);
                    hit(lane, step, level);
                    ++played;
                }
                if (drummer.fills != 2)
                {
                    hit(kick, from, 108);
                    if (from == 8)
                        hit(kick, 12, 108);
                    if (drummer.fills == 3)
                        hit(kick, 10, 100);
                }
                break;
            }
            case Tail::stop:
            {
                silence(bar.from);
                hit(kick, bar.from, 118);
                hit(snare, bar.from, 112);
                if (rng.chance(0.5) && bar.from <= 8)
                {
                    hit(snare, 12, 92);
                    hit(snare, 13, 98);
                    hit(midTom, 14, 106);
                    hit(lowTom, 15, 114);
                }
                else if (bar.from < 14)
                {
                    hit(snare, 14, 88);
                    hit(snare, 15, 108);
                }
                break;
            }
            case Tail::push:
                clear(closedHat, 14);
                clear(openHat, 14);
                clear(ride, 14);
                put(kick, 14, 118);
                put(crash, 14, 112);
                break;
            case Tail::build:
            {
                // The snare in eighths, then sixteenths, louder and louder.
                silence(8);
                for (const auto step : { 8, 10, 12, 13, 14, 15 })
                    put(snare, step, 60 + 8 * (step - 8) + (step == 15 ? 8 : 0));
                put(kick, 8, 100);
                put(kick, 12, 112);
                break;
            }
        }

        // Under the clean guitar the stick lies across the snare.
        if (bar.clean)
            for (int step = 0; step < std::min(bar.from, steps); ++step)
                if (const auto level = lanes[snare][static_cast<size_t>(step)]; level >= 60)
                {
                    lanes[rim][static_cast<size_t>(step)] = static_cast<juce::uint8>(std::min(127, level + 4));
                    lanes[snare][static_cast<size_t>(step)] = 0;
                }

        // The arranger's rests: cymbals only, or nothing - up to the tail, and a pickup into the band's entrance.
        const auto reducedBefore = index > 0 && plan.bars[static_cast<size_t>(index - 1)].drumRole > 0;
        if (bar.drumRole > 0)
        {
            for (int lane = 0; lane < numDrumLanes; ++lane)
                if (bar.drumRole == 2 || (lane != closedHat && lane != pedalHat && lane != openHat && lane != ride))
                    clear(static_cast<Lane>(lane), 0, bar.from);
            const auto nextFull = index + 1 < count && plan.bars[static_cast<size_t>(index + 1)].drumRole == 0 && plays(plan.bars[static_cast<size_t>(index + 1)].kind);
            if (nextFull && bar.tail == Tail::none)
            {
                put(snare, 13, 84);
                put(snare, 14, 98);
                put(lowTom, 15, 108);
            }
        }

        // A crash opens what is new - unless it gets quieter there.
        if (index > 0 && band >= 3 && bar.kind != Kind::whisper)
        {
            const auto& before = plan.bars[static_cast<size_t>(index - 1)];
            const auto afterTail = before.tail != Tail::none && before.tail != Tail::push;
            const auto newPart = partBar == 0 && (! dynamic || form.level(barNumber) >= form.level(barNumber - 1) - 0.02);
            if ((afterTail || newPart || (reducedBefore && bar.drumRole == 0) || (before.clean && ! bar.clean)) && before.kind != Kind::ending && ! bar.tied && bar.drumRole < 2)
            {
                for (const auto lane : { closedHat, openHat, ride })
                    clear(lane, 0, 1);
                put(crash, 0, 112);
            }
        }
        else if (index == 0 && band >= 4 && bar.drumRole == 0)
        {
            for (const auto lane : { closedHat, openHat, ride })
                clear(lane, 0, 1);
            put(crash, 0, 108);
        }

        // Two hands, two feet: where more is written than a drummer has limbs, the time-keeping hand gives way.
        for (int step = 0; step < steps; ++step)
        {
            const auto at = static_cast<size_t>(step);
            if (lanes[openHat][at] > 0)
                lanes[closedHat][at] = lanes[pedalHat][at] = 0;
            static const Lane giveWay[] { closedHat, ride, openHat, rim, clap, highTom, midTom, crash };
            const auto hands = [&]
            {
                auto used = 0;
                for (const auto lane : { snare, rim, clap, closedHat, openHat, lowTom, midTom, highTom, crash, ride })
                    used += lanes[lane][at] > 0 ? 1 : 0;
                return used;
            };
            for (const auto lane : giveWay)
                if (hands() > 2)
                    lanes[lane][at] = 0;
        }
    }
    return out;
}
} // namespace daw::composer

// Reproducible audio for the tutorials (docs/Tutorial-Quest-Plan.md): DI recordings of the
// sampled guitar to play through the live rig (listen "throughRig", playInput), comparisons
// rendered through bundled amp models and cabinets to play as they are (listen "asIs"), and a
// short practice piece with the band (A8). Fixed seeds: every run writes the same audio.
// Each file is measured as it is written (length, peak, rms, loudness, first sound, bar lines).
// Usage: TutorialMedia <resources directory> <output directory> [di | compare | piece | all]
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "NAM/get_dsp.h"
#include "audio/effects/DelayProcessor.h"
#include "audio/effects/ReverbProcessor.h"
#include "daw/Accompaniment.h"
#include "daw/GuitarSampler.h"
#include "daw/SampleKit.h"

#include <complex>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <sstream>

namespace
{
using namespace daw;
constexpr double rate = 48000.0;
constexpr int blockSize = 256;
using Mono = std::vector<float>;
using Channels = std::vector<Mono>;

int samplesOf(double seconds) { return static_cast<int>(std::llround(seconds * rate)); }
double decibels(double gain) { return juce::Decibels::gainToDecibels(gain, -120.0); }

// ---- Playing the guitar ----------------------------------------------------------------

// Shapes as fretted, lowest string first (MIDI notes, standard tuning).
using Shape = std::vector<int>;
const Shape chordG { 43, 47, 50, 55, 59, 67 }, chordD { 50, 57, 62, 66 }, chordEm { 40, 47, 52, 55, 59, 64 },
    chordC { 48, 52, 55, 60, 64 }, chordAm { 45, 52, 57, 60, 64 }, chordF { 41, 48, 53, 57, 60, 65 };
const Shape powerE { 40, 47, 52 }, powerG { 43, 50, 55 }, powerA { 45, 52, 57 }, powerC { 48, 55, 60 }, powerD { 50, 57, 62 };

struct Event
{
    double time = 0.0;
    int note = 0;
    int velocity = 0;   // 0: the string is damped
    double owner = 0.0; // a damping: the time of the stroke it ends
};

/** A player who strums, picks and damps - never quite on the grid, never twice alike. */
class Guitarist
{
public:
    Guitarist(juce::int64 seed, double timingMs) : random(seed), timing(timingMs) {}

    /** Roughly normal, never beyond three deviations. */
    double loose(double deviationMs)
    {
        const auto sum = random.nextDouble() + random.nextDouble() + random.nextDouble() - 1.5; // deviation 0.5
        return sum * 2.0 * deviationMs / 1000.0;
    }
    int vary(int velocity, int spread) { return velocity + random.nextInt(juce::Range<int>(-spread, spread + 1)); }

    void on(double time, int note, int velocity)
    {
        time = std::max(0.0, time);
        events.push_back({ time, note, juce::jlimit(1, 127, velocity), 0.0 });
        ringing[note] = time;
    }
    void off(double time, int note)
    {
        if (const auto found = ringing.find(note); found != ringing.end())
        {
            events.push_back({ std::max(0.0, time), note, 0, found->second });
            ringing.erase(found);
        }
    }
    /** The fretting hand moves to the next shape: strings that are not part of it stop just before. */
    void change(double time, const Shape& next)
    {
        std::vector<int> stopping;
        for (const auto& [note, since] : ringing)
            if (std::find(next.begin(), next.end(), note) == next.end())
                stopping.push_back(note);
        for (const auto note : stopping)
            off(time - 0.012, note);
    }
    void stopAll(double time)
    {
        std::vector<int> stopping;
        for (const auto& [note, since] : ringing)
            stopping.push_back(note);
        for (const auto note : stopping)
            off(time, note);
    }
    /** A stroke across the strings, down from the lowest or up from the highest. strings > 0:
        only that many (an upstroke rarely reaches the bass). exact: the first string sounds on time.
        Velocities below GuitarSampler::palmMuteBelow are palm-muted, the others stay open. */
    void strum(double time, const Shape& shape, bool down, int velocity, double spreadMs, int strings = 0, bool exact = false)
    {
        auto struck = shape;
        if (strings > 0 && strings < static_cast<int>(shape.size()))
            struck = down ? Shape(shape.begin(), shape.begin() + strings) : Shape(shape.end() - strings, shape.end());
        if (! down)
            std::reverse(struck.begin(), struck.end());
        const auto open = velocity >= GuitarSampler::palmMuteBelow;
        // A player aims the loud middle of a stroke at the beat, so it starts a little before (exact: on it).
        auto at = exact ? time : time - 0.35 * spreadMs / 1000.0 + loose(timing);
        const auto step = spreadMs / 1000.0 / static_cast<double>(std::max<size_t>(1, struck.size() - 1));
        const auto base = vary(velocity, 5);
        for (size_t index = 0; index < struck.size(); ++index)
        {
            const auto level = vary(base - static_cast<int>(index), 3);
            on(at, struck[index], open ? std::max(GuitarSampler::palmMuteBelow, level) : std::min(GuitarSampler::palmMuteBelow - 1, level));
            at += step * (0.7 + 0.6 * random.nextDouble());
        }
    }
    /** A downstroke damped after length seconds (power chords, palm mutes). */
    void stroke(double time, const Shape& shape, int velocity, double spreadMs, double length, bool exact = false)
    {
        strum(time, shape, true, velocity, spreadMs, 0, exact);
        for (const auto note : shape)
            off(time + length, note);
    }
    /** One note; length 0: it rings until the string is played or damped again. */
    void pick(double time, int note, int velocity, double length)
    {
        const auto at = time + loose(timing);
        on(at, note, std::max(GuitarSampler::palmMuteBelow, vary(velocity, 6)));
        if (length > 0.0)
            off(at + length, note);
    }

    /** In time order; a damping that comes after the string was struck again is dropped. */
    std::vector<Event> performance() const
    {
        auto sorted = events;
        std::stable_sort(sorted.begin(), sorted.end(), [](const Event& a, const Event& b)
        {
            const auto sampleA = samplesOf(a.time), sampleB = samplesOf(b.time);
            return sampleA != sampleB ? sampleA < sampleB : (a.velocity == 0) > (b.velocity == 0);
        });
        std::vector<Event> kept;
        std::map<int, double> struck;
        for (const auto& event : sorted)
        {
            if (event.velocity > 0)
                struck[event.note] = event.time;
            else if (const auto found = struck.find(event.note); found != struck.end() && found->second > event.owner + 1.0e-9)
                continue;
            kept.push_back(event);
        }
        return kept;
    }

private:
    juce::Random random;
    double timing;
    std::vector<Event> events;
    std::map<int, double> ringing; // note -> when it was struck
};

juce::File guitarBanks;

/** The performance on the sampled guitar (dry, as from the pickup). */
Mono render(const Guitarist& player, double seconds, int take, bool humbucker, const juce::String& bank = GuitarSampler::guitarBankId())
{
    juce::String error;
    auto sampler = GuitarSampler::load(guitarBanks, GuitarSampler::settingsFor(bank, take, humbucker), error);
    if (sampler == nullptr)
        throw std::runtime_error(error.toStdString());
    sampler->prepare(rate, blockSize);
    const auto events = player.performance();
    const auto length = samplesOf(seconds);
    Mono left(static_cast<size_t>(length)), right(static_cast<size_t>(length));
    std::vector<DrumEvent> block;
    size_t next = 0;
    for (int position = 0; position < length; position += blockSize)
    {
        const auto count = std::min(blockSize, length - position);
        block.clear();
        for (; next < events.size() && samplesOf(events[next].time) < position + count; ++next)
            block.push_back({ std::max(0, samplesOf(events[next].time) - position), static_cast<juce::uint8>(events[next].note), static_cast<juce::uint8>(events[next].velocity) });
        sampler->render(block.data(), static_cast<int>(block.size()), left.data() + position, right.data() + position, count);
    }
    return left;
}

/** A seamless loop: played twice, the second time is kept (it rings in from the first). */
Mono loopOf(const std::function<void(Guitarist&, double start)>& play, double cycle, juce::int64 seed, double timingMs, int take, bool humbucker)
{
    Guitarist player(seed, timingMs);
    play(player, 0.0);
    play(player, cycle);
    const auto twice = render(player, 2.0 * cycle, take, humbucker);
    return Mono(twice.begin() + samplesOf(cycle), twice.end());
}

// ---- The DI material ----------------------------------------------------------------------

// di-chords-clean: C Am F G at 90 BPM, picked across the strings, the last bar strummed.
constexpr double chordsBpm = 90.0, chordsBeat = 60.0 / chordsBpm, chordsBar = 4.0 * chordsBeat;
void playChords(Guitarist& g, double start)
{
    const Shape* shapes[] { &chordC, &chordAm, &chordF, &chordG };
    for (int bar = 0; bar < 4; ++bar)
    {
        const auto t = start + bar * chordsBar;
        const auto& shape = *shapes[bar];
        g.change(t, shape);
        if (bar < 3)
        {
            const auto n = shape.size();
            const int sequence[] { shape[0], shape[n - 3], shape[n - 2], shape[n - 1], shape[1], shape[n - 3], shape[n - 2], shape[n - 1] };
            const int velocity[] { 88, 74, 77, 82, 80, 72, 75, 80 };
            for (int step = 0; step < 8; ++step)
                g.pick(t + step * chordsBeat / 2.0, sequence[step], velocity[step], 0.0);
        }
        else
        {
            g.strum(t, shape, true, 86, 70);
            g.strum(t + 2.0 * chordsBeat, shape, true, 78, 60);
            g.strum(t + 3.5 * chordsBeat, shape, false, 72, 30, 3);
        }
    }
}

// di-riff-rock: E5 palm mutes against open power chords, 120 BPM, four bars.
constexpr double riffBpm = 120.0, riffBar = 240.0 / riffBpm, riffEighth = riffBar / 8.0;
void playRiff(Guitarist& g, double start)
{
    for (int bar = 0; bar < 4; ++bar)
    {
        const auto t = start + bar * riffBar;
        for (int step = 0; step < 4; ++step)
            g.stroke(t + step * riffEighth, powerE, step == 0 ? 56 : 50, 4, 0.18);
        if (bar == 0 || bar == 2)
        {
            g.stroke(t + 4 * riffEighth, powerG, 108, 8, 0.46);
            g.stroke(t + 6 * riffEighth, powerA, 104, 8, 0.45);
        }
        else if (bar == 1)
        {
            g.stroke(t + 4 * riffEighth, powerD, 104, 8, 0.21);
            g.stroke(t + 5 * riffEighth, powerD, 96, 8, 0.21);
            g.stroke(t + 6 * riffEighth, powerC, 108, 8, 0.45);
        }
        else
        {
            g.stroke(t + 4 * riffEighth, powerG, 106, 8, 0.21);
            g.stroke(t + 5 * riffEighth, powerA, 102, 8, 0.21);
            g.stroke(t + 6 * riffEighth, powerC, 106, 8, 0.21);
            g.stroke(t + 7 * riffEighth, powerD, 112, 8, 0.22);
        }
    }
}

// di-lick: two phrases in A minor pentatonic at 100 BPM, each followed by a bar of rest.
constexpr double lickBpm = 100.0, lickBeat = 60.0 / lickBpm, lickBar = 4.0 * lickBeat;
void playLick(Guitarist& g, double start)
{
    struct Note { double beat; int pitch; double beats; };
    const Note first[] { { 0.0, 76, 0.5 }, { 0.5, 74, 0.5 }, { 1.0, 72, 0.5 }, { 1.5, 69, 0.5 }, { 2.0, 72, 0.25 }, { 2.25, 74, 0.25 }, { 2.5, 69, 1.25 } };
    const Note second[] { { 0.0, 64, 0.5 }, { 0.5, 67, 0.5 }, { 1.0, 69, 0.5 }, { 1.5, 72, 0.5 }, { 2.0, 69, 0.25 }, { 2.25, 67, 0.25 }, { 2.5, 64, 1.0 } };
    for (const auto& note : first)
        g.pick(start + note.beat * lickBeat, note.pitch, 102, note.beats * lickBeat * 0.92);
    for (const auto& note : second)
        g.pick(start + 2.0 * lickBar + note.beat * lickBeat, note.pitch, 100, note.beats * lickBeat * 0.92);
}

// a1-free-loop: a second of silence, four bars of a riff at 100 BPM (9.6 s), half a second ringing out.
constexpr double freeBpm = 100.0, freeBeat = 60.0 / freeBpm, freeBar = 4.0 * freeBeat, freeLead = 1.0, freeTail = 0.5;
void playFreeLoop(Guitarist& g)
{
    for (int bar = 0; bar < 4; ++bar)
    {
        const auto t = freeLead + bar * freeBar;
        g.stroke(t, powerA, 112, 8, 0.27, bar == 0);
        g.stroke(t + 0.5 * freeBeat, powerA, 96, 8, 0.27);
        g.stroke(t + 1.5 * freeBeat, powerC, 104, 8, 0.27);
        if (bar < 3)
        {
            g.stroke(t + 2.0 * freeBeat, powerD, 108, 8, 0.55);
            g.stroke(t + 3.0 * freeBeat, powerC, 100, 8, 0.27);
            g.stroke(t + 3.5 * freeBeat, powerG, 102, 8, 0.27);
        }
        else
        {
            g.stroke(t + 2.0 * freeBeat, powerD, 104, 8, 0.27);
            g.stroke(t + 2.5 * freeBeat, powerE, 114, 10, freeLead + 4.0 * freeBar + 0.35 - (t + 2.5 * freeBeat));
        }
    }
}

// The common song "Abendlicht" (notes/01-gemeinsames-lied.md): 96 BPM, 4/4, G major, 20 bars.
constexpr double songBpm = 96.0, songBeat = 60.0 / songBpm, songBar = 4.0 * songBeat, songEighth = songBeat / 2.0;
const Shape* const songChords[20] { &chordG, &chordD, &chordEm, &chordC,
                                    &chordG, &chordD, &chordEm, &chordC, &chordG, &chordD, &chordEm, &chordC,
                                    &chordC, &chordD, &chordG, &chordEm, &chordC, &chordD, &chordG, &chordG };
constexpr int refrainFirstBar = 12; // 0-based: bars 13-20

enum class Feel { intro, verse, refrain, ending };
/** One bar of strumming. push: how much harder (or softer) this player hits. busier: a downstroke on 3 as well. */
void strumBar(Guitarist& g, double t, const Shape& shape, Feel feel, int push, bool busier = false, bool exact = false)
{
    g.change(t, shape);
    if (feel == Feel::intro)
    {
        g.strum(t, shape, true, 92 + push, 45, 0, exact);
        g.strum(t + 2.0 * songBeat, shape, true, 80 + push, 35);
        g.strum(t + 3.5 * songBeat, shape, false, 72 + push, 25, 3);
        return;
    }
    if (feel == Feel::ending)
    {
        g.strum(t, shape, true, 108 + push, 55, 0, exact);
        return;
    }
    // D . D U . U D U  (eighths; busier: D . D U D U D U)
    const auto refrain = feel == Feel::refrain;
    const auto down = (refrain ? 102 : 84) + push, up = (refrain ? 84 : 72) + push;
    g.strum(t, shape, true, down + 6, refrain ? 28 : 34, 0, exact);
    g.strum(t + 2 * songEighth, shape, true, down, refrain ? 24 : 30);
    g.strum(t + 3 * songEighth, shape, false, up, 16, 3);
    if (busier)
        g.strum(t + 4 * songEighth, shape, true, down - 4, 24);
    g.strum(t + 5 * songEighth, shape, false, up, 16, 4);
    g.strum(t + 6 * songEighth, shape, true, down - 2, 26);
    g.strum(t + 7 * songEighth, shape, false, up - 4, 14, 3);
}

/** The refrain played once (8 bars, 20 s). take 2 fumbles its fifth bar (song bar 17, C):
    the hand is still on Em, a dead stroke, then the C comes late. */
void playRefrainTake(Guitarist& g, double start, int take)
{
    const auto push = take == 1 ? -6 : take == 2 ? 0 : 3;
    for (int bar = 0; bar < 8; ++bar)
    {
        const auto t = start + bar * songBar;
        const auto& shape = *songChords[refrainFirstBar + bar];
        if (take == 2 && bar == 4)
        {
            g.strum(t, chordEm, true, 104, 26);                         // the old chord
            g.change(t + 2 * songEighth, shape);
            g.strum(t + 2 * songEighth + 0.03, chordC, true, 44, 14, 4); // a dead, muted stroke
            g.strum(t + 3 * songEighth + 0.055, shape, false, 82, 16, 3); // late
            g.strum(t + 5 * songEighth + 0.035, shape, false, 84, 16, 4);
            g.strum(t + 6 * songEighth + 0.02, shape, true, 100, 26);
            g.strum(t + 7 * songEighth, shape, false, 80, 14, 3);
            continue;
        }
        strumBar(g, t, shape, Feel::refrain, push, take == 3 && (bar == 1 || bar == 5));
    }
}

void playSong(Guitarist& g)
{
    for (int bar = 0; bar < 20; ++bar)
    {
        const auto feel = bar < 4 ? Feel::intro : bar < refrainFirstBar ? Feel::verse : bar < 19 ? Feel::refrain : Feel::ending;
        strumBar(g, bar * songBar, *songChords[bar], feel, bar == 11 ? 4 : 0, false, bar == 0);
    }
}

// ---- Measuring -------------------------------------------------------------------------------

/** Loudness after the K-weighting of ITU-R BS.1770, without gating (LUFS for steady material). */
double loudness(const Channels& audio)
{
    using Filter = juce::dsp::IIR::Filter<float>;
    double sum = 0.0;
    for (const auto& channel : audio)
    {
        Filter shelf(juce::dsp::IIR::Coefficients<float>::makeHighShelf(rate, 1500.0, 0.7071f, juce::Decibels::decibelsToGain(4.0f)));
        Filter highPass(juce::dsp::IIR::Coefficients<float>::makeHighPass(rate, 38.0, 0.5f));
        for (const auto value : channel)
        {
            const auto weighted = static_cast<double>(highPass.processSample(shelf.processSample(value)));
            sum += weighted * weighted;
        }
    }
    const auto mean = sum / static_cast<double>(std::max<size_t>(1, audio.front().size()));
    return -0.691 + 10.0 * std::log10(std::max(mean, 1.0e-12));
}

double peak(const Channels& audio)
{
    double top = 0.0;
    for (const auto& channel : audio)
        for (const auto value : channel)
            top = std::max(top, static_cast<double>(std::abs(value)));
    return top;
}

double rms(const Channels& audio, double from = 0.0, double to = 1.0e9)
{
    double sum = 0.0;
    size_t count = 0;
    for (const auto& channel : audio)
        for (auto index = static_cast<size_t>(std::max(0.0, from) * rate); index < channel.size() && static_cast<double>(index) < to * rate; ++index)
        {
            sum += static_cast<double>(channel[index]) * channel[index];
            ++count;
        }
    return std::sqrt(sum / static_cast<double>(std::max<size_t>(1, count)));
}

/** Where sound starts: the first sample above -50 dBFS. */
double firstSound(const Channels& audio)
{
    size_t first = audio.front().size();
    for (const auto& channel : audio)
        for (size_t index = 0; index < channel.size() && index < first; ++index)
            if (std::abs(channel[index]) > 0.00316f)
                first = index;
    return static_cast<double>(first) / rate;
}

/** How the energy spreads over the octaves 80 Hz ... 10 kHz (dB of the total): the tone of a file. */
juce::String octaves(const Mono& audio)
{
    constexpr int order = 12, size = 1 << order;
    juce::dsp::FFT fft(order);
    juce::dsp::WindowingFunction<float> window(size, juce::dsp::WindowingFunction<float>::hann);
    std::vector<double> power(size / 2, 0.0);
    std::vector<float> data(2 * size);
    for (size_t start = 0; start + size <= audio.size(); start += size / 2)
    {
        std::fill(data.begin(), data.end(), 0.0f);
        std::copy_n(audio.begin() + static_cast<std::ptrdiff_t>(start), size, data.begin());
        window.multiplyWithWindowingTable(data.data(), size);
        fft.performFrequencyOnlyForwardTransform(data.data());
        for (int bin = 0; bin < size / 2; ++bin)
            power[static_cast<size_t>(bin)] += static_cast<double>(data[static_cast<size_t>(bin)]) * data[static_cast<size_t>(bin)];
    }
    const auto total = std::accumulate(power.begin(), power.end(), 0.0);
    juce::String text;
    for (const auto centre : { 80.0, 160.0, 315.0, 630.0, 1250.0, 2500.0, 5000.0, 10000.0 })
    {
        double band = 0.0;
        for (int bin = 1; bin < size / 2; ++bin)
            if (const auto frequency = bin * rate / size; frequency >= centre / std::sqrt(2.0) && frequency < centre * std::sqrt(2.0))
                band += power[static_cast<size_t>(bin)];
        text << juce::String(10.0 * std::log10(std::max(band / total, 1.0e-12)), 1).paddedLeft(' ', 7);
    }
    return text;
}

/** The first attack at each bar line (searched from 30 ms early to 60 ms late), in seconds from
    the line; NaN: none. Attacks are found in the slope of the signal: a pick stroke is a sudden
    burst of highs even while the previous chord still rings. */
std::vector<double> barAttacks(const Mono& audio, double firstBar, double bar, int bars)
{
    constexpr int hop = 48; // 1 ms
    std::vector<float> envelope(audio.size() / hop + 1, 0.0f);
    for (size_t index = 1; index < audio.size(); ++index)
        envelope[index / hop] = std::max(envelope[index / hop], std::abs(audio[index] - audio[index - 1]));
    std::vector<double> result;
    for (int index = 0; index < bars; ++index)
    {
        const auto line = firstBar + index * bar;
        auto found = std::numeric_limits<double>::quiet_NaN();
        const auto from = std::max(40, static_cast<int>(std::lround(line * 1000.0)) - 30);
        const auto to = std::min(static_cast<int>(envelope.size()), static_cast<int>(std::lround(line * 1000.0)) + 60);
        for (int ms = from; ms < to; ++ms)
        {
            float before = 0.0f;
            for (int back = 10; back <= 40; ++back)
                before += envelope[static_cast<size_t>(ms - back)] / 31.0f;
            if (envelope[static_cast<size_t>(ms)] > 0.0005f && envelope[static_cast<size_t>(ms)] > 3.0f * before)
            {
                found = ms / 1000.0 - line;
                break;
            }
        }
        result.push_back(found);
    }
    return result;
}

// ---- Writing ---------------------------------------------------------------------------------

juce::File outputDirectory;
std::vector<std::string> summary;

/** 16 bit with TPDF dither (the noise floor of an interface, no truncation grit behind a high-gain amp). */
void write(const juce::String& name, const Channels& audio)
{
    if (peak(audio) >= 0.98)
        throw std::runtime_error((name + ": would clip").toStdString());
    const auto file = outputDirectory.getChildFile(name);
    file.deleteFile();
    juce::AudioBuffer<float> buffer(static_cast<int>(audio.size()), static_cast<int>(audio.front().size()));
    juce::Random dither(static_cast<juce::int64>(name.hashCode64()));
    constexpr float lsb = 1.0f / 32768.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int index = 0; index < buffer.getNumSamples(); ++index)
            buffer.setSample(channel, index, audio[static_cast<size_t>(channel)][static_cast<size_t>(index)] + (dither.nextFloat() - dither.nextFloat()) * lsb);
    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(new juce::FileOutputStream(file), rate, static_cast<unsigned int>(buffer.getNumChannels()), 16, {}, 0));
    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples()))
        throw std::runtime_error("Cannot write " + file.getFullPathName().toStdString());
    writer.reset();

    std::ostringstream line;
    line << std::fixed << std::setprecision(2) << std::left << std::setw(36) << name.toStdString() << std::right
         << std::setw(6) << static_cast<double>(audio.front().size()) / rate << " s  " << (audio.size() == 1 ? "mono  " : "stereo")
         << "  peak " << std::setw(6) << std::setprecision(1) << decibels(peak(audio)) << " dBFS  rms " << std::setw(6) << decibels(rms(audio))
         << " dBFS  " << std::setw(6) << loudness(audio) << " LUFS  first sound " << std::setprecision(3) << firstSound(audio) << " s  "
         << std::setprecision(0) << file.getSize() / 1024 << " KB";
    std::cout << line.str() << '\n';
    summary.push_back(line.str());
}

void scale(Mono& audio, double gain)
{
    for (auto& value : audio)
        value *= static_cast<float>(gain);
}
void scale(Channels& audio, double gain)
{
    for (auto& channel : audio)
        scale(channel, gain);
}
void fadeOut(Channels& audio, double seconds)
{
    for (auto& channel : audio)
    {
        const auto length = std::min(static_cast<int>(channel.size()), samplesOf(seconds));
        for (int index = 0; index < length; ++index)
            channel[channel.size() - 1 - static_cast<size_t>(index)] *= static_cast<float>(index) / static_cast<float>(length);
    }
}

void reportBars(const juce::String& name, const Mono& audio, double firstBar, double bar, int bars)
{
    const auto attacks = barAttacks(audio, firstBar, bar, bars);
    double worst = 0.0;
    juce::StringArray off;
    for (size_t index = 0; index < attacks.size(); ++index)
    {
        if (firstBar + static_cast<double>(index) * bar < 0.04)
            continue; // the file starts there: nothing before to compare with
        if (std::isnan(attacks[index]))
        {
            off.add("bar " + juce::String(index + 1) + " none");
            continue;
        }
        worst = std::max(worst, std::abs(attacks[index]));
        if (std::abs(attacks[index]) > 0.025)
            off.add("bar " + juce::String(index + 1) + " " + juce::String(juce::roundToInt(attacks[index] * 1000.0)) + " ms");
    }
    std::cout << "    bar lines of " << name << ": attacks within " << juce::roundToInt(worst * 1000.0) << " ms" << (off.isEmpty() ? juce::String() : "; " + off.joinIntoString(", ")) << '\n';
}

// ---- The rig: amp models, cabinets, effects ---------------------------------------------------

juce::File defaults;

/** An amp model on a mono signal, as in the rig (no level matching). */
void amp(Mono& audio, const juce::String& model)
{
    const auto file = defaults.getChildFile(model);
    if (! file.existsAsFile())
        throw std::runtime_error("missing model " + file.getFullPathName().toStdString());
    auto dsp = nam::get_dsp(std::filesystem::path(file.getFullPathName().toWideCharPointer()));
    dsp->Reset(rate, blockSize);
    dsp->prewarm();
    for (size_t position = 0; position < audio.size(); position += blockSize)
    {
        NAM_SAMPLE* channels[] { audio.data() + position };
        dsp->process(channels, channels, static_cast<int>(std::min<size_t>(blockSize, audio.size() - position)));
    }
}

/** A cabinet IR, convolved offline (FFT, overlap-add): ready from the first sample, unlike the
    background loading of juce::dsp::Convolution. The IR is trimmed and set to unit energy. */
void cabinet(Mono& audio, const juce::String& impulse)
{
    const auto file = defaults.getChildFile(impulse);
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || std::abs(reader->sampleRate - rate) > 1.0)
        throw std::runtime_error("cabinet IR missing or not 48 kHz: " + file.getFullPathName().toStdString());
    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true);
    Mono response(buffer.getReadPointer(0), buffer.getReadPointer(0) + buffer.getNumSamples());
    const auto top = *std::max_element(response.begin(), response.end(), [](float a, float b) { return std::abs(a) < std::abs(b); });
    const auto threshold = std::abs(top) * 1.0e-4f;
    while (! response.empty() && std::abs(response.back()) < threshold)
        response.pop_back();
    const auto first = std::find_if(response.begin(), response.end(), [threshold](float value) { return std::abs(value) >= threshold; });
    response.erase(response.begin(), first);
    double energy = 0.0;
    for (const auto value : response)
        energy += static_cast<double>(value) * value;
    scale(response, 1.0 / std::sqrt(energy));

    int order = 1;
    while ((1 << order) < 2 * std::max<int>(static_cast<int>(response.size()), 4096))
        ++order;
    const int size = 1 << order, step = size - static_cast<int>(response.size()) + 1;
    juce::dsp::FFT fft(order);
    std::vector<float> kernel(2 * static_cast<size_t>(size), 0.0f), work(2 * static_cast<size_t>(size));
    std::copy(response.begin(), response.end(), kernel.begin());
    fft.performRealOnlyForwardTransform(kernel.data());
    // JUCE's inverse scales or not depending on the backend: measure it once.
    std::fill(work.begin(), work.end(), 0.0f);
    work[0] = 1.0f;
    fft.performRealOnlyForwardTransform(work.data());
    fft.performRealOnlyInverseTransform(work.data());
    const auto inverseGain = 1.0f / work[0];

    Mono result(audio.size() + response.size(), 0.0f);
    auto* spectrum = reinterpret_cast<std::complex<float>*>(work.data());
    const auto* filter = reinterpret_cast<const std::complex<float>*>(kernel.data());
    for (size_t start = 0; start < audio.size(); start += static_cast<size_t>(step))
    {
        std::fill(work.begin(), work.end(), 0.0f);
        const auto count = std::min<size_t>(static_cast<size_t>(step), audio.size() - start);
        std::copy_n(audio.begin() + static_cast<std::ptrdiff_t>(start), count, work.begin());
        fft.performRealOnlyForwardTransform(work.data());
        for (int bin = 0; bin < size; ++bin)
            spectrum[bin] *= filter[bin];
        fft.performRealOnlyInverseTransform(work.data());
        for (size_t index = 0; index < count + response.size() - 1 && start + index < result.size(); ++index)
            result[start + index] += work[index] * inverseGain;
    }
    result.resize(audio.size());
    audio = std::move(result);
}

struct DelaySettings { float seconds, feedback, mix; };
void delay(Mono& audio, DelaySettings settings)
{
    nam::effects::DelayProcessor processor;
    processor.prepare({ rate, static_cast<juce::uint32>(blockSize), 1 });
    processor.setTimeSeconds(settings.seconds);
    processor.setFeedback(settings.feedback);
    processor.setMix(settings.mix);
    processor.setLowCutHz(100.0f);
    processor.setHighCutHz(4500.0f);
    for (size_t position = 0; position < audio.size(); position += blockSize)
    {
        float* channels[] { audio.data() + position };
        processor.process(juce::dsp::AudioBlock<float>(channels, 1, std::min<size_t>(blockSize, audio.size() - position)));
    }
}

/** A chain on a loop: run over two cycles, the second is kept (tails wrap around the seam). */
Mono throughLoop(const Mono& cycle, const std::function<void(Mono&)>& chain)
{
    auto twice = cycle;
    twice.insert(twice.end(), cycle.begin(), cycle.end());
    chain(twice);
    return Mono(twice.begin() + static_cast<std::ptrdiff_t>(cycle.size()), twice.end());
}

/** Files to compare are set to the same loudness (the louder one would otherwise seem better);
    the whole set comes down together if one would peak above -1 dBFS. */
void writeComparison(const std::vector<std::pair<juce::String, Mono>>& set, double targetLufs)
{
    std::vector<Channels> stereo;
    double reduction = 0.0;
    for (const auto& [name, audio] : set)
    {
        Channels both { audio, audio };
        scale(both, juce::Decibels::decibelsToGain(targetLufs - loudness(both)));
        reduction = std::min(reduction, -1.0 - decibels(peak(both)));
        stereo.push_back(std::move(both));
    }
    for (size_t index = 0; index < set.size(); ++index)
    {
        scale(stereo[index], juce::Decibels::decibelsToGain(reduction));
        write(set[index].first, stereo[index]);
        std::cout << "    octaves 80 Hz-10 kHz (dB)" << octaves(stereo[index][0]) << '\n';
    }
}

// ---- The practice piece (A8) -------------------------------------------------------------------

constexpr double pieceBpm = 112.0, pieceBeat = 60.0 / pieceBpm, pieceBar = 4.0 * pieceBeat;

/** Plays the clips of a track on its instrument, the way the engine does (as in RockAudition). */
Channels renderTrack(const ArrangementState& state, const Track& track, TrackInstrument& instrument, juce::int64 length)
{
    const auto grid = TimeGrid::of(state);
    const auto samplesPerQuarter = grid.samplesPerQuarter();
    juce::AudioBuffer<float> output(2, static_cast<int>(length));
    output.clear();
    instrument.prepare(rate, blockSize);
    std::vector<DrumEvent> events(4096);
    for (juce::int64 position = 0; position < length; position += blockSize)
    {
        const auto count = static_cast<int>(std::min<juce::int64>(blockSize, length - position));
        int used = 0;
        for (const auto& clip : track.clips)
        {
            if (clip.notes != nullptr)
                for (const auto& note : *clip.notes)
                {
                    const auto on = clip.start + static_cast<juce::int64>(std::llround(note.start * samplesPerQuarter));
                    const auto off = std::max(on + 1, std::min(clip.start + clip.length, clip.start + static_cast<juce::int64>(std::llround(note.end() * samplesPerQuarter))));
                    if (on >= position && on < position + count)
                        events[static_cast<size_t>(used++)] = { static_cast<int>(on - position), static_cast<juce::uint8>(note.pitch), static_cast<juce::uint8>(note.velocity) };
                    if (off >= position && off < position + count)
                        events[static_cast<size_t>(used++)] = { static_cast<int>(off - position), static_cast<juce::uint8>(note.pitch), 0 };
                }
            else if (juce::isPositiveAndBelow(clip.pattern, static_cast<int>(track.patterns.size())))
                used += collectPatternEvents(track.patterns[static_cast<size_t>(clip.pattern)], samplesPerQuarter / 4.0, clip.start, clip.start + clip.length,
                                             clip.offset, position, count, events.data() + used, static_cast<int>(events.size()) - used, track.humanise);
        }
        sortEvents(events.data(), used);
        instrument.render(events.data(), used, output.getWritePointer(0, static_cast<int>(position)), output.getWritePointer(1, static_cast<int>(position)), count);
    }
    return { Mono(output.getReadPointer(0), output.getReadPointer(0) + length), Mono(output.getReadPointer(1), output.getReadPointer(1) + length) };
}

/** The lead line: a melody over part A, the fast run (bars 15-16) in part B, a held ending. */
void playLead(Guitarist& g)
{
    struct Note { int bar; double beat; int pitch; double beats; };
    const std::vector<Note> melody {
        // part A, bars 5-12: Am F C G Am F C G
        { 4, 0, 76, 1.5 }, { 4, 1.5, 74, 0.5 }, { 4, 2, 72, 1 }, { 4, 3, 69, 1 },
        { 5, 0, 72, 1.5 }, { 5, 1.5, 69, 0.5 }, { 5, 2, 65, 2 },
        { 6, 0, 67, 1 }, { 6, 1, 72, 1 }, { 6, 2, 76, 1.5 }, { 6, 3.5, 74, 0.5 },
        { 7, 0, 74, 2 }, { 7, 2, 71, 1 }, { 7, 3, 67, 1 },
        { 8, 0, 69, 0.5 }, { 8, 0.5, 72, 0.5 }, { 8, 1, 76, 1 }, { 8, 2, 81, 1.5 }, { 8, 3.5, 79, 0.5 },
        { 9, 0, 77, 1 }, { 9, 1, 76, 0.5 }, { 9, 1.5, 74, 0.5 }, { 9, 2, 72, 2 },
        { 10, 0, 76, 1 }, { 10, 1, 79, 1 }, { 10, 2, 76, 0.5 }, { 10, 2.5, 74, 0.5 }, { 10, 3, 72, 1 },
        { 11, 0, 74, 1 }, { 11, 1, 71, 1 }, { 11, 2, 67, 2 },
        // part B, bars 13-14: F G
        { 12, 0, 69, 1 }, { 12, 1, 72, 1 }, { 12, 2, 77, 2 },
        { 13, 0, 74, 1 }, { 13, 1, 79, 1 }, { 13, 2, 74, 0.5 }, { 13, 2.5, 76, 0.5 }, { 13, 3, 79, 1 },
        // the ending, bars 17-19: F G Am
        { 16, 0, 72, 2 }, { 16, 2, 69, 2 }, { 17, 0, 71, 2 }, { 17, 2, 74, 2 }, { 18, 0, 69, 6 },
    };
    for (const auto& note : melody)
        g.pick(note.bar * pieceBar + note.beat * pieceBeat, note.pitch, 100, note.beats * pieceBeat * 0.92);
    // The hard part, bars 15-16: sixteenths up and down the A minor pentatonic, landing on A.
    const int run[] { 69, 72, 74, 76, 79, 81, 84, 81, 79, 76, 74, 72, 69, 67, 64, 62, 60, 62, 64, 67, 69, 72, 74, 76 };
    for (int step = 0; step < 24; ++step)
        g.pick(14 * pieceBar + step * pieceBeat / 4.0, run[step], step % 4 == 0 ? 108 : 98, pieceBeat / 4.0 * 0.95);
    g.pick(15 * pieceBar + 2.0 * pieceBeat, 81, 110, 2.0 * pieceBeat * 0.95);
}

void writePiece(const juce::File& resources)
{
    ArrangementState state;
    state.sampleRate = rate;
    state.bpm = pieceBpm;
    struct Part { const char* name; juce::StringArray chords; float level; };
    const Part parts[] { { "Intro", { "Am", "F", "C", "G" }, 0.45f },
                         { "Teil A", { "Am", "F", "C", "G", "Am", "F", "C", "G" }, 0.6f },
                         { "Teil B", { "F", "G", "Am", "Am" }, 0.9f },
                         { "Schluss", { "F", "G" }, 0.7f },
                         { "Ende", { "Am" }, 0.75f } };
    int bar = 0;
    for (const auto& part : parts)
    {
        ChordSection section;
        section.name = part.name;
        section.firstBar = bar;
        section.bars = part.chords.size();
        section.text = part.chords.joinIntoString(" | ");
        section.key = "A-Moll";
        section.level = part.level;
        state.chordSections.push_back(section);
        for (const auto& chord : part.chords)
            edit::setChord(state, bar++, 1.0, chord);
    }
    const auto lastBar = bar - 1;
    const auto grid = TimeGrid::of(state);
    const auto samplesPerQuarter = grid.samplesPerQuarter();
    const auto endQuarter = lastBar * 4.0;
    const auto seconds = bar * pieceBar + 2.5;
    const auto length = static_cast<juce::int64>(samplesOf(seconds));

    const auto drumId = accompaniment::addRockDrums(state);
    if (const auto* made = state.findTrack(drumId))
        for (const auto& section : made->drumSections)
            std::cout << "    drums " << section.name << "  bars " << section.firstBar + 1 << "-" << section.firstBar + section.bars << "  " << section.groove
                      << (section.crash ? "  crash" : "") << '\n';
    // The band stops on the downbeat of the last bar: that chord rings, nothing after it.
    const auto endOnDownbeat = [&](Track track)
    {
        for (auto& clip : track.clips)
        {
            if (clip.notes == nullptr)
            {
                const auto stop = static_cast<juce::int64>(std::llround((endQuarter + 0.25) * samplesPerQuarter));
                clip.length = std::max<juce::int64>(0, std::min(clip.length, stop - clip.start));
                continue;
            }
            auto notes = std::make_shared<MidiNotes>();
            const auto clipQuarter = static_cast<double>(clip.start) / samplesPerQuarter;
            for (auto note : *clip.notes)
            {
                const auto at = clipQuarter + note.start;
                if (at > endQuarter + 0.05)
                    continue;
                if (at > endQuarter - 0.05)
                {
                    note.length = 8.0;
                    note.velocity = std::max(note.velocity, 100);
                }
                else
                    note.length = std::min(note.length, endQuarter - at - 0.02);
                notes->push_back(note);
            }
            clip.notes = notes;
            clip.length = std::max(clip.length, length - clip.start);
        }
        return track;
    };
    const auto layer = [&](AccompanimentStyle::Layer kind, int take)
    {
        auto track = edit::makeMidiTrack(state, "layer");
        AccompanimentStyle style;
        style.layer = kind;
        style.take = take;
        style.riff = 3;
        track.accompaniment = Accompaniment { style, true, {} };
        accompaniment::regenerate(state, track);
        return endOnDownbeat(track);
    };
    juce::String error;
    const auto sampler = [&](const juce::String& bank, int take)
    {
        auto loaded = GuitarSampler::load(guitarBanks, GuitarSampler::settingsFor(bank, take), error);
        if (loaded == nullptr)
            throw std::runtime_error(error.toStdString());
        return loaded;
    };
    auto kit = SampleKit::load(resources.getChildFile("drums"), SampleKit::defaultKitId(), error);
    if (kit == nullptr)
        throw std::runtime_error("drums: " + error.toStdString());
    auto drums = renderTrack(state, endOnDownbeat(*state.findTrack(drumId)), *kit, length);
    auto bass = renderTrack(state, layer(AccompanimentStyle::Layer::rockBass, 0), *sampler(GuitarSampler::bassBankId(), 0), length)[0];
    auto left = renderTrack(state, layer(AccompanimentStyle::Layer::guitar, 0), *sampler(GuitarSampler::guitarBankId(), 0), length)[0];
    auto right = renderTrack(state, layer(AccompanimentStyle::Layer::guitar, 1), *sampler(GuitarSampler::guitarBankId(), 1), length)[0];
    amp(left, "Tim R JCM2000 Crunch.nam");
    cabinet(left, "Jester Brutal - Cookie Monster 48k.wav");
    amp(right, "Helga B JSX-Crunch-NoBoost-0,004.nam");
    cabinet(right, "Jester Brutal - Vertical Lip Stabber 48k.wav");

    Guitarist leadPlayer(112, 4.0);
    playLead(leadPlayer);
    auto lead = render(leadPlayer, seconds, 5, true);
    amp(lead, "Tim R JCM2000 L2 G6.nam");
    cabinet(lead, "Jester Brutal - Cookie Monster 48k.wav");
    delay(lead, { static_cast<float>(0.75 * pieceBeat), 0.3f, 0.2f });

    // Levels against the drums (loudness), guitars hard left and right, the lead in the middle with some room.
    const auto drumLoudness = loudness(drums);
    const auto setTo = [&](Mono& audio, double belowDrums) { scale(audio, juce::Decibels::decibelsToGain(drumLoudness - belowDrums - loudness({ audio }))); };
    setTo(bass, 3.0);
    setTo(left, 4.0);
    setTo(right, 4.0);
    setTo(lead, 0.5);
    Channels leadStereo { lead, lead };
    {
        nam::effects::ReverbProcessor room;
        room.prepare({ rate, static_cast<juce::uint32>(blockSize), 2 });
        room.setRoomSize(0.45f);
        room.setDecay(1.8f);
        room.setMix(0.18f);
        for (size_t position = 0; position < leadStereo[0].size(); position += blockSize)
        {
            float* channels[] { leadStereo[0].data() + position, leadStereo[1].data() + position };
            room.process(juce::dsp::AudioBlock<float>(channels, 2, std::min<size_t>(blockSize, leadStereo[0].size() - position)));
        }
    }
    Channels mix(2, Mono(static_cast<size_t>(length), 0.0f));
    for (size_t index = 0; index < mix[0].size(); ++index)
    {
        mix[0][index] = drums[0][index] + bass[index] + left[index] + leadStereo[0][index];
        mix[1][index] = drums[1][index] + bass[index] + right[index] + leadStereo[1][index];
    }
    fadeOut(mix, 1.2);
    // Like a finished track, but with room: about -16 LUFS, never above -1 dBFS.
    auto gain = -16.0 - loudness(mix);
    gain = std::min(gain, -1.0 - decibels(peak(mix)));
    scale(mix, juce::Decibels::decibelsToGain(gain));
    write("a8-practice-piece.wav", mix);
    for (const auto& section : state.chordSections)
        std::cout << "    " << std::left << std::setw(8) << section.name << std::right << std::fixed << std::setprecision(2)
                  << " bars " << section.firstBar + 1 << "-" << section.firstBar + section.bars << "  "
                  << section.firstBar * pieceBar << "-" << (section.firstBar + section.bars) * pieceBar << " s  rms "
                  << std::setprecision(1) << decibels(rms(mix, section.firstBar * pieceBar, (section.firstBar + section.bars) * pieceBar)) << " dBFS\n";
    std::cout << "    hard part (run), bars 15-16: " << std::setprecision(3) << 14 * pieceBar << " - " << 16 * pieceBar << " s\n";
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        if (argc < 3)
            throw std::runtime_error("usage: TutorialMedia <resources directory> <output directory> [di | compare | piece | all]");
        const juce::File resources(juce::String::fromUTF8(argv[1]));
        outputDirectory = juce::File(juce::String::fromUTF8(argv[2]));
        const juce::String what = argc > 3 ? juce::String(argv[3]) : juce::String("all");
        outputDirectory.createDirectory();
        guitarBanks = resources.getChildFile("guitars");
        defaults = resources.getChildFile("defaults");

        // The DI files: dry, mono, peaks like a guitar on a well-set interface input.
        const auto peakAt = [](Mono& audio, double db) { scale(audio, juce::Decibels::decibelsToGain(db) / peak({ audio })); };
        auto chords = loopOf(playChords, 4.0 * chordsBar, 11, 5.0, 0, false);
        auto riff = loopOf(playRiff, 4.0 * riffBar, 22, 3.5, 1, true);
        auto lick = loopOf(playLick, 4.0 * lickBar, 33, 5.0, 2, true);
        peakAt(chords, -10.0);
        peakAt(riff, -7.0);
        peakAt(lick, -8.0);

        if (what == "di" || what == "all")
        {
            std::cout << "DI (mono, through the rig)\n";
            write("di-chords-clean.wav", { chords });
            reportBars("di-chords-clean", chords, 0.0, chordsBar, 4);
            write("di-riff-rock.wav", { riff });
            reportBars("di-riff-rock", riff, 0.0, riffBar, 4);
            write("di-lick.wav", { lick });

            Guitarist freePlayer(44, 4.0);
            playFreeLoop(freePlayer);
            Channels freeLoop { render(freePlayer, freeLead + 4.0 * freeBar + freeTail, 3, true) };
            fadeOut(freeLoop, 0.1);
            scale(freeLoop, juce::Decibels::decibelsToGain(-8.0) / peak(freeLoop));
            write("a1-free-loop.wav", freeLoop);
            reportBars("a1-free-loop", freeLoop[0], freeLead, freeBar, 5);

            // The song: the takes and the whole song share one input level.
            std::vector<std::pair<juce::String, Channels>> song;
            for (int take = 1; take <= 3; ++take)
                song.push_back({ "song-guitar-refrain-take" + juce::String(take) + ".wav",
                                 { loopOf([take](Guitarist& g, double start) { playRefrainTake(g, start, take); }, 8.0 * songBar, 100 + take, take == 3 ? 6.0 : 4.5, take, false) } });
            Guitarist songPlayer(7, 4.5);
            playSong(songPlayer);
            Channels full { render(songPlayer, 20.0 * songBar, 0, false) };
            fadeOut(full, 0.25);
            song.push_back({ "song-guitar-full.wav", full });
            double loudest = 0.0;
            for (const auto& [name, audio] : song)
                loudest = std::max(loudest, peak(audio));
            for (auto& [name, audio] : song)
            {
                scale(audio, juce::Decibels::decibelsToGain(-8.0) / loudest);
                write(name, audio);
                const auto isFull = name.contains("full");
                reportBars(name, audio[0], 0.0, songBar, isFull ? 20 : 8);
                if (isFull)
                    std::cout << "    rms intro " << std::fixed << std::setprecision(1) << decibels(rms(audio, 0.0, 4 * songBar)) << ", verse " << decibels(rms(audio, 4 * songBar, 12 * songBar))
                              << ", refrain " << decibels(rms(audio, 12 * songBar, 20 * songBar)) << " dBFS\n";
            }
        }

        if (what == "compare" || what == "all")
        {
            std::cout << "Comparisons (stereo, as they are)\n";
            const auto through = [](const juce::String& model, const juce::String& impulse)
            {
                return [model, impulse](Mono& audio) { amp(audio, model); if (impulse.isNotEmpty()) cabinet(audio, impulse); };
            };
            const juce::String twin = "Tim R Fender TwinVerb Norm Bright.nam", jcm = "Tim R JCM2000 Crunch.nam", evh = "Helga B 6505+ Red Ch - NoBoost rock.nam",
                               jsx = "Helga B JSX-Crunch-NoBoost-0,004.nam";
            const juce::String emerald = "Jester Emerald - Nacho Guacamole 48k.wav", cookie = "Jester Brutal - Cookie Monster 48k.wav",
                               stabber = "Jester Brutal - Vertical Lip Stabber 48k.wav", marshall = "T3K Marshall JCM900 1960 4x12 - SM57.wav";
            writeComparison({ { "r1-same-riff-amp-a.wav", throughLoop(riff, through(twin, emerald)) },
                              { "r1-same-riff-amp-b.wav", throughLoop(riff, through(jcm, emerald)) },
                              { "r1-same-riff-amp-c.wav", throughLoop(riff, through(evh, emerald)) } }, -20.0);
            // The boxes differ by up to 10 dB in the lows and the presence range (the Jester IRs are too much alike for this).
            writeComparison({ { "r1-same-amp-box-a.wav", throughLoop(riff, through(jcm, cookie)) },
                              { "r1-same-amp-box-b.wav", throughLoop(riff, through(jcm, marshall)) } }, -20.0);
            const DelaySettings echo { static_cast<float>(0.75 * lickBeat), 0.45f, 0.35f };
            auto before = throughLoop(lick, [&](Mono& audio) { delay(audio, echo); through(jsx, stabber)(audio); });
            auto after = throughLoop(lick, [&](Mono& audio) { through(jsx, stabber)(audio); delay(audio, echo); });
            // How loud the echoes are in the rests, against the phrases (the delay before the amp is compressed and distorted with it).
            for (const auto& [name, audio] : { std::pair { "before", &before }, std::pair { "after ", &after } })
                std::cout << "    delay " << name << " the amp: echoes in the rest " << std::fixed << std::setprecision(1)
                          << decibels(rms({ *audio }, 1.0 * lickBar, 2.0 * lickBar) / rms({ *audio }, 0.0, 0.9 * lickBar)) << " dB against the phrase\n";
            writeComparison({ { "r2-delay-before-amp.wav", before }, { "r2-delay-after-amp.wav", after } }, -20.0);
            writeComparison({ { "b1-no-box.wav", throughLoop(riff, through(evh, {})) }, { "b1-with-box.wav", throughLoop(riff, through(evh, cookie)) } }, -20.0);
        }

        if (what == "piece" || what == "all")
        {
            std::cout << "Practice piece (stereo)\n";
            writePiece(resources);
        }
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

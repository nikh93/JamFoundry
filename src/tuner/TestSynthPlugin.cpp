// "JamFoundry Test Synth": a tiny VST3 instrument for development builds only. It gives
// --tutorial-verify an instrument to load (the plugins tutorial's extra goal) without
// depending on what the developer has installed. Never part of the release package.

#include <juce_audio_processors/juce_audio_processors.h>

namespace
{
struct AnyNote final : juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

/** A sine with a short fade in and out. */
class SineVoice final : public juce::SynthesiserVoice
{
public:
    bool canPlaySound(juce::SynthesiserSound* sound) override { return dynamic_cast<AnyNote*>(sound) != nullptr; }

    void startNote(int note, float velocity, juce::SynthesiserSound*, int) override
    {
        phase = 0.0;
        step = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz(note) / getSampleRate();
        level = 0.2f * velocity;
        envelope.setSampleRate(getSampleRate());
        envelope.setParameters({ 0.005f, 0.1f, 0.8f, 0.2f });
        envelope.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
            envelope.noteOff();
        else
        {
            envelope.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& buffer, int start, int count) override
    {
        if (! isVoiceActive())
            return;
        for (int sample = start; sample < start + count; ++sample)
        {
            const auto value = static_cast<float>(std::sin(phase)) * level * envelope.getNextSample();
            phase += step;
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                buffer.addSample(channel, sample, value);
            if (! envelope.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    juce::ADSR envelope;
    double phase = 0.0, step = 0.0;
    float level = 0.0f;
};

class TestSynth final : public juce::AudioProcessor
{
public:
    TestSynth() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true))
    {
        addParameter(volume = new juce::AudioParameterFloat(juce::ParameterID { "volume", 1 }, "Volume",
                                                            juce::NormalisableRange<float>(0.0f, 1.0f), 0.8f));
        for (int voice = 0; voice < 8; ++voice)
            synth.addVoice(new SineVoice());
        synth.addSound(new AnyNote());
    }

    const juce::String getName() const override { return "JamFoundry Test Synth"; }
    void prepareToPlay(double sampleRate, int) override { synth.setCurrentPlaybackSampleRate(sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override
    {
        const auto out = layouts.getMainOutputChannelSet();
        return layouts.getMainInputChannelSet().isDisabled() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        buffer.clear();
        synth.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());
        buffer.applyGain(volume->get());
    }

    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor(*this); }
    bool hasEditor() const override { return true; }
    double getTailLengthSeconds() const override { return 0.2; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& data) override { juce::MemoryOutputStream(data, false).writeFloat(volume->get()); }
    void setStateInformation(const void* data, int size) override
    {
        if (size >= static_cast<int>(sizeof(float)))
            *volume = juce::MemoryInputStream(data, static_cast<size_t>(size), false).readFloat();
    }

private:
    juce::Synthesiser synth;
    juce::AudioParameterFloat* volume = nullptr;
};
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TestSynth(); }

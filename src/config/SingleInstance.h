#pragma once

#include <juce_events/juce_events.h>

#include <functional>
#include <memory>

/** Only one JamFoundry per user for normal starts: the running app holds a named pipe, a second
    start finds it, asks the user and can tell the first one to quit (it saves as on every quit).
    Diagnostic modes, the plugin scanner and agents (--mcp) do not take part. */
class SingleInstance final : private juce::InterprocessConnection
{
public:
    /** `profile`: the --profile folder, if any (each profile is an instance of its own). */
    explicit SingleInstance(const juce::String& profile = {});
    ~SingleInstance() override;

    /** True when another normal start holds the instance (it answers on the pipe). */
    [[nodiscard]] bool otherIsRunning() const;
    /** Sends a request to the running instance: "quit" or "front". False if none answered. */
    bool send(const juce::String& request) const;

    /** Takes the instance for this process; false while another one holds it. */
    bool claim();

    /** Called on the message thread when a second start asks this one to quit or to come to the front. */
    std::function<void()> onQuitRequested, onFrontRequested;

private:
    void connectionMade() override {}
    void connectionLost() override;
    void messageReceived(const juce::MemoryBlock&) override;

    juce::String pipeName;
    bool claimed = false;
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
};

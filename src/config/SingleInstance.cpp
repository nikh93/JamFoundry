#include "SingleInstance.h"

namespace
{
/** A client end of the pipe for one request. */
class Request final : public juce::InterprocessConnection
{
public:
    Request() : juce::InterprocessConnection(false) {}
    ~Request() override { disconnect(); }
    void connectionMade() override {}
    void connectionLost() override {}
    void messageReceived(const juce::MemoryBlock&) override {}
};
} // namespace

SingleInstance::SingleInstance(const juce::String& profile) : juce::InterprocessConnection(true)
{
    juce::String user;
    for (const auto c : juce::SystemStats::getLogonName())
        if (juce::CharacterFunctions::isLetterOrDigit(c))
            user << juce::String::charToString(c);
    pipeName = "JamFoundry-instance-" + user;
    if (profile.isNotEmpty())
        pipeName << "-" << juce::String::toHexString(profile.toLowerCase().hashCode64());
}

SingleInstance::~SingleInstance()
{
    *alive = false;
    disconnect();
}

bool SingleInstance::otherIsRunning() const
{
    Request probe;
    return probe.connectToPipe(pipeName, 500);
}

bool SingleInstance::send(const juce::String& request) const
{
    Request connection;
    if (! connection.connectToPipe(pipeName, 500))
        return false;
    juce::MemoryBlock message(request.toRawUTF8(), request.getNumBytesAsUTF8());
    return connection.sendMessage(message);
}

bool SingleInstance::claim()
{
    // Only when nobody answers: a pipe left behind by a crash (Linux) does not count.
    if (otherIsRunning())
        return false;
    claimed = createPipe(pipeName, -1, false);
    return claimed;
}

void SingleInstance::connectionLost()
{
    // A second start asked (or only looked) and went: listen again for the next one.
    if (! claimed)
        return;
    juce::MessageManager::callAsync([this, alive = alive]
    {
        if (! *alive)
            return;
        disconnect();
        createPipe(pipeName, -1, false);
    });
}

void SingleInstance::messageReceived(const juce::MemoryBlock& message)
{
    const auto request = message.toString();
    if (request == "quit" && onQuitRequested)
        onQuitRequested();
    else if (request == "front" && onFrontRequested)
        onFrontRequested();
}

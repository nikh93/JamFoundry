#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

/** The app's interface for agents: a Model Context Protocol (MCP) server inside the
    running program (docs/Automation.md). McpProtocol speaks JSON-RPC 2.0 and knows the
    tools; McpHttpServer carries it over "Streamable HTTP" on 127.0.0.1 and runs every
    tool call on the message thread. The tools themselves are registered by the app
    (MainComponentAutomation.cpp) with the help of UiDriver.h. */
namespace automation
{
/** What a tool call returns: MCP content blocks (text, images) and the data as an object. */
struct ToolResult
{
    juce::Array<juce::var> content;
    juce::var structured; // structuredContent: an object, or void
    bool isError = false;

    /** A value as JSON text (and as structuredContent when it is an object). */
    static ToolResult data(const juce::var& value);
    static ToolResult text(const juce::String&);
    static ToolResult error(const juce::String& message);
    /** Adds an image block (base64). */
    ToolResult& withImage(const juce::MemoryBlock& bytes, const juce::String& mimeType);
    [[nodiscard]] juce::var toVar() const;
};

/** Hands a tool's result back; called once, at once or later (a wait). */
using Reply = std::function<void(ToolResult)>;

struct Tool
{
    juce::String name, title, description;
    juce::var inputSchema;                                          // a JSON schema object
    std::function<void(const juce::var& arguments, Reply)> run;     // on the message thread
    bool readOnly = false;
    bool destructive = false;
    /** How long the caller waits for the reply; tools that wait read "timeout_ms" on top. */
    int timeoutMs = 30000;
};

/** Small helpers to write input schemas. */
namespace schema
{
juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties, juce::StringArray required = {});
juce::var string(const juce::String& description, juce::StringArray choices = {});
juce::var number(const juce::String& description);
juce::var integer(const juce::String& description);
juce::var boolean(const juce::String& description);
juce::var array(const juce::var& items, const juce::String& description);
/** Any JSON value. */
juce::var any(const juce::String& description);
} // namespace schema

/** The protocol without a transport: one JSON-RPC message (or a batch) in, the reply out. */
class McpProtocol
{
public:
    McpProtocol(juce::String serverName, juce::String serverVersion, juce::String instructions);

    void add(Tool);
    [[nodiscard]] const std::vector<Tool>& tools() const noexcept { return toolList; }
    [[nodiscard]] const Tool* find(const juce::String& name) const;

    /** Runs a tool and returns its result: the HTTP server hands it to the message thread and waits. */
    using Dispatch = std::function<ToolResult(const Tool&, const juce::var& arguments)>;
    /** The reply to a request (or an array for a batch); void for notifications and responses. */
    [[nodiscard]] juce::var handle(const juce::var& message, const Dispatch&);

    /** Given out with the reply to "initialize" (header Mcp-Session-Id). */
    [[nodiscard]] juce::String sessionId() const;
    /** Newest first. */
    static const juce::StringArray& protocolVersions();

    static constexpr int parseError = -32700, invalidRequest = -32600, methodNotFound = -32601, invalidParams = -32602, internalError = -32603;
    static juce::var errorReply(const juce::var& id, int code, const juce::String& message);

private:
    juce::var handleOne(const juce::var& message, const Dispatch&);
    juce::String name, version, instructions;
    std::vector<Tool> toolList;
    mutable std::mutex lock;
    juce::String session;
};

/** Runs a tool on the message thread and waits for its reply (from any other thread). */
ToolResult callOnMessageThread(const Tool&, const juce::var& arguments);

/** MCP over "Streamable HTTP" (POST /mcp, JSON replies) on 127.0.0.1 only. Requests from a
    web page (an Origin other than localhost) are refused; with a token, "Authorization:
    Bearer <token>" is required. Each connection has its own thread; tool calls queue on
    the message thread. */
class McpHttpServer final : private juce::Thread
{
public:
    struct Options
    {
        int port = 0;               // 0: any free port (see port())
        juce::String token;         // empty: none required
        std::function<void(const juce::String&)> log;
        std::function<ToolResult(const Tool&, const juce::var&)> dispatch; // default: callOnMessageThread
    };
    McpHttpServer(McpProtocol&, Options);
    ~McpHttpServer() override;

    /** Listens; false if the port is taken (the reason is logged). */
    bool start();
    void stop();
    [[nodiscard]] int port() const noexcept { return boundPort.load(); }

    /** One request as text in, the response as text out (also what the connection threads use). */
    struct Response
    {
        int status = 200;
        juce::String contentType, body;
        juce::StringPairArray headers;
        [[nodiscard]] juce::String toHttp(bool keepAlive) const;
    };
    struct Request
    {
        juce::String method, path;
        juce::StringPairArray headers; // names in lower case
        juce::String body;
    };
    [[nodiscard]] Response respond(const Request&);

private:
    void run() override;
    class Connection;
    void log(const juce::String&) const;

    McpProtocol& protocol;
    Options options;
    std::unique_ptr<juce::StreamingSocket> listener;
    std::atomic<int> boundPort { 0 };
    std::mutex connectionsLock;
    std::vector<std::unique_ptr<Connection>> connections;
};
} // namespace automation

#include "McpServer.h"

namespace automation
{
//==============================================================================
ToolResult ToolResult::data(const juce::var& value)
{
    ToolResult result;
    auto* block = new juce::DynamicObject();
    block->setProperty("type", "text");
    block->setProperty("text", juce::JSON::toString(value, true));
    result.content.add(juce::var(block));
    if (value.isObject() && value.getDynamicObject() != nullptr)
        result.structured = value;
    return result;
}

ToolResult ToolResult::text(const juce::String& message)
{
    ToolResult result;
    auto* block = new juce::DynamicObject();
    block->setProperty("type", "text");
    block->setProperty("text", message);
    result.content.add(juce::var(block));
    return result;
}

ToolResult ToolResult::error(const juce::String& message)
{
    auto result = text(message);
    result.isError = true;
    return result;
}

ToolResult& ToolResult::withImage(const juce::MemoryBlock& bytes, const juce::String& mimeType)
{
    auto* block = new juce::DynamicObject();
    block->setProperty("type", "image");
    block->setProperty("data", juce::Base64::toBase64(bytes.getData(), bytes.getSize()));
    block->setProperty("mimeType", mimeType);
    content.add(juce::var(block));
    return *this;
}

juce::var ToolResult::toVar() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty("content", content);
    if (! structured.isVoid())
        object->setProperty("structuredContent", structured);
    object->setProperty("isError", isError);
    return juce::var(object);
}

//==============================================================================
namespace schema
{
juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties, juce::StringArray required)
{
    auto* result = new juce::DynamicObject();
    result->setProperty("type", "object");
    auto* props = new juce::DynamicObject();
    for (const auto& [key, value] : properties)
        props->setProperty(key, value);
    result->setProperty("properties", juce::var(props));
    if (! required.isEmpty())
    {
        juce::Array<juce::var> names;
        for (const auto& entry : required)
            names.add(entry);
        result->setProperty("required", names);
    }
    return juce::var(result);
}

static juce::var typed(const char* type, const juce::String& description)
{
    auto* result = new juce::DynamicObject();
    if (type != nullptr)
        result->setProperty("type", type);
    if (description.isNotEmpty())
        result->setProperty("description", description);
    return juce::var(result);
}

juce::var string(const juce::String& description, juce::StringArray choices)
{
    auto result = typed("string", description);
    if (! choices.isEmpty())
    {
        juce::Array<juce::var> values;
        for (const auto& choice : choices)
            values.add(choice);
        result.getDynamicObject()->setProperty("enum", values);
    }
    return result;
}

juce::var number(const juce::String& description) { return typed("number", description); }
juce::var integer(const juce::String& description) { return typed("integer", description); }
juce::var boolean(const juce::String& description) { return typed("boolean", description); }
juce::var any(const juce::String& description) { return typed(nullptr, description); }

juce::var array(const juce::var& items, const juce::String& description)
{
    auto result = typed("array", description);
    result.getDynamicObject()->setProperty("items", items);
    return result;
}
} // namespace schema

//==============================================================================
McpProtocol::McpProtocol(juce::String serverName, juce::String serverVersion, juce::String serverInstructions)
    : name(std::move(serverName)), version(std::move(serverVersion)), instructions(std::move(serverInstructions))
{
}

void McpProtocol::add(Tool tool)
{
    for (auto& existing : toolList)
        if (existing.name == tool.name)
        {
            existing = std::move(tool);
            return;
        }
    toolList.push_back(std::move(tool));
}

const Tool* McpProtocol::find(const juce::String& toolName) const
{
    for (const auto& tool : toolList)
        if (tool.name == toolName)
            return &tool;
    return nullptr;
}

const juce::StringArray& McpProtocol::protocolVersions()
{
    static const juce::StringArray versions { "2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05" };
    return versions;
}

juce::String McpProtocol::sessionId() const
{
    const std::scoped_lock guard(lock);
    return session;
}

juce::var McpProtocol::errorReply(const juce::var& id, int code, const juce::String& message)
{
    auto* error = new juce::DynamicObject();
    error->setProperty("code", code);
    error->setProperty("message", message);
    auto* reply = new juce::DynamicObject();
    reply->setProperty("jsonrpc", "2.0");
    reply->setProperty("id", id);
    reply->setProperty("error", juce::var(error));
    return juce::var(reply);
}

juce::var McpProtocol::handle(const juce::var& message, const Dispatch& dispatch)
{
    if (const auto* batch = message.getArray())
    {
        if (batch->isEmpty())
            return errorReply({}, invalidRequest, "Empty batch.");
        juce::Array<juce::var> replies;
        for (const auto& entry : *batch)
            if (auto reply = handleOne(entry, dispatch); ! reply.isVoid())
                replies.add(reply);
        return replies.isEmpty() ? juce::var() : juce::var(replies);
    }
    return handleOne(message, dispatch);
}

juce::var McpProtocol::handleOne(const juce::var& message, const Dispatch& dispatch)
{
    auto* object = message.getDynamicObject();
    if (object == nullptr || object->getProperty("jsonrpc").toString() != "2.0")
        return errorReply({}, invalidRequest, "Not a JSON-RPC 2.0 message.");
    const auto hasId = object->hasProperty("id");
    const auto id = object->getProperty("id");
    const auto method = object->getProperty("method").toString();
    if (method.isEmpty())
        return {}; // a response (to a request we never send) or garbage without an id: nothing to answer
    if (! hasId)
        return {}; // notifications: "notifications/initialized", "notifications/cancelled" …

    const auto params = object->getProperty("params");
    const auto ok = [&id](const juce::var& result)
    {
        auto* reply = new juce::DynamicObject();
        reply->setProperty("jsonrpc", "2.0");
        reply->setProperty("id", id);
        reply->setProperty("result", result);
        return juce::var(reply);
    };

    if (method == "initialize")
    {
        const auto requested = params.getProperty("protocolVersion", {}).toString();
        const auto agreed = protocolVersions().contains(requested) ? requested : protocolVersions()[0];
        {
            const std::scoped_lock guard(lock);
            session = juce::Uuid().toString();
        }
        auto* capabilities = new juce::DynamicObject();
        auto* toolsCapability = new juce::DynamicObject();
        toolsCapability->setProperty("listChanged", false);
        capabilities->setProperty("tools", juce::var(toolsCapability));
        auto* info = new juce::DynamicObject();
        info->setProperty("name", name);
        info->setProperty("version", version);
        auto* result = new juce::DynamicObject();
        result->setProperty("protocolVersion", agreed);
        result->setProperty("capabilities", juce::var(capabilities));
        result->setProperty("serverInfo", juce::var(info));
        if (instructions.isNotEmpty())
            result->setProperty("instructions", instructions);
        return ok(juce::var(result));
    }
    if (method == "ping")
        return ok(juce::var(new juce::DynamicObject()));
    if (method == "tools/list")
    {
        juce::Array<juce::var> list;
        for (const auto& tool : toolList)
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty("name", tool.name);
            if (tool.title.isNotEmpty())
                entry->setProperty("title", tool.title);
            entry->setProperty("description", tool.description);
            entry->setProperty("inputSchema", tool.inputSchema.isObject() ? tool.inputSchema : schema::object({}));
            auto* annotations = new juce::DynamicObject();
            annotations->setProperty("readOnlyHint", tool.readOnly);
            annotations->setProperty("destructiveHint", tool.destructive);
            annotations->setProperty("openWorldHint", false);
            entry->setProperty("annotations", juce::var(annotations));
            list.add(juce::var(entry));
        }
        auto* result = new juce::DynamicObject();
        result->setProperty("tools", list);
        return ok(juce::var(result));
    }
    if (method == "tools/call")
    {
        const auto toolName = params.getProperty("name", {}).toString();
        const auto* tool = find(toolName);
        if (tool == nullptr)
            return errorReply(id, invalidParams, "Unknown tool: " + toolName);
        auto arguments = params.getProperty("arguments", {});
        if (arguments.isVoid() || arguments.isUndefined())
            arguments = juce::var(new juce::DynamicObject());
        if (! arguments.isObject())
            return errorReply(id, invalidParams, "\"arguments\" must be an object.");
        return ok(dispatch(*tool, arguments).toVar());
    }
    // Lists the client may ask for although the capabilities do not offer them.
    if (method == "resources/list" || method == "resources/templates/list" || method == "prompts/list")
    {
        auto* result = new juce::DynamicObject();
        result->setProperty(method.startsWith("prompts") ? "prompts" : method.contains("templates") ? "resourceTemplates" : "resources", juce::Array<juce::var>());
        return ok(juce::var(result));
    }
    if (method == "logging/setLevel")
        return ok(juce::var(new juce::DynamicObject()));
    return errorReply(id, methodNotFound, "Unknown method: " + method);
}

//==============================================================================
ToolResult callOnMessageThread(const Tool& tool, const juce::var& arguments)
{
    struct Pending
    {
        juce::WaitableEvent done;
        std::mutex lock;
        std::optional<ToolResult> result;
    };
    auto pending = std::make_shared<Pending>();
    const auto reply = [pending](ToolResult result)
    {
        {
            const std::scoped_lock guard(pending->lock);
            if (pending->result.has_value())
                return;
            pending->result = std::move(result);
        }
        pending->done.signal();
    };
    auto run = tool.run;
    const auto call = [run, arguments, reply]
    {
        try
        {
            run(arguments, reply);
        }
        catch (const std::exception& problem)
        {
            reply(ToolResult::error(juce::String("The tool failed: ") + problem.what()));
        }
    };
    auto* messages = juce::MessageManager::getInstanceWithoutCreating();
    if (messages == nullptr)
        return ToolResult::error("The app has no message thread (it is closing).");
    if (messages->isThisTheMessageThread())
        call();
    else if (! juce::MessageManager::callAsync(call))
        return ToolResult::error("The app is closing.");
    // Tools that wait take their own timeout on top of the usual one.
    const auto extra = static_cast<int>(arguments.getProperty("timeout_ms", 0));
    const auto limit = tool.timeoutMs + juce::jlimit(0, 600000, extra);
    if (! pending->done.wait(limit))
        return ToolResult::error("No reply from the app within " + juce::String(limit) + " ms (it may be busy or showing a native dialog).");
    const std::scoped_lock guard(pending->lock);
    return *pending->result;
}

//==============================================================================
juce::String McpHttpServer::Response::toHttp(bool keepAlive) const
{
    juce::String reason = status == 200 ? "OK" : status == 202 ? "Accepted" : status == 204 ? "No Content" : status == 400 ? "Bad Request"
                        : status == 401 ? "Unauthorized" : status == 403 ? "Forbidden" : status == 404 ? "Not Found"
                        : status == 405 ? "Method Not Allowed" : status == 413 ? "Payload Too Large" : "Error";
    const auto bytes = body.toUTF8();
    const auto length = static_cast<int>(std::strlen(bytes.getAddress()));
    juce::String head;
    head << "HTTP/1.1 " << status << " " << reason << "\r\n";
    if (contentType.isNotEmpty())
        head << "Content-Type: " << contentType << "\r\n";
    head << "Content-Length: " << length << "\r\n";
    head << "Cache-Control: no-store\r\n";
    head << "Connection: " << (keepAlive ? "keep-alive" : "close") << "\r\n";
    for (const auto& key : headers.getAllKeys())
        head << key << ": " << headers[key] << "\r\n";
    head << "\r\n";
    return head + body;
}

McpHttpServer::Response McpHttpServer::respond(const Request& request)
{
    Response response;
    const auto json = [&response](int status, const juce::var& value)
    {
        response.status = status;
        response.contentType = "application/json";
        response.body = juce::JSON::toString(value, true);
    };
    const auto path = request.path.upToFirstOccurrenceOf("?", false, false);
    if (request.method == "GET" && path == "/health")
    {
        response.contentType = "text/plain";
        response.body = "ok";
        return response;
    }
    if (path != "/mcp" && path != "/")
    {
        response.status = 404;
        return response;
    }
    // A page in a browser must not drive the app (DNS rebinding): only local origins.
    if (const auto origin = request.headers["origin"]; origin.isNotEmpty())
    {
        const auto host = origin.fromFirstOccurrenceOf("://", false, false).upToFirstOccurrenceOf("/", false, false);
        const auto bare = host.startsWith("[") ? host.upToFirstOccurrenceOf("]", true, false) : host.upToFirstOccurrenceOf(":", false, false);
        if (bare != "localhost" && bare != "127.0.0.1" && bare != "[::1]")
        {
            json(403, McpProtocol::errorReply({}, McpProtocol::invalidRequest, "Origin not allowed: " + origin));
            return response;
        }
    }
    if (options.token.isNotEmpty() && request.headers["authorization"].trim() != "Bearer " + options.token)
    {
        response.headers.set("WWW-Authenticate", "Bearer");
        json(401, McpProtocol::errorReply({}, McpProtocol::invalidRequest, "Missing or wrong bearer token."));
        return response;
    }
    if (request.method == "GET")
    {
        // No server-initiated stream: every reply comes with its request.
        response.status = 405;
        response.headers.set("Allow", "POST, DELETE");
        return response;
    }
    if (request.method == "DELETE")
        return response; // the session ends; nothing is kept per session
    if (request.method == "OPTIONS")
    {
        response.status = 204;
        return response;
    }
    if (request.method != "POST")
    {
        response.status = 405;
        response.headers.set("Allow", "POST, DELETE");
        return response;
    }
    juce::var message;
    if (const auto parsed = juce::JSON::parse(request.body, message); parsed.failed())
    {
        json(400, McpProtocol::errorReply({}, McpProtocol::parseError, "Invalid JSON: " + parsed.getErrorMessage()));
        return response;
    }
    const auto dispatch = options.dispatch ? options.dispatch : McpProtocol::Dispatch(callOnMessageThread);
    const auto reply = protocol.handle(message, [this, &dispatch](const Tool& tool, const juce::var& arguments)
    {
        log("[MCP] " + tool.name + " " + juce::JSON::toString(arguments, true).substring(0, 300));
        return dispatch(tool, arguments);
    });
    if (message.getProperty("method", {}).toString() == "initialize")
        response.headers.set("Mcp-Session-Id", protocol.sessionId());
    if (reply.isVoid())
    {
        response.status = 202;
        return response;
    }
    json(200, reply);
    return response;
}

//==============================================================================
/** One client connection: requests one after another (keep-alive) until it closes. */
class McpHttpServer::Connection final : public juce::Thread
{
public:
    Connection(McpHttpServer& owner, std::unique_ptr<juce::StreamingSocket> client)
        : juce::Thread("MCP connection"), server(owner), socket(std::move(client))
    {
    }
    ~Connection() override
    {
        socket->close();
        stopThread(5000);
    }
    [[nodiscard]] bool finished() const noexcept { return done.load(); }
    void shut() { signalThreadShouldExit(); socket->close(); }

private:
    void run() override
    {
        juce::MemoryBlock buffer;
        auto idleSince = juce::Time::getMillisecondCounter();
        while (! threadShouldExit())
        {
            // A complete request in the buffer: answer it.
            if (auto request = take(buffer))
            {
                if (! request->has_value())
                {
                    sendRaw(Response { 400, "text/plain", "Bad request", {} }.toHttp(false));
                    break;
                }
                const auto& value = **request;
                const auto keepAlive = ! value.headers["connection"].equalsIgnoreCase("close");
                if (! sendRaw(server.respond(value).toHttp(keepAlive)) || ! keepAlive)
                    break;
                idleSince = juce::Time::getMillisecondCounter();
                continue;
            }
            const auto ready = socket->waitUntilReady(true, 200);
            if (ready < 0)
                break;
            if (ready == 0)
            {
                if (juce::Time::getMillisecondCounter() - idleSince > 300000u)
                    break;
                continue;
            }
            char chunk[16384];
            const auto read = socket->read(chunk, sizeof(chunk), false);
            if (read <= 0)
                break;
            buffer.append(chunk, static_cast<size_t>(read));
            if (buffer.getSize() > maximumRequest)
            {
                sendRaw(Response { 413, "text/plain", "Too large", {} }.toHttp(false));
                break;
            }
        }
        socket->close();
        done = true;
    }

    /** The first request in the buffer, removed from it; nullopt while incomplete,
        an empty optional inside when it cannot be read. */
    std::optional<std::optional<Request>> take(juce::MemoryBlock& buffer)
    {
        const auto* bytes = static_cast<const char*>(buffer.getData());
        const auto size = buffer.getSize();
        size_t headerEnd = 0;
        for (size_t index = 3; index < size; ++index)
            if (bytes[index - 3] == '\r' && bytes[index - 2] == '\n' && bytes[index - 1] == '\r' && bytes[index] == '\n')
            {
                headerEnd = index + 1;
                break;
            }
        if (headerEnd == 0)
            return size > 65536 ? std::optional<std::optional<Request>>(std::optional<Request>()) : std::nullopt;
        const auto head = juce::String::fromUTF8(bytes, static_cast<int>(headerEnd));
        auto lines = juce::StringArray::fromLines(head);
        lines.removeEmptyStrings();
        if (lines.isEmpty())
            return std::optional<Request>();
        Request request;
        const auto first = juce::StringArray::fromTokens(lines[0], " ", "");
        if (first.size() < 2)
            return std::optional<Request>();
        request.method = first[0].toUpperCase();
        request.path = first[1];
        for (int index = 1; index < lines.size(); ++index)
            request.headers.set(lines[index].upToFirstOccurrenceOf(":", false, false).trim().toLowerCase(),
                                lines[index].fromFirstOccurrenceOf(":", false, false).trim());
        if (request.headers["transfer-encoding"].containsIgnoreCase("chunked"))
            return std::optional<Request>(); // clients send a length
        const auto length = static_cast<size_t>(juce::jmax(0, request.headers["content-length"].getIntValue()));
        if (length > maximumRequest)
            return std::optional<Request>();
        if (size < headerEnd + length)
            return std::nullopt;
        request.body = juce::String::fromUTF8(bytes + headerEnd, static_cast<int>(length));
        juce::MemoryBlock rest(bytes + headerEnd + length, size - headerEnd - length);
        buffer = std::move(rest);
        return std::optional<Request>(std::move(request));
    }

    bool sendRaw(const juce::String& text)
    {
        const auto bytes = text.toUTF8();
        const auto total = static_cast<int>(std::strlen(bytes.getAddress()));
        // Reading leaves the socket non-blocking: a full send buffer (small on macOS) refuses the
        // rest for now, so wait until it takes more instead of cutting the reply off.
        auto lastProgress = juce::Time::getMillisecondCounter();
        for (int sent = 0; sent < total;)
        {
            const auto written = socket->write(bytes.getAddress() + sent, total - sent);
            if (written > 0)
            {
                sent += written;
                lastProgress = juce::Time::getMillisecondCounter();
                continue;
            }
            if (threadShouldExit() || ! socket->isConnected() || juce::Time::getMillisecondCounter() - lastProgress > 30000u
                || socket->waitUntilReady(false, 1000) < 0)
                return false;
        }
        return true;
    }

    static constexpr size_t maximumRequest = 32u * 1024u * 1024u;
    McpHttpServer& server;
    std::unique_ptr<juce::StreamingSocket> socket;
    std::atomic<bool> done { false };
};

McpHttpServer::McpHttpServer(McpProtocol& mcp, Options serverOptions)
    : juce::Thread("MCP server"), protocol(mcp), options(std::move(serverOptions))
{
}

McpHttpServer::~McpHttpServer()
{
    stop();
}

void McpHttpServer::log(const juce::String& message) const
{
    if (options.log)
        options.log(message);
}

bool McpHttpServer::start()
{
    listener = std::make_unique<juce::StreamingSocket>();
    if (! listener->createListener(options.port, "127.0.0.1"))
    {
        log("[MCP] Cannot listen on 127.0.0.1:" + juce::String(options.port) + " (port taken?)");
        listener.reset();
        return false;
    }
    boundPort = listener->getBoundPort();
    log("[MCP] Listening on http://127.0.0.1:" + juce::String(boundPort.load()) + "/mcp");
    startThread();
    return true;
}

void McpHttpServer::stop()
{
    signalThreadShouldExit();
    if (listener != nullptr)
        listener->close();
    stopThread(4000);
    std::vector<std::unique_ptr<Connection>> closing;
    {
        const std::scoped_lock guard(connectionsLock);
        closing.swap(connections);
    }
    for (auto& connection : closing)
        connection->shut();
    closing.clear(); // joins each
    listener.reset();
}

void McpHttpServer::run()
{
    while (! threadShouldExit() && listener != nullptr)
    {
        std::unique_ptr<juce::StreamingSocket> client(listener->waitForNextConnection());
        if (client == nullptr)
        {
            if (threadShouldExit() || ! listener->isConnected())
                break;
            continue;
        }
        const std::scoped_lock guard(connectionsLock);
        connections.erase(std::remove_if(connections.begin(), connections.end(), [](const auto& connection) { return connection->finished(); }),
                          connections.end());
        connections.push_back(std::make_unique<Connection>(*this, std::move(client)));
        connections.back()->startThread();
    }
}
} // namespace automation

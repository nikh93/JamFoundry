#include <juce_gui_basics/juce_gui_basics.h>

#include "automation/HelpIndex.h"
#include "automation/McpServer.h"
#include "automation/UiDriver.h"

namespace
{
using namespace automation;

/** A tool call run on the calling thread (the tests have no message loop running). */
ToolResult runHere(const Tool& tool, const juce::var& arguments)
{
    std::optional<ToolResult> result;
    tool.run(arguments, [&result](ToolResult reply) { result = std::move(reply); });
    return result.has_value() ? *result : ToolResult::error("no reply");
}

juce::var parse(const juce::String& json)
{
    return juce::JSON::parse(json);
}

/** A protocol with one tool, "echo". */
struct EchoProtocol final : McpProtocol
{
    EchoProtocol() : McpProtocol("test", "1.0", "Instructions.")
    {
        add({ "echo", "Echo", "Returns its arguments.", schema::object({ { "word", schema::string("A word.") } }, { "word" }),
                   [](const juce::var& arguments, Reply reply)
                   {
                       if (arguments.getProperty("word", {}).toString().isEmpty())
                           reply(ToolResult::error("no word"));
                       else
                           reply(ToolResult::data(arguments));
                   },
                   true });
    }
};

class AutomationTests final : public juce::UnitTest
{
public:
    AutomationTests() : juce::UnitTest("Automation (MCP)", "Automation") {}

    void runTest() override
    {
        beginTest("initialize agrees on a protocol version and names the server");
        {
            EchoProtocol protocol;
            const auto reply = protocol.handle(parse(R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"t","version":"1"}}})"), runHere);
            expectEquals(reply["id"].toString(), juce::String("1"));
            expectEquals(reply["result"]["protocolVersion"].toString(), juce::String("2025-06-18"));
            expectEquals(reply["result"]["serverInfo"]["name"].toString(), juce::String("test"));
            expect(reply["result"]["capabilities"]["tools"].isObject());
            expect(protocol.sessionId().isNotEmpty());
            const auto unknownVersion = protocol.handle(parse(R"({"jsonrpc":"2.0","id":"a","method":"initialize","params":{"protocolVersion":"1999-01-01"}})"), runHere);
            expectEquals(unknownVersion["result"]["protocolVersion"].toString(), McpProtocol::protocolVersions()[0], "the newest it knows");
        }

        beginTest("Notifications get no reply, unknown methods an error");
        {
            EchoProtocol protocol;
            expect(protocol.handle(parse(R"({"jsonrpc":"2.0","method":"notifications/initialized"})"), runHere).isVoid());
            const auto unknown = protocol.handle(parse(R"({"jsonrpc":"2.0","id":7,"method":"nothing/here"})"), runHere);
            expectEquals(static_cast<int>(unknown["error"]["code"]), McpProtocol::methodNotFound);
            const auto notRpc = protocol.handle(parse(R"({"id":7,"method":"ping"})"), runHere);
            expectEquals(static_cast<int>(notRpc["error"]["code"]), McpProtocol::invalidRequest);
            const auto ping = protocol.handle(parse(R"({"jsonrpc":"2.0","id":8,"method":"ping"})"), runHere);
            expect(ping["result"].isObject());
        }

        beginTest("tools/list describes each tool with its schema and hints");
        {
            EchoProtocol protocol;
            const auto reply = protocol.handle(parse(R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})"), runHere);
            const auto* tools = reply["result"]["tools"].getArray();
            expect(tools != nullptr && tools->size() == 1);
            const auto& echo = tools->getReference(0);
            expectEquals(echo["name"].toString(), juce::String("echo"));
            expectEquals(echo["inputSchema"]["type"].toString(), juce::String("object"));
            expectEquals(echo["inputSchema"]["required"][0].toString(), juce::String("word"));
            expect(static_cast<bool>(echo["annotations"]["readOnlyHint"]));
        }

        beginTest("tools/call returns content and structured data, tool errors as isError");
        {
            EchoProtocol protocol;
            const auto ok = protocol.handle(parse(R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"echo","arguments":{"word":"Amp"}}})"), runHere);
            expect(! static_cast<bool>(ok["result"]["isError"]));
            expectEquals(ok["result"]["structuredContent"]["word"].toString(), juce::String("Amp"));
            expectEquals(ok["result"]["content"][0]["type"].toString(), juce::String("text"));
            expectEquals(parse(ok["result"]["content"][0]["text"].toString())["word"].toString(), juce::String("Amp"));
            const auto failed = protocol.handle(parse(R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"echo","arguments":{}}})"), runHere);
            expect(static_cast<bool>(failed["result"]["isError"]));
            const auto unknown = protocol.handle(parse(R"({"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"nope"}})"), runHere);
            expectEquals(static_cast<int>(unknown["error"]["code"]), McpProtocol::invalidParams);
            const auto batch = protocol.handle(parse(R"([{"jsonrpc":"2.0","id":6,"method":"ping"},{"jsonrpc":"2.0","method":"notifications/initialized"}])"), runHere);
            expect(batch.isArray() && batch.size() == 1);
        }

        beginTest("Images go as base64 blocks");
        {
            juce::MemoryBlock bytes("PNG!", 4);
            auto result = ToolResult::data(juce::var(new juce::DynamicObject()));
            result.withImage(bytes, "image/png");
            const auto value = result.toVar();
            expectEquals(value["content"][1]["type"].toString(), juce::String("image"));
            expectEquals(value["content"][1]["data"].toString(), juce::Base64::toBase64("PNG!", 4));
        }

        beginTest("HTTP: POST answers, notifications get 202, foreign origins and wrong tokens are refused");
        {
            EchoProtocol protocol;
            McpHttpServer::Options options;
            options.token = "secret";
            options.dispatch = runHere;
            McpHttpServer server(protocol, options);
            McpHttpServer::Request request;
            request.method = "POST";
            request.path = "/mcp";
            request.headers.set("authorization", "Bearer secret");
            request.body = R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26"}})";
            auto response = server.respond(request);
            expectEquals(response.status, 200);
            expectEquals(response.contentType, juce::String("application/json"));
            expect(response.headers["Mcp-Session-Id"].isNotEmpty());
            request.body = R"({"jsonrpc":"2.0","method":"notifications/initialized"})";
            expectEquals(server.respond(request).status, 202);
            request.body = "{broken";
            expectEquals(server.respond(request).status, 400);
            request.headers.set("origin", "https://evil.example");
            expectEquals(server.respond(request).status, 403);
            request.headers.set("origin", "http://localhost:3000");
            request.headers.set("authorization", "Bearer wrong");
            expectEquals(server.respond(request).status, 401);
            request.headers.set("authorization", "Bearer secret");
            request.method = "GET";
            expectEquals(server.respond(request).status, 405);
            request.path = "/elsewhere";
            expectEquals(server.respond(request).status, 404);
        }

        beginTest("HTTP over a socket: a tool call and keep-alive");
        {
            EchoProtocol protocol;
            McpHttpServer::Options options;
            options.dispatch = runHere;
            McpHttpServer server(protocol, options);
            expect(server.start());
            expect(server.port() > 0);
            juce::StreamingSocket client;
            expect(client.connect("127.0.0.1", server.port(), 3000));
            const auto send = [&client](const juce::String& body)
            {
                const auto bytes = body.toUTF8();
                const auto length = static_cast<int>(std::strlen(bytes.getAddress()));
                const auto request = "POST /mcp HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/json\r\nAccept: application/json, text/event-stream\r\n"
                                     "Content-Length: " + juce::String(length) + "\r\n\r\n" + body;
                client.write(request.toRawUTF8(), static_cast<int>(std::strlen(request.toRawUTF8())));
                // Read headers, then exactly Content-Length bytes.
                juce::MemoryBlock received;
                char chunk[4096];
                for (int attempt = 0; attempt < 100; ++attempt)
                {
                    if (client.waitUntilReady(true, 100) <= 0)
                        continue;
                    const auto read = client.read(chunk, sizeof(chunk), false);
                    if (read <= 0)
                        break;
                    received.append(chunk, static_cast<size_t>(read));
                    const auto text = juce::String::fromUTF8(static_cast<const char*>(received.getData()), static_cast<int>(received.getSize()));
                    const auto split = text.indexOf("\r\n\r\n");
                    if (split < 0)
                        continue;
                    const auto lengthLine = text.substring(0, split).fromFirstOccurrenceOf("Content-Length:", false, true).upToFirstOccurrenceOf("\r\n", false, false);
                    const auto bodyText = text.substring(split + 4);
                    if (static_cast<int>(bodyText.getNumBytesAsUTF8()) >= lengthLine.trim().getIntValue())
                        return text;
                }
                return juce::String::fromUTF8(static_cast<const char*>(received.getData()), static_cast<int>(received.getSize()));
            };
            const auto first = send(juce::String::fromUTF8(R"({"jsonrpc":"2.0","id":11,"method":"tools/call","params":{"name":"echo","arguments":{"word":"K)" "\xc3\xbc" R"(hl"}}})"));
            expect(first.startsWith("HTTP/1.1 200"), first.substring(0, 80));
            const auto body = parse(first.fromFirstOccurrenceOf("\r\n\r\n", false, false));
            expectEquals(body["result"]["structuredContent"]["word"].toString(), juce::String::fromUTF8("K\xc3\xbchl"), "UTF-8 both ways");
            const auto second = send(R"({"jsonrpc":"2.0","id":12,"method":"ping"})");
            expect(second.startsWith("HTTP/1.1 200"), "the same connection answers again");

            // A reply much larger than the socket's send buffer, read only after a pause: the
            // server must wait for room rather than cut it off (a screenshot on macOS did).
            const auto word = juce::String::repeatedString("abcdefgh", 1 << 20);
            const auto big = R"({"jsonrpc":"2.0","id":13,"method":"tools/call","params":{"name":"echo","arguments":{"word":")" + word + "\"}}}";
            const auto request = "POST /mcp HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/json\r\nAccept: application/json\r\n"
                                 "Content-Length: " + juce::String(big.length()) + "\r\n\r\n" + big;
            for (int sent = 0; sent < request.length();)
            {
                const auto written = client.write(request.toRawUTF8() + sent, request.length() - sent);
                if (written <= 0)
                    break;
                sent += written;
            }
            juce::Thread::sleep(600);
            juce::MemoryOutputStream received;
            juce::int64 expected = -1;
            char chunk[65536];
            for (const auto until = juce::Time::getMillisecondCounter() + 20000u; juce::Time::getMillisecondCounter() < until;)
            {
                if (expected >= 0 && static_cast<juce::int64>(received.getDataSize()) >= expected)
                    break;
                if (client.waitUntilReady(true, 200) <= 0)
                    continue;
                const auto read = client.read(chunk, sizeof(chunk), false);
                if (read <= 0)
                    break;
                received.write(chunk, static_cast<size_t>(read));
                if (expected < 0)
                {
                    const auto head = juce::String::fromUTF8(static_cast<const char*>(received.getData()), static_cast<int>(juce::jmin<size_t>(received.getDataSize(), 4096)));
                    if (const auto split = head.indexOf("\r\n\r\n"); split >= 0)
                        expected = split + 4 + head.substring(0, split).fromFirstOccurrenceOf("Content-Length:", false, true).upToFirstOccurrenceOf("\r\n", false, false).trim().getLargeIntValue();
                }
            }
            expect(expected > 2 * word.length(), "the reply carries the word twice");
            expectEquals(static_cast<juce::int64>(received.getDataSize()), expected, "the whole reply arrives");
            client.close();
            server.stop();
        }

        beginTest("Key syntax");
        {
            juce::String error;
            const auto save = ui::parseKey("mod+s", error);
            expect(save.has_value());
            expect(save->getModifiers().isCommandDown());
            expectEquals(save->getKeyCode(), static_cast<int>('S'));
            const auto space = ui::parseKey("space", error);
            expect(space.has_value() && space->getKeyCode() == juce::KeyPress::spaceKey);
            const auto redo = ui::parseKey("shift+ctrl+z", error);
            expect(redo.has_value() && redo->getModifiers().isShiftDown() && redo->getModifiers().isCtrlDown());
            const auto plus = ui::parseKey("mod++", error);
            expect(plus.has_value() && plus->getKeyCode() == '+' && plus->getModifiers().isCommandDown());
            const auto function = ui::parseKey("F5", error);
            expect(function.has_value() && function->getKeyCode() == juce::KeyPress::F5Key);
            expect(! ui::parseKey("hyper+s", error).has_value());
            expect(error.contains("hyper"));
            expect(! ui::parseKey("nokey", error).has_value());
        }

        // Real windows (pointer, keys, menus, dialogs) are checked end to end on every system by
        // tools/mcp/e2e.py: a second GUI start-up in this process is not reliable under X11.
        beginTest("Controls described without a window: text, value, type, interactive");
        {
            const juce::ScopedJuceInitialiser_GUI gui;
            juce::TextButton button { juce::String::fromUTF8("\xc3\x9c" "bernehmen") };
            juce::Slider knob;
            knob.setRange(0.0, 10.0);
            knob.setValue(4.0, juce::dontSendNotification);
            juce::ComboBox box;
            box.addItem("Clean", 1);
            box.addItem("Crunch", 2);
            box.setSelectedId(2, juce::dontSendNotification);
            juce::Label label({}, "Tempo");
            juce::Component plain;
            plain.setName(juce::String::fromUTF8("Fl\xc3\xa4" "che"));
            expectEquals(ui::textOf(button), juce::String::fromUTF8("\xc3\x9c" "bernehmen"));
            expectEquals(ui::textOf(box), juce::String("Crunch"));
            expectEquals(ui::textOf(label), juce::String("Tempo"));
            expectEquals(ui::textOf(plain), juce::String::fromUTF8("Fl\xc3\xa4" "che"));
            expectEquals(static_cast<double>(ui::valueOf(knob)), 4.0);
            expectEquals(ui::valueOf(box).toString(), juce::String("Crunch"));
            expect(! static_cast<bool>(ui::valueOf(button)));
            expect(ui::isInteractive(button) && ui::isInteractive(knob) && ui::isInteractive(box));
            expect(! ui::isInteractive(plain));
            expectEquals(ui::typeName(knob), juce::String("juce::Slider"));
            expect(ui::pathOf(knob).isEmpty(), "not on a window: no path");
            const auto picture = ui::snapshotArea({}, 1.0f);
            expect(! picture.isValid(), "an empty area has no picture");
            label.setSize(80, 20);
            expect(ui::encode(label.createComponentSnapshot(label.getLocalBounds()), false).getSize() > 50);
        }

        beginTest("Handbook: sections with ids and outline, search, a section in full");
        {
            const auto markdown = juce::String::fromUTF8(
                "# Arrangement\n\nIntro.\n\n"
                "## Aufnehmen <!-- id: aufnehmen -->\nEine Spur scharf schalten und aufnehmen.\n\n"
                "### Loop-Aufnahme mit Takes <!-- id: loop-takes -->\nJeder Durchlauf wird ein Take.\n"
                "```\n# kein Kapitel\n```\n"
                "## Spuren einfrieren (Freeze) <!-- id: freeze -->\nEine eingefrorene Spur spart Rechenzeit; "
                "sie friert Effekte als Audio ein.\n\n"
                "## Export\nMix und Stems als WAV oder FLAC. Auch Loop-Bereiche.\n");
            const auto sections = help::parse(markdown);
            expectEquals(static_cast<int>(sections.size()), 5, "a heading in a code fence is no section");
            expectEquals(sections[1].id, juce::String("aufnehmen"));
            expectEquals(sections[1].heading, juce::String("Aufnehmen"));
            expectEquals(sections[2].level, 3);
            expectEquals(sections[2].path.joinIntoString(" > "), juce::String("Arrangement > Aufnehmen"));
            expect(sections[2].body.contains("# kein Kapitel"));
            expect(! sections[3].heading.contains("<!--"));
            expect(sections[4].id.isEmpty());

            bool all = false;
            auto hits = help::search(sections, "Einfrieren", 5, &all);
            expect(all && ! hits.empty());
            expectEquals(sections[static_cast<size_t>(hits.front().section)].id, juce::String("freeze"), "inflections meet: einfrieren, eingefrorene");
            expect(hits.front().snippet.containsIgnoreCase("einfrieren") || hits.front().snippet.containsIgnoreCase("friert"));

            hits = help::search(sections, "loop takes", 5, &all);
            expect(all);
            expectEquals(sections[static_cast<size_t>(hits.front().section)].id, juce::String("loop-takes"), "words in the heading count more");
            hits = help::search(sections, "stems drumcomputer", 5, &all);
            expect(! all && hits.size() == 1, "no section has both: those with some");
            expect(help::search(sections, "  ", 5).empty());
            expect(help::search(sections, "xyzzy", 5).empty());

            expectEquals(help::find(sections, "freeze"), 3);
            expectEquals(help::find(sections, "EXPORT"), 4);
            expectEquals(help::find(sections, "## Aufnehmen"), 1);
            expectEquals(help::find(sections, "einfrieren"), 3, "part of a heading");
            expectEquals(help::find(sections, "gibt es nicht"), -1);
            const auto text = help::fullText(sections, 1);
            expect(text.startsWith("## Aufnehmen") && text.contains("### Loop-Aufnahme mit Takes"), "with its subsections");
            expect(! text.contains("Freeze") && ! text.contains("<!--"), "up to the next section of its level, ids removed");
            expect(help::fullText(sections, 9).isEmpty());
        }
    }
};

AutomationTests automationTests;
} // namespace

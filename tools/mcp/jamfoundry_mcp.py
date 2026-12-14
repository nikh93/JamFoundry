#!/usr/bin/env python3
"""JamFoundry's MCP interface from outside (Python standard library only).

The app serves MCP itself over HTTP on 127.0.0.1 when started with --mcp
(docs/Automation.md). This module:

* finds and launches the app with its own profile and simulated audio (Launcher),
* talks to it (Client: initialize, tools/call, convenience methods),
* bridges stdio to the app's HTTP endpoint for MCP clients that only start
  stdio servers:  python3 tools/mcp/jamfoundry_mcp.py stdio [--app PATH | --url URL]

Used by tools/mcp/e2e.py for the end-to-end tests.
"""

from __future__ import annotations

import argparse
import base64
import json
import os
import platform
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
PROTOCOL_VERSION = "2025-06-18"


class McpError(RuntimeError):
    """A JSON-RPC error, or a tool result with isError."""


def default_app() -> Path | None:
    """The app as built in this checkout (tools/win/build.cmd, tools/mac/build.sh, CMake on Linux)."""
    system = platform.system()
    candidates = []
    for config in ("RelWithDebInfo", "Release", "Debug"):
        base = REPO / "build" / "JamFoundry_artefacts" / config
        if system == "Windows":
            candidates.append(base / "JamFoundry.exe")
        elif system == "Darwin":
            candidates.append(base / "JamFoundry.app" / "Contents" / "MacOS" / "JamFoundry")
        else:
            candidates.append(base / "JamFoundry")
    if system == "Darwin":
        candidates.append(REPO / "dist" / "JamFoundry.app" / "Contents" / "MacOS" / "JamFoundry")
    for candidate in candidates:
        if candidate.exists():
            return candidate
    return None


class Client:
    """A minimal MCP client over Streamable HTTP (JSON replies)."""

    def __init__(self, url: str, token: str | None = None, timeout: float = 120.0):
        self.url = url
        self.token = token
        self.timeout = timeout
        self.session: str | None = None
        self.next_id = 1
        self.server_info: dict = {}

    def post(self, message, timeout: float | None = None):
        body = json.dumps(message).encode("utf-8")
        request = urllib.request.Request(self.url, data=body, method="POST")
        request.add_header("Content-Type", "application/json")
        request.add_header("Accept", "application/json, text/event-stream")
        request.add_header("MCP-Protocol-Version", PROTOCOL_VERSION)
        if self.session:
            request.add_header("Mcp-Session-Id", self.session)
        if self.token:
            request.add_header("Authorization", "Bearer " + self.token)
        with urllib.request.urlopen(request, timeout=timeout or self.timeout) as response:
            session = response.headers.get("Mcp-Session-Id")
            if session:
                self.session = session
            text = response.read().decode("utf-8")
            return json.loads(text) if text else None

    def request(self, method: str, params: dict | None = None, timeout: float | None = None):
        message = {"jsonrpc": "2.0", "id": self.next_id, "method": method}
        self.next_id += 1
        if params is not None:
            message["params"] = params
        reply = self.post(message, timeout)
        if "error" in reply:
            raise McpError(f"{method}: {reply['error'].get('message')}")
        return reply["result"]

    def initialize(self):
        result = self.request("initialize", {"protocolVersion": PROTOCOL_VERSION, "capabilities": {},
                                             "clientInfo": {"name": "jamfoundry-e2e", "version": "1"}})
        self.server_info = result.get("serverInfo", {})
        self.post({"jsonrpc": "2.0", "method": "notifications/initialized"})
        return result

    def tools(self) -> list[dict]:
        return self.request("tools/list")["tools"]

    def call_raw(self, name: str, arguments: dict | None = None, timeout: float | None = None) -> dict:
        wait = (arguments or {}).get("timeout_ms", 0) / 1000.0
        return self.request("tools/call", {"name": name, "arguments": arguments or {}}, timeout=(timeout or self.timeout) + wait)

    def call(self, name: str, arguments: dict | None = None, timeout: float | None = None):
        """The tool's data (structuredContent or parsed text); raises McpError on isError."""
        result = self.call_raw(name, arguments, timeout)
        texts = [block.get("text", "") for block in result.get("content", []) if block.get("type") == "text"]
        if result.get("isError"):
            raise McpError(f"{name}: {' '.join(texts)}")
        if "structuredContent" in result:
            return result["structuredContent"]
        if texts:
            try:
                return json.loads(texts[0])
            except ValueError:
                return texts[0]
        return None

    def screenshot(self, path: Path, **arguments) -> Path:
        """Writes the picture the app returns to path."""
        result = self.call_raw("screenshot", arguments)
        if result.get("isError"):
            raise McpError("screenshot: " + " ".join(b.get("text", "") for b in result.get("content", [])))
        for block in result.get("content", []):
            if block.get("type") == "image":
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(base64.b64decode(block["data"]))
                return path
        raise McpError("screenshot: no image")


class Launcher:
    """Starts the app with --mcp, its own profile and simulated audio; quits it at the end."""

    def __init__(self, app: Path, workdir: Path, profile: Path | None = None, simulated_audio: bool = True,
                 extra_args: list[str] | None = None, token: str | None = None, log: Path | None = None):
        self.app = Path(app)
        self.workdir = Path(workdir)
        self.profile = Path(profile) if profile else Path(tempfile.mkdtemp(prefix="jamfoundry-profile-"))
        self.simulated_audio = simulated_audio
        self.extra_args = extra_args or []
        self.token = token
        self.log = log
        self.process: subprocess.Popen | None = None
        self.port_file = self.profile / "mcp-port.json"
        self.client: Client | None = None

    def start(self, timeout: float = 90.0) -> Client:
        self.profile.mkdir(parents=True, exist_ok=True)
        if self.port_file.exists():
            self.port_file.unlink()
        args = [str(self.app), "--mcp", f"--mcp-port-file={self.port_file}", f"--profile={self.profile}"]
        if self.simulated_audio:
            args.append("--simulated-audio")
        if self.token:
            args.append(f"--mcp-token={self.token}")
        args += self.extra_args
        output = open(self.log, "wb") if self.log else subprocess.DEVNULL
        self.process = subprocess.Popen(args, cwd=self.workdir, stdout=output, stderr=subprocess.STDOUT)
        deadline = time.time() + timeout
        while time.time() < deadline:
            if self.process.poll() is not None:
                raise RuntimeError(f"The app ended early with exit code {self.process.returncode}")
            if self.port_file.exists():
                try:
                    url = json.loads(self.port_file.read_text())["url"]
                    break
                except (ValueError, KeyError):
                    pass
            time.sleep(0.25)
        else:
            self.stop()
            raise RuntimeError("The app did not open its MCP port in time")
        self.client = Client(url, self.token)
        self.client.initialize()
        return self.client

    def stop(self, timeout: float = 30.0) -> int | None:
        if self.process is None:
            return None
        if self.process.poll() is None and self.client is not None:
            try:
                self.client.call("quit")
            except (McpError, OSError, urllib.error.URLError):
                pass
            try:
                self.process.wait(timeout=timeout)
            except subprocess.TimeoutExpired:
                pass
        if self.process.poll() is None:
            self.process.kill()
            self.process.wait(timeout=10)
        return self.process.returncode


def bridge_stdio(client_url: str | None, app: Path | None, token: str | None) -> int:
    """MCP over stdio for clients that only start stdio servers: each JSON-RPC line on stdin
    goes to the app's HTTP endpoint, each reply back as one line on stdout."""
    launcher = None
    if client_url is None:
        app = app or default_app()
        if app is None:
            print("No JamFoundry build found: pass --app or --url.", file=sys.stderr)
            return 1
        profile = os.environ.get("JAMFOUNDRY_PROFILE")
        launcher = Launcher(app, REPO, profile=Path(profile) if profile else None,
                            simulated_audio=os.environ.get("JAMFOUNDRY_REAL_AUDIO") != "1", token=token)
        launcher.start()
        client = launcher.client
    else:
        client = Client(client_url, token)
    try:
        for line in sys.stdin:
            line = line.strip()
            if not line:
                continue
            try:
                message = json.loads(line)
            except ValueError:
                print(json.dumps({"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": "Parse error"}}), flush=True)
                continue
            try:
                reply = client.post(message, timeout=900)
            except urllib.error.HTTPError as problem:
                reply = json.loads(problem.read().decode("utf-8") or "null")
            except (OSError, urllib.error.URLError) as problem:
                reply = {"jsonrpc": "2.0", "id": message.get("id") if isinstance(message, dict) else None,
                         "error": {"code": -32603, "message": f"JamFoundry unreachable: {problem}"}}
            if reply is not None:
                print(json.dumps(reply, ensure_ascii=False), flush=True)
    finally:
        if launcher is not None:
            launcher.stop()
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    stdio = sub.add_parser("stdio", help="Bridge stdio to the app (launching it unless --url is given).")
    stdio.add_argument("--app", type=Path, help="The JamFoundry executable (default: the build in this checkout).")
    stdio.add_argument("--url", help="An app already running with --mcp (its URL).")
    stdio.add_argument("--token", help="Bearer token (--mcp-token of the app).")
    call = sub.add_parser("call", help="Call one tool of a running app and print the result.")
    call.add_argument("--url", required=True)
    call.add_argument("--token")
    call.add_argument("tool")
    call.add_argument("arguments", nargs="?", default="{}", help="JSON object")
    arguments = parser.parse_args()
    if arguments.command == "stdio":
        return bridge_stdio(arguments.url, arguments.app, arguments.token)
    client = Client(arguments.url, arguments.token)
    client.initialize()
    result = client.call_raw(arguments.tool, json.loads(arguments.arguments))
    for block in result.get("content", []):
        if block.get("type") == "image":
            block["data"] = f"<{len(block['data'])} base64 characters>"
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 1 if result.get("isError") else 0


if __name__ == "__main__":
    sys.exit(main())

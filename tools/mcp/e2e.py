#!/usr/bin/env python3
"""End-to-end tests of JamFoundry through its MCP interface (docs/Automation.md).

Every scenario (tests/e2e/*.e2e.json) gets a fresh app: started with --mcp, its own
profile and simulated audio, operated step by step through the same tools an agent
uses, then quit. A report (report.json), screenshots and, for failures, the app's log
land in the output folder. Exit code 1 if a scenario fails.

    python3 tools/mcp/e2e.py [--app PATH] [--out build/e2e] [--filter NAME] [scenario files …]

Linux without a desktop: run it under xvfb-run. Standard library only.

Scenario format (JSON):
    {"name": "…", "description": "…", "platforms": ["linux", "macos", "windows"],
     "steps": [ STEP, … ]}
STEP is one of
    {"tool": "click", "args": {…}, "expect": {…}, "save": {"var": "path.in.result"},
     "error": true | "text the error contains", "note": "…"}
    {"screenshot": "name"}                  picture of the main window (all windows: "window": "all")
    {"make_wav": "${tmp}/tone.wav", "seconds": 2, "frequency": 220}
    {"expect_file": "${tmp}/mix.wav", "min_bytes": 1000}
    {"sleep_ms": 200}
"expect" maps a dotted path of the tool's data ("tracks.0.name", "value") to a value,
or to an operator object: {"gt": n}, {"ge": n}, {"lt": n}, {"le": n}, {"ne": v},
{"contains": text}, {"len": n}, {"exists": bool}, {"approx": n, "tolerance": t}.
Strings may use ${tmp} (a scratch folder of the scenario), ${repo}, ${resources},
${platform} and ${var} for values saved by earlier steps.
"""

from __future__ import annotations

import argparse
import json
import math
import os
import platform as platform_module
import re
import shutil
import struct
import sys
import time
import traceback
import wave
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from jamfoundry_mcp import REPO, Client, Launcher, McpError, default_app  # noqa: E402

PLATFORM = {"Windows": "windows", "Darwin": "macos"}.get(platform_module.system(), "linux")
GITHUB = os.environ.get("GITHUB_ACTIONS") == "true"


class StepFailed(AssertionError):
    pass


def substitute(value, variables: dict):
    if isinstance(value, str):
        whole = re.fullmatch(r"\$\{(\w+)\}", value)
        if whole and whole.group(1) in variables and not isinstance(variables[whole.group(1)], str):
            return variables[whole.group(1)]  # a number or object stays what it is
        return re.sub(r"\$\{(\w+)\}", lambda m: str(variables.get(m.group(1), m.group(0))), value)
    if isinstance(value, list):
        return [substitute(entry, variables) for entry in value]
    if isinstance(value, dict):
        return {key: substitute(entry, variables) for key, entry in value.items()}
    return value


def lookup(data, path: str):
    current = data
    for part in path.split(".") if path else []:
        if isinstance(current, list):
            index = int(part)
            if not -len(current) <= index < len(current):
                return _MISSING
            current = current[index]
        elif isinstance(current, dict):
            if part not in current:
                return _MISSING
            current = current[part]
        else:
            return _MISSING
    return current


_MISSING = object()


def check(data, expectations: dict) -> list[str]:
    problems = []
    for path, wanted in expectations.items():
        actual = lookup(data, path)
        shown = "missing" if actual is _MISSING else json.dumps(actual, ensure_ascii=False)
        if isinstance(wanted, dict) and wanted and all(key in OPERATORS for key in wanted):
            for operator, operand in wanted.items():
                if operator == "tolerance":
                    continue
                if not OPERATORS[operator](actual, operand, wanted):
                    problems.append(f"{path}: {shown} is not {operator} {json.dumps(operand, ensure_ascii=False)}")
        elif actual is _MISSING or actual != wanted:
            problems.append(f"{path}: {shown}, expected {json.dumps(wanted, ensure_ascii=False)}")
    return problems


def _number(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool)


OPERATORS = {
    "gt": lambda a, b, _: _number(a) and a > b,
    "ge": lambda a, b, _: _number(a) and a >= b,
    "lt": lambda a, b, _: _number(a) and a < b,
    "le": lambda a, b, _: _number(a) and a <= b,
    "ne": lambda a, b, _: a is not _MISSING and a != b,
    "contains": lambda a, b, _: a is not _MISSING and isinstance(a, (str, list)) and b in a,
    "len": lambda a, b, _: isinstance(a, (str, list, dict)) and len(a) == b,
    "exists": lambda a, b, _: (a is not _MISSING and a is not None) == bool(b),
    "approx": lambda a, b, spec: _number(a) and abs(a - b) <= spec.get("tolerance", 1e-6),
    "tolerance": lambda a, b, _: True,
}


def make_wav(path: Path, seconds: float, frequency: float, rate: int = 48000):
    path.parent.mkdir(parents=True, exist_ok=True)
    frames = int(seconds * rate)
    with wave.open(str(path), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(rate)
        data = bytearray()
        for index in range(frames):
            envelope = min(1.0, index / 480.0, (frames - index) / 480.0)
            data += struct.pack("<h", int(12000 * envelope * math.sin(2 * math.pi * frequency * index / rate)))
        file.writeframes(bytes(data))


def annotate(kind: str, title: str, message: str):
    if GITHUB:
        print(f"::{kind} title={title}::{message.replace(chr(10), ' | ')}")


def run_scenario(app: Path, scenario_file: Path, out: Path, keep_profile: bool) -> dict:
    scenario = json.loads(scenario_file.read_text(encoding="utf-8"))
    name = scenario.get("name") or scenario_file.name.split(".")[0]
    folder = out / name
    if folder.exists():
        shutil.rmtree(folder, ignore_errors=True)
    tmp = folder / "tmp"
    tmp.mkdir(parents=True)
    result = {"scenario": name, "file": str(scenario_file), "platform": PLATFORM, "steps": [], "ok": False}
    platforms = scenario.get("platforms")
    if platforms and PLATFORM not in platforms:
        result.update(ok=True, skipped=f"not on {PLATFORM}")
        return result
    variables = {"tmp": str(tmp), "repo": str(REPO), "resources": str(REPO / "resources"), "platform": PLATFORM}
    launcher = Launcher(app, REPO, profile=folder / "profile", log=folder / "app.log")
    started = time.time()
    client: Client | None = None
    try:
        client = launcher.start()
        for number, raw in enumerate(scenario["steps"], start=1):
            step = substitute(raw, variables)
            entry = {"step": number, **({"note": step["note"]} if "note" in step else {})}
            result["steps"].append(entry)
            begun = time.time()
            if "screenshot" in step:
                picture = folder / f"{number:02d}-{step['screenshot']}.png"
                client.screenshot(picture, **({"window": step["window"]} if "window" in step else {}))
                entry["screenshot"] = picture.name
            elif "make_wav" in step:
                make_wav(Path(step["make_wav"]), float(step.get("seconds", 2.0)), float(step.get("frequency", 220.0)))
                entry["made"] = step["make_wav"]
            elif "expect_file" in step:
                path = Path(step["expect_file"])
                size = path.stat().st_size if path.exists() else -1
                entry["file"] = {"path": str(path), "bytes": size}
                if size < int(step.get("min_bytes", 1)):
                    raise StepFailed(f"step {number}: file {path} has {size} bytes, expected at least {step.get('min_bytes', 1)}")
            elif "sleep_ms" in step:
                time.sleep(step["sleep_ms"] / 1000.0)
            else:
                tool = step["tool"]
                arguments = step.get("args", {})
                entry["tool"] = tool
                entry["args"] = arguments
                raw_result = client.call_raw(tool, arguments)
                texts = " ".join(block.get("text", "") for block in raw_result.get("content", []) if block.get("type") == "text")
                if raw_result.get("isError"):
                    wanted_error = step.get("error")
                    if not wanted_error:
                        raise StepFailed(f"step {number} ({tool}): {texts}")
                    if isinstance(wanted_error, str) and wanted_error not in texts:
                        raise StepFailed(f"step {number} ({tool}): error \"{texts}\" does not contain \"{wanted_error}\"")
                    entry["error"] = texts
                else:
                    if step.get("error"):
                        raise StepFailed(f"step {number} ({tool}): expected an error, got {texts[:300]}")
                    data = raw_result.get("structuredContent")
                    if data is None:
                        try:
                            data = json.loads(texts)
                        except ValueError:
                            data = texts
                    problems = check(data, step.get("expect", {}))
                    if problems:
                        entry["data"] = data
                        raise StepFailed(f"step {number} ({tool}): " + "; ".join(problems))
                    for variable, path in step.get("save", {}).items():
                        value = lookup(data, path)
                        if value is _MISSING:
                            raise StepFailed(f"step {number} ({tool}): nothing at {path} to save as {variable}")
                        variables[variable] = value
            entry["ms"] = round((time.time() - begun) * 1000)
        result["ok"] = True
    except Exception as problem:  # noqa: BLE001 - every failure goes into the report
        result["error"] = str(problem) if isinstance(problem, (StepFailed, McpError)) else traceback.format_exc()
        if client is not None:
            try:
                client.screenshot(folder / "failure.png", window="all")
                result["failure_screenshot"] = "failure.png"
                log = client.call("get_log", {"lines": 80})
                (folder / "failure-log.txt").write_text("\n".join(log.get("lines", [])), encoding="utf-8")
            except Exception:  # noqa: BLE001
                pass
    finally:
        code = launcher.stop()
        result["exit_code"] = code
        result["seconds"] = round(time.time() - started, 1)
        if result["ok"] and code not in (0, None):
            result["ok"] = False
            result["error"] = f"the app ended with exit code {code}"
        if not keep_profile and result["ok"]:
            shutil.rmtree(folder / "profile", ignore_errors=True)
            shutil.rmtree(tmp, ignore_errors=True)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("scenarios", nargs="*", type=Path, help="Scenario files (default: tests/e2e/*.e2e.json).")
    parser.add_argument("--app", type=Path, default=None, help="The JamFoundry executable (default: the build in this checkout).")
    parser.add_argument("--out", type=Path, default=REPO / "build" / "e2e", help="Report, pictures and logs.")
    parser.add_argument("--filter", default="", help="Only scenarios whose name contains this.")
    parser.add_argument("--keep-profile", action="store_true", help="Keep the profiles and scratch folders of passed scenarios.")
    arguments = parser.parse_args()

    arguments.out = arguments.out.resolve()
    app = arguments.app or default_app()
    if app is None or not Path(app).exists():
        print("No JamFoundry executable: build it or pass --app.", file=sys.stderr)
        return 2
    files = arguments.scenarios or sorted((REPO / "tests" / "e2e").glob("*.e2e.json"))
    files = [file for file in files if arguments.filter in file.name]
    if not files:
        print("No scenarios.", file=sys.stderr)
        return 2
    arguments.out.mkdir(parents=True, exist_ok=True)
    results = []
    for file in files:
        print(f"== {file.name}", flush=True)
        outcome = run_scenario(Path(app).resolve(), file, arguments.out, arguments.keep_profile)
        results.append(outcome)
        if outcome.get("skipped"):
            print(f"   skipped: {outcome['skipped']}")
        elif outcome["ok"]:
            print(f"   passed ({len(outcome['steps'])} steps, {outcome['seconds']} s)")
        else:
            print(f"   FAILED: {outcome['error']}")
            annotate("error", f"E2E {outcome['scenario']} ({PLATFORM})", outcome["error"])
    failed = [entry for entry in results if not entry["ok"]]
    report = {"platform": PLATFORM, "app": str(app), "passed": len(results) - len(failed), "failed": len(failed), "scenarios": results}
    (arguments.out / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    summary = f"{report['passed']} of {len(results)} scenarios passed on {PLATFORM}"
    print(summary)
    annotate("notice", f"E2E ({PLATFORM})", summary)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

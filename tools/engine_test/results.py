"""Keeps the results of the seven engine checks and gives the verdict."""

import copy
import json
import os
from datetime import datetime
from pathlib import Path

# In the order of the seven numbered checks in docs/production/art-production-and-steam.md.
CHECKS = {
    "editor_stays_open": "The editor stays open without crashing",
    "busy_scene": "A busy scene runs smoothly",
    "drop": "The city loads smoothly while the camera drops past tall buildings",
    "split_screen": "The same scene runs well enough in split screen",
    "builds": "Linux and Windows versions build and run",
    "steam_deck": "A sample scene runs well enough on a Steam Deck",
    "disk": "Enough space stays free on the drive",
}

BUILD_PARTS = {
    "linux_build": "the Linux version did not build",
    "linux_run": "the Linux version did not run in Ubuntu",
    "windows_build": "the Windows version did not build",
    "windows_run": "the Windows version did not run in Windows",
}

# These checks are recorded in parts, so they can be half done.
PART_RECORDERS = {"builds": "record_build", "drop": "record_drop"}

FIELD_TYPES = {
    "status": str,
    "measured": dict,
    "reasons": list,
    "note": str,
    "recorded": str,
}


def load(path):
    """Read the results file. A missing file gives empty results."""
    try:
        content = json.loads(Path(path).read_text(encoding="utf-8"))
        _check_results(content)
    except FileNotFoundError:
        return {"engine_version": "", "checks": {}}
    except ValueError as error:
        raise ValueError(f"{path} is not a valid results file: {error}") from error
    return content


def save(path, results):
    """Write the results file in one move, so a crash cannot leave half a file."""
    path = Path(path)
    text = json.dumps(results, indent=2, ensure_ascii=False) + "\n"
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    try:
        temporary.write_text(text, encoding="utf-8")
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)


def record(results, check, *, reasons, measured, note="", now):
    """Record a check that is done in one go. Any reason makes it a fail."""
    if check in PART_RECORDERS:
        raise ValueError(f"{check} is recorded in parts: use {PART_RECORDERS[check]}")
    if check not in CHECKS:
        raise ValueError(f"unknown check: {check}")
    status = "fail" if reasons else "pass"
    return _with_record(results, check, status, measured, reasons, note, now)


def record_build(results, part, ok, *, note="", now):
    """Record one of the four build parts. An empty note keeps the earlier one."""
    if part not in BUILD_PARTS:
        raise ValueError(f"unknown build part: {part} (use {', '.join(BUILD_PARTS)})")
    old = results["checks"].get("builds", {})
    measured = {**old.get("measured", {}), part: bool(ok)}
    reasons = [
        f"{name}: {problem}"
        for name, problem in BUILD_PARTS.items()
        if measured.get(name) is False
    ]
    status = _status_of_parts(reasons, complete=len(measured) == len(BUILD_PARTS))
    note = note or old.get("note", "")
    return _with_record(results, "builds", status, measured, reasons, note, now)


def record_drop(
    results, *, now, reasons=None, measured=None, looked_smooth=None, note=""
):
    """Record the drop's frame times, a person's judgement of it, or both.

    Buildings that pop in late do not show in frame times, so both are needed.
    An empty note keeps the earlier one.
    """
    if measured is not None and reasons is None:
        raise ValueError("a drop recording needs reasons (an empty list if it was good)")
    if reasons is None and looked_smooth is None:
        raise ValueError("give the drop recording, whether it looked smooth, or both")
    old = results["checks"].get("drop", {})
    halves = dict(old.get("measured", {}))
    if reasons is not None:
        halves["recording"] = {**(measured or {}), "reasons": list(reasons)}
    if looked_smooth is not None:
        halves["looked_smooth"] = bool(looked_smooth)

    all_reasons = list(halves.get("recording", {}).get("reasons", []))
    if halves.get("looked_smooth") is False:
        all_reasons.append("It did not look smooth to the person watching.")
    status = _status_of_parts(all_reasons, complete=len(halves) == 2)
    note = note or old.get("note", "")
    return _with_record(results, "drop", status, halves, all_reasons, note, now)


def verdict(results):
    """Return "fail" if any check failed, "pass" if all passed, else "incomplete"."""
    statuses = [_status(results, check) for check in CHECKS]
    if "fail" in statuses:
        return "fail"
    if all(status == "pass" for status in statuses):
        return "pass"
    return "incomplete"


def report(results):
    """Return the results as Markdown, ending with what to do next."""
    lines = [
        "# Unreal engine test",
        "",
        f"Engine version: {_one_line(results['engine_version']) or 'not recorded'}",
        "",
        "| Check | Result | Measurements | Reasons or note |",
        "|---|---|---|---|",
    ]
    for check, description in CHECKS.items():
        entry = results["checks"].get(check, {})
        remarks = [*entry.get("reasons", []), entry.get("note", "")]
        cells = [
            description,
            _status(results, check),
            _measurements(entry.get("measured", {})),
            " ".join(remark for remark in remarks if remark),
        ]
        lines.append("| " + " | ".join(_cell(cell) for cell in cells) + " |")
    lines += ["", _conclusion(results)]
    return "\n".join(lines) + "\n"


def _with_record(results, check, status, measured, reasons, note, now):
    new = copy.deepcopy(results)
    new["checks"][check] = {
        "status": status,
        "measured": copy.deepcopy(measured),
        "reasons": list(reasons),
        "note": note,
        "recorded": now.isoformat(),
    }
    return new


def _status_of_parts(reasons, *, complete):
    if reasons:
        return "fail"
    return "pass" if complete else "incomplete"


def _status(results, check):
    return results["checks"].get(check, {}).get("status", "not run")


def _conclusion(results):
    outcome = verdict(results)
    if outcome == "pass":
        return "Unreal passes, so lock this version."
    if outcome == "fail":
        return "Unreal failed, and the plan says to use Godot 4."
    to_do = [
        description
        for check, description in CHECKS.items()
        if _status(results, check) != "pass"
    ]
    return f"Checks still to do: {'; '.join(to_do)}."


def _measurements(measured):
    """List measurements as text. The drop recording's are shown like any others."""
    shown = dict(measured)
    recording = dict(shown.pop("recording", None) or {})
    recording.pop("reasons", None)  # These have their own column.
    words = {True: "yes", False: "no"}
    return ", ".join(
        f"{name}: {words[value] if isinstance(value, bool) else value}"
        for name, value in {**recording, **shown}.items()
    )


def _one_line(text):
    return " ".join(text.splitlines())


def _cell(text):
    return _one_line(text).replace("|", r"\|")


def _check_results(content):
    """Raise ValueError if the content of a results file is malformed."""
    _require(isinstance(content, dict), "it must hold a JSON object")
    _require(
        isinstance(content.get("engine_version"), str), "engine_version must be text"
    )
    _require(isinstance(content.get("checks"), dict), "checks must be an object")
    for check, entry in content["checks"].items():
        _require(check in CHECKS, f"unknown check: {check}")
        _check_entry(check, entry)


def _check_entry(check, entry):
    _require(isinstance(entry, dict), f"{check} must be an object")
    for field, wanted in FIELD_TYPES.items():
        _require(
            isinstance(entry.get(field), wanted),
            f"{field} of {check} is missing or of the wrong kind",
        )
    allowed = ["pass", "fail"] + (["incomplete"] if check in PART_RECORDERS else [])
    _require(
        entry["status"] in allowed, f"unknown status of {check}: {entry['status']}"
    )
    _require(_is_text_list(entry["reasons"]), f"reasons of {check} must be text")
    datetime.fromisoformat(entry["recorded"])

    # Later parts are added to these measurements, so their shape matters.
    for name, value in entry["measured"].items():
        if check == "builds":
            good = name in BUILD_PARTS and isinstance(value, bool)
        elif check == "drop" and name == "recording":
            good = isinstance(value, dict) and _is_text_list(value.get("reasons"))
        elif check == "drop":
            good = name == "looked_smooth" and isinstance(value, bool)
        else:
            good = True
        _require(good, f"{name} is not a valid measurement of {check}")


def _is_text_list(value):
    return isinstance(value, list) and all(isinstance(item, str) for item in value)


def _require(condition, message):
    if not condition:
        raise ValueError(message)

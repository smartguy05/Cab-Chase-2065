"""Command line for the engine test, build step 2.0. README.md explains each check."""

import argparse
import csv
import json
import math
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
if __name__ == "__main__":
    sys.path.insert(0, str(HERE.parent))  # So that it runs from any folder.

from engine_test import frames, results, watch

FRAME_CHECKS = ["busy_scene", "drop", "split_screen", "steam_deck"]
MEASURE_AGAIN = "Measured before the engine version was set, so measure again."


class Parser(argparse.ArgumentParser):
    def error(self, message):
        """Give one line, like all other bad input, instead of the full usage."""
        raise ValueError(f"{message} (--help shows how to use it)")


def build_parser():
    parser = Parser(prog="run.py", description="Unreal engine test, build step 2.0.")
    parser.add_argument("--results", type=Path, default=HERE / "results.json")
    parser.add_argument("--limits", type=Path, default=HERE / "limits.json")
    commands = parser.add_subparsers(metavar="COMMAND", required=True)

    def add(name, action, description):
        command = commands.add_parser(name, help=description, description=description)
        command.set_defaults(action=action)
        return command

    command = add("engine", set_engine, "store the engine version")
    command.add_argument("version", metavar="VERSION")

    command = add("editor", check_editor, "check 1: watch the open editor")
    command.add_argument("--pid", type=int, required=True)

    command = add("frames", check_frames, "checks 2, 3, 4 and 6: judge a recording")
    command.add_argument("check", metavar="CHECK", choices=FRAME_CHECKS)
    command.add_argument("file", metavar="FILE", type=Path)
    command.add_argument("--note", default="")

    command = add("looked-smooth", check_looked_smooth, "check 3: what you saw")
    command.add_argument("answer", choices=["yes", "no"])
    command.add_argument("--note", default="")

    command = add("build", check_build, "check 5: record one part")
    command.add_argument("part", metavar="PART", choices=list(results.BUILD_PARTS))
    command.add_argument("answer", choices=["yes", "no"])
    command.add_argument("--note", default="")

    command = add("disk", check_disk, "check 7: measure the free space")
    command.add_argument("path", metavar="PATH", type=Path)

    add("report", show_report, "print the results and the verdict")
    return parser


def set_engine(args, now):
    version = args.version.strip()
    if not version:
        raise ValueError("The engine version is blank")
    current = results.load(args.results)
    old = current["engine_version"]
    if old and old != version and current["checks"]:
        raise ValueError(
            f"{args.results} already holds results for version {old}, and results "
            f"from two versions must not be mixed. For {version}, give another file "
            "with --results, or move the old one away"
        )
    checks = dict(current["checks"])
    # Installing the engine uses space, so an earlier disk result no longer holds.
    dropped = None if old else checks.pop("disk", None)
    results.save(args.results, {"engine_version": version, "checks": checks})
    print(f"Engine version: {version}")
    if dropped:
        print("The free space was measured before this, so that result was removed. "
              "With the engine installed, run disk again.")
    return 0


def check_editor(args, now):
    version = _load_with_engine(args)["engine_version"]
    minutes = _limit(args, "editor_stays_open", "minutes")["minutes"]
    if not watch.process_alive(args.pid):
        raise ValueError(f"There is no running process {args.pid}")
    print(f"Watching process {args.pid} for {minutes:g} minutes. "
          "Ctrl+C stops without recording.", flush=True)
    try:
        outcome = watch.watch(args.pid, minutes)
    except KeyboardInterrupt:
        raise ValueError("Stopped early. Nothing was recorded") from None

    # Other checks may have been recorded during the watch, so load again.
    current = _load_with_engine(args)
    if current["engine_version"] != version:
        raise ValueError("The engine version changed during the watch, "
                         "so nothing was recorded")
    new = results.record(
        current, "editor_stays_open",
        reasons=[] if outcome["stayed_open"] else [outcome["reason"]],
        measured=_rounded({key: outcome[key] for key in ("minutes", "peak_memory_mb")}),
        now=_time(now),
    )
    return _save_and_show(args, new, "editor_stays_open")


def check_frames(args, now):
    current = _load_with_engine(args)
    limit = _limit(args, args.check)
    try:
        summary = frames.summarise(frames.read_frames(args.file))
    except csv.Error as error:
        raise ValueError(f"{args.file}: cannot be read as CSV: {error}") from None
    found = {
        "reasons": frames.judge(summary, limit),
        "measured": _rounded(summary),
        "note": args.note,
        "now": _time(now),
    }
    if args.check == "drop":
        new = results.record_drop(current, **found)
    else:
        new = results.record(current, args.check, **found)
    return _save_and_show(args, new, args.check)


def check_looked_smooth(args, now):
    new = results.record_drop(
        _load_with_engine(args), looked_smooth=args.answer == "yes",
        note=args.note, now=_time(now),
    )
    return _save_and_show(args, new, "drop")


def check_build(args, now):
    new = results.record_build(
        _load_with_engine(args), args.part, args.answer == "yes",
        note=args.note, now=_time(now),
    )
    return _save_and_show(args, new, "builds")


def check_disk(args, now):
    current = results.load(args.results)
    needed = _limit(args, "disk", "min_free_gb")["min_free_gb"]
    free = watch.free_gb(args.path)
    reasons = []
    if free < needed:
        reasons.append(f"Only {free:.2f} GB is free, but at least {needed} is needed")
    new = results.record(
        current, "disk", reasons=reasons, measured=_rounded({"free_gb": free}),
        note="" if current["engine_version"] else MEASURE_AGAIN, now=_time(now),
    )
    return _save_and_show(args, new, "disk")


def show_report(args, now):
    current = results.load(args.results)
    print(results.report(current), end="")
    return 0 if results.verdict(current) == "pass" else 1


def _load_with_engine(args):
    current = results.load(args.results)
    if not current["engine_version"]:
        raise ValueError("Set the engine version first: run.py engine VERSION")
    return current


def _limit(args, check, *names):
    """Return the limits of one check, which must include the given names."""
    try:
        limits = json.loads(args.limits.read_text(encoding="utf-8"))
    except ValueError as error:
        raise ValueError(f"{args.limits} is not valid JSON: {error}") from None
    limit = limits.get(check) if isinstance(limits, dict) else None
    if not isinstance(limit, dict) or not limit:
        raise ValueError(f"{args.limits} has no limits for {check}")
    for name in names:
        if name not in limit:
            raise ValueError(f"{args.limits} has no {name} for {check}")
    for name, value in limit.items():
        if type(value) not in (int, float) or not math.isfinite(value) or value <= 0:
            raise ValueError(
                f"{args.limits}: {name} of {check} must be a number above zero"
            )
    return limit


def _rounded(measured):
    return {name: round(value, 2) for name, value in measured.items()}


def _time(now):
    return now or datetime.now().replace(microsecond=0)


def _save_and_show(args, new, check):
    results.save(args.results, new)
    entry = new["checks"][check]
    print(f"{results.CHECKS[check]}: {entry['status']}")
    measured = dict(entry["measured"])
    measured.update(measured.pop("recording", {}))
    measured.pop("reasons", None)  # Shown below with any others.
    for name, value in measured.items():
        if isinstance(value, bool):
            value = "yes" if value else "no"
        print(f"  {name}: {value}")
    for reason in entry["reasons"]:
        print(f"  Failed because: {reason}")
    if entry["note"]:
        print(f"  Note: {entry['note']}")
    if entry["status"] == "incomplete":
        print("  Its other parts are still to be recorded.")
    return 1 if entry["status"] == "fail" else 0


def main(argv=None, *, now=None):
    """Run one command. Returns 0 if it went well, 1 for a fail, 2 for bad input."""
    try:
        args = build_parser().parse_args(argv)
        return args.action(args, now)
    except OSError as error:
        message = f"{error.filename}: {error.strerror}" if error.filename else str(error)
    except ValueError as error:
        message = str(error)
    print(" ".join(message.split()), file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())

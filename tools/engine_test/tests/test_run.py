"""Tests for engine_test/run.py: the command line that ties the kit together."""

import contextlib
import io
import json
import os
import signal
import subprocess
import sys
import tempfile
import unittest
from datetime import datetime
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from engine_test import run

RUN_FILE = Path(__file__).resolve().parents[1] / "run.py"
LIMITS_FILE = RUN_FILE.with_name("limits.json")
NOW = datetime(2165, 3, 4, 5, 6, 7)
MISSING_PID = 2**30  # Above the highest process number Linux allows.

LIMITS = {
    "editor_stays_open": {"minutes": 0.001},
    "busy_scene": {"min_average_fps": 50, "max_p99_ms": 25, "min_seconds": 1},
    "drop": {"max_p99_ms": 40, "max_worst_ms": 100, "min_seconds": 1},
    "split_screen": {"min_average_fps": 25, "max_p99_ms": 45, "min_seconds": 1},
    "steam_deck": {"min_average_fps": 25, "max_p99_ms": 45, "min_seconds": 1},
    "disk": {"min_free_gb": 40},
}


class RunCase(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.results = self.folder / "results.json"
        self.limits = self.folder / "limits.json"
        self.set_limits(LIMITS)

    def set_limits(self, limits):
        self.limits.write_text(json.dumps(limits), encoding="utf-8")

    def recording(self, frame_ms=16, count=200):
        path = self.folder / f"frames_{frame_ms}.csv"
        path.write_text("FrameTime\n" + f"{frame_ms}\n" * count, encoding="utf-8")
        return path

    def run_main(self, *words):
        """Return the exit code, normal output and error output."""
        argv = ["--results", self.results, "--limits", self.limits, *words]
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = run.main([str(word) for word in argv], now=NOW)
        return SimpleNamespace(code=code, out=out.getvalue(), err=err.getvalue())

    def ok(self, *words):
        done = self.run_main(*words)
        self.assertEqual((done.code, done.err), (0, ""), done)
        return done.out

    def failed(self, *words):
        done = self.run_main(*words)
        self.assertEqual((done.code, done.err), (1, ""), done)
        return done.out

    def bad(self, *words):
        """Bad input: exit code 2, one line of explanation, nothing changed."""
        before = self.results.read_bytes() if self.results.exists() else None
        done = self.run_main(*words)
        after = self.results.read_bytes() if self.results.exists() else None
        self.assertEqual((done.code, done.out), (2, ""), done)
        self.assertEqual(len(done.err.splitlines()), 1, done.err)
        self.assertEqual(before, after)
        return done.err

    def saved(self):
        return json.loads(self.results.read_text(encoding="utf-8"))

    def check(self, name):
        return self.saved()["checks"][name]

    def free_space(self, gb):
        patch = mock.patch.object(run.watch, "free_gb", return_value=gb)
        patch.start()
        self.addCleanup(patch.stop)


class EngineTests(RunCase):
    def test_stores_the_version(self):
        self.assertIn("5.6.1", self.ok("engine", "5.6.1"))
        self.assertEqual(self.saved(), {"engine_version": "5.6.1", "checks": {}})

    def test_same_version_again_keeps_the_results(self):
        self.ok("engine", "5.6.1")
        self.ok("build", "linux_build", "yes")
        before = self.saved()
        self.ok("engine", "5.6.1")
        self.assertEqual(self.saved(), before)

    def test_different_version_is_refused_once_there_are_results(self):
        self.ok("engine", "5.6.1")
        self.ok("build", "linux_build", "yes")
        message = self.bad("engine", "5.7.0")
        self.assertIn("5.6.1", message)
        self.assertIn("5.7.0", message)
        self.assertIn("--results", message)

    def test_mistyped_version_can_be_corrected_before_any_results(self):
        self.ok("engine", "5.61")
        self.ok("engine", "5.6.1")
        self.assertEqual(self.saved()["engine_version"], "5.6.1")

    def test_disk_result_from_before_installing_is_dropped(self):
        for gb, measure in ((50, self.ok), (30, self.failed)):
            with self.subTest(free_gb=gb):
                self.results.unlink(missing_ok=True)
                self.free_space(gb)
                measure("disk", self.folder)
                self.assertIn("run disk again", self.ok("engine", "5.6.1"))
                self.assertEqual(self.saved()["checks"], {})

    def test_disk_result_from_after_installing_is_kept(self):
        self.free_space(50)
        self.assertNotIn("disk", self.ok("engine", "5.6.1"))
        self.ok("disk", self.folder)
        self.assertNotIn("disk", self.ok("engine", "5.6.1"))
        self.assertEqual(self.check("disk")["status"], "pass")

    def test_blank_version_is_refused(self):
        self.bad("engine", "  ")


class EditorTests(RunCase):
    def setUp(self):
        super().setUp()
        self.ok("engine", "5.6.1")

    def fake_watch(self, **changes):
        outcome = {"stayed_open": True, "minutes": 60.0, "peak_memory_mb": 1234.567,
                   "reason": "", **changes}
        return mock.patch.object(run.watch, "watch", return_value=outcome)

    def test_a_process_that_stays_open_passes(self):
        self.assertIn("pass", self.ok("editor", "--pid", os.getpid()))
        entry = self.check("editor_stays_open")
        self.assertEqual(entry["status"], "pass")
        self.assertEqual(entry["recorded"], NOW.isoformat())
        self.assertGreater(entry["measured"]["peak_memory_mb"], 0)

    def test_watches_for_the_time_in_the_limits_file(self):
        self.set_limits({**LIMITS, "editor_stays_open": {"minutes": 7}})
        with self.fake_watch() as watching:
            self.ok("editor", "--pid", os.getpid())
        watching.assert_called_once_with(os.getpid(), 7)

    def test_a_process_that_goes_away_fails_with_the_reason(self):
        with self.fake_watch(stayed_open=False, minutes=3.0, reason="It went away."):
            out = self.failed("editor", "--pid", os.getpid())
        self.assertIn("It went away.", out)
        entry = self.check("editor_stays_open")
        self.assertEqual(entry["reasons"], ["It went away."])
        self.assertEqual(entry["measured"], {"minutes": 3.0, "peak_memory_mb": 1234.57})

    def test_a_missing_process_is_bad_input_and_not_a_crash(self):
        self.assertIn(str(MISSING_PID), self.bad("editor", "--pid", MISSING_PID))

    def test_pid_must_be_given_as_a_number(self):
        self.bad("editor", "--pid", "editor")
        self.bad("editor")

    def test_results_recorded_during_the_watch_are_kept(self):
        def watching(pid, minutes):
            self.ok("build", "linux_build", "yes")
            return {"stayed_open": True, "minutes": 60.0, "peak_memory_mb": 1.0,
                    "reason": ""}

        with mock.patch.object(run.watch, "watch", side_effect=watching):
            self.ok("editor", "--pid", os.getpid())
        self.assertEqual(set(self.saved()["checks"]), {"builds", "editor_stays_open"})

    def test_version_changed_during_the_watch_is_refused(self):
        def watching(pid, minutes):
            self.ok("engine", "5.7.0")
            return {"stayed_open": True, "minutes": 60.0, "peak_memory_mb": 1.0,
                    "reason": ""}

        with mock.patch.object(run.watch, "watch", side_effect=watching):
            done = self.run_main("editor", "--pid", os.getpid())
        self.assertEqual(done.code, 2)
        self.assertEqual(self.saved(), {"engine_version": "5.7.0", "checks": {}})

    def test_ctrl_c_records_nothing_and_says_so(self):
        self.set_limits({**LIMITS, "editor_stays_open": {"minutes": 60}})
        before = self.results.read_bytes()
        child = subprocess.Popen(
            [sys.executable, RUN_FILE, "--results", self.results,
             "--limits", self.limits, "editor", "--pid", str(os.getpid())],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        self.addCleanup(child.kill)
        self.assertIn("60 minutes", child.stdout.readline())
        child.send_signal(signal.SIGINT)
        out, err = child.communicate(timeout=30)
        self.assertEqual((child.returncode, out), (2, ""))
        self.assertEqual(len(err.splitlines()), 1, err)
        self.assertIn("othing was recorded", err)
        self.assertEqual(self.results.read_bytes(), before)


class FramesTests(RunCase):
    def setUp(self):
        super().setUp()
        self.ok("engine", "5.6.1")

    def test_good_recordings_pass(self):
        for name in ("busy_scene", "split_screen", "steam_deck"):
            with self.subTest(check=name):
                out = self.ok("frames", name, self.recording(), "--note", "1080p")
                self.assertIn("pass", out)
                self.assertIn("62.5", out)
                entry = self.check(name)
                self.assertEqual(entry["status"], "pass")
                self.assertEqual(entry["note"], "1080p")
                self.assertEqual(entry["measured"], {
                    "frames": 200, "seconds": 3.2, "average_fps": 62.5,
                    "p99_ms": 16.0, "worst_ms": 16.0,
                })

    def test_slow_recording_fails_with_its_reasons(self):
        out = self.failed("frames", "busy_scene", self.recording(30))
        entry = self.check("busy_scene")
        self.assertEqual(entry["status"], "fail")
        self.assertEqual(len(entry["reasons"]), 2)
        for reason in entry["reasons"]:
            self.assertIn(reason, out)

    def test_each_check_uses_its_own_limits(self):
        self.failed("frames", "busy_scene", self.recording(30))
        self.ok("frames", "split_screen", self.recording(30))

    def test_drop_needs_both_halves(self):
        self.assertIn("incomplete", self.ok("frames", "drop", self.recording()))
        self.assertEqual(self.check("drop")["status"], "incomplete")
        self.assertIn("pass", self.ok("looked-smooth", "yes"))
        self.assertEqual(self.check("drop")["status"], "pass")

    def test_drop_that_did_not_look_smooth_fails(self):
        self.ok("frames", "drop", self.recording())
        self.failed("looked-smooth", "no", "--note", "Towers popped in")
        self.assertEqual(self.check("drop")["note"], "Towers popped in")

    def test_slow_drop_recording_fails(self):
        self.failed("frames", "drop", self.recording(50))

    def test_bad_recordings_are_bad_input(self):
        wrong = self.folder / "wrong.csv"
        wrong.write_text("a,b\n1,2\n", encoding="utf-8")
        long_line = self.folder / "long.csv"
        long_line.write_text("x" * 200_000 + "\n", encoding="utf-8")
        for path in (wrong, long_line, self.folder / "missing.csv", self.folder):
            with self.subTest(path=path.name):
                self.assertIn(str(path), self.bad("frames", "busy_scene", path))

    def test_unknown_check_is_bad_input(self):
        self.bad("frames", "builds", self.recording())


class BuildTests(RunCase):
    def test_passes_only_when_all_four_parts_worked(self):
        self.ok("engine", "5.6.1")
        for part in ("linux_build", "linux_run", "windows_build"):
            self.assertIn("incomplete", self.ok("build", part, "yes"))
        self.ok("build", "windows_run", "yes", "--note", "Windows 11")
        self.assertEqual(self.check("builds")["status"], "pass")
        self.assertEqual(self.check("builds")["note"], "Windows 11")

    def test_one_no_fails(self):
        self.ok("engine", "5.6.1")
        self.assertIn("did not run", self.failed("build", "linux_run", "no"))

    def test_unknown_words_are_bad_input(self):
        self.ok("engine", "5.6.1")
        self.bad("build", "mac_build", "yes")
        self.bad("build", "linux_build", "maybe")


class DiskTests(RunCase):
    def test_passes_at_the_limit_and_fails_below_it(self):
        self.ok("engine", "5.6.1")
        self.free_space(40)
        self.ok("disk", self.folder)
        self.assertEqual(self.check("disk")["measured"], {"free_gb": 40})
        self.assertEqual(self.check("disk")["note"], "")
        self.free_space(39.5)
        out = self.failed("disk", self.folder)
        self.assertIn("39.50", out)
        self.assertIn("40", out)

    def test_before_the_engine_is_set_it_says_to_measure_again(self):
        self.free_space(50)
        self.assertIn("again", self.ok("disk", self.folder))
        self.assertIn("again", self.check("disk")["note"])

    def test_missing_folder_is_bad_input(self):
        path = self.folder / "missing"
        self.assertIn(str(path), self.bad("disk", path))


class ReportTests(RunCase):
    def test_no_results_is_incomplete_and_creates_no_file(self):
        out = self.failed("report")
        self.assertTrue(out.startswith("# Unreal engine test"))
        self.assertFalse(self.results.exists())

    def test_all_seven_checks_lead_to_a_passing_verdict(self):
        self.free_space(150)
        self.ok("disk", self.folder)  # Before installing, so it must not count.
        self.ok("engine", "5.6.1")
        self.ok("editor", "--pid", os.getpid())
        self.ok("frames", "busy_scene", self.recording())
        self.ok("frames", "drop", self.recording())
        self.ok("looked-smooth", "yes")
        self.ok("frames", "split_screen", self.recording())
        for part in ("linux_build", "linux_run", "windows_build", "windows_run"):
            self.ok("build", part, "yes")
        self.ok("frames", "steam_deck", self.recording())
        self.assertIn("still to do: Enough space", self.failed("report"))
        self.ok("disk", self.folder)
        self.assertIn("lock this version", self.ok("report"))

        self.failed("build", "windows_run", "no")
        self.assertIn("Godot", self.failed("report"))


class BadInputTests(RunCase):
    def test_recording_needs_the_engine_version_first(self):
        for words in (
            ["editor", "--pid", os.getpid()],
            ["frames", "busy_scene", self.recording()],
            ["frames", "drop", self.recording()],
            ["looked-smooth", "yes"],
            ["build", "linux_build", "yes"],
        ):
            with self.subTest(command=words[0]):
                self.assertIn("engine VERSION", self.bad(*words))
                self.assertFalse(self.results.exists())

    def test_missing_or_unknown_command(self):
        self.bad()
        self.bad("launch")

    def test_broken_results_file_is_left_alone(self):
        self.results.write_text("{broken", encoding="utf-8")
        for words in (["report"], ["engine", "5.6.1"], ["disk", self.folder]):
            with self.subTest(command=words[0]):
                self.assertIn("results.json", self.bad(*words))

    def test_unusable_limits_file(self):
        self.ok("engine", "5.6.1")
        bad_limits = {
            "not an object": [],
            "check missing": {},
            "check empty": {"busy_scene": {}},
            "check not an object": {"busy_scene": 60},
            "text": {"busy_scene": {"min_average_fps": "60"}},
            "not finite": {"busy_scene": {"min_average_fps": float("nan")}},
            "unknown name": {"busy_scene": {"min_fps": 60}},
        }
        for name, content in bad_limits.items():
            with self.subTest(name):
                self.set_limits(content)
                self.bad("frames", "busy_scene", self.recording())
        self.set_limits({"disk": {"gb": 1}, "editor_stays_open": {"hours": 1}})
        self.assertIn("min_free_gb", self.bad("disk", self.folder))
        self.assertIn("minutes", self.bad("editor", "--pid", os.getpid()))
        self.limits.write_text("{broken", encoding="utf-8")
        self.assertIn("limits.json", self.bad("disk", self.folder))
        self.limits.unlink()
        self.assertIn("limits.json", self.bad("disk", self.folder))


class ProgramTests(RunCase):
    def run_program(self, *words):
        return subprocess.run(
            [sys.executable, RUN_FILE, "--results", self.results, *words],
            cwd=self.folder, capture_output=True, text=True, timeout=30,
        )

    def test_runs_from_another_folder_with_the_real_limits(self):
        self.assertEqual(self.run_program("engine", "5.6.1").returncode, 0)
        limit = json.loads(LIMITS_FILE.read_text(encoding="utf-8"))["busy_scene"]
        frame_ms = 500 / limit["min_average_fps"]
        count = int(limit["min_seconds"] * 1000 / frame_ms) + 10
        self.recording(frame_ms, count).rename(self.folder / "good.csv")
        done = self.run_program("frames", "busy_scene", "good.csv")
        self.assertEqual((done.returncode, done.stderr), (0, ""), done)
        self.assertEqual(self.check("busy_scene")["status"], "pass")
        report = self.run_program("report")
        self.assertEqual(report.returncode, 1)
        self.assertIn("5.6.1", report.stdout)

    def test_bad_input_gives_one_line_and_no_traceback(self):
        done = self.run_program("frames", "busy_scene", "missing.csv")
        self.assertEqual((done.returncode, done.stdout), (2, ""))
        self.assertEqual(len(done.stderr.splitlines()), 1, done.stderr)

    def test_default_files_are_next_to_the_program(self):
        args = run.build_parser().parse_args(["report"])
        self.assertEqual(args.results, RUN_FILE.with_name("results.json"))
        self.assertEqual(args.limits, LIMITS_FILE)


if __name__ == "__main__":
    unittest.main()

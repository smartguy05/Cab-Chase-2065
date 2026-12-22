"""Tests for engine_test/watch.py: is the editor still open, and is there disk space?

watch() is tested with a fake clock, so nothing here really waits.
Real child processes are used only where /proc has to be read.
"""

import builtins
import inspect
import io
import os
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from types import SimpleNamespace
from unittest import mock

import engine_test.watch as watch_module
from engine_test.watch import (
    free_gb,
    memory_mb,
    process_alive,
    process_start_time,
    watch,
)

# The child renames itself, says it is ready, then waits until its input closes.
CHILD_CODE = """
import sys
if sys.argv[1]:
    with open("/proc/self/comm", "w") as comm:
        comm.write(sys.argv[1])
print("ready", flush=True)
sys.stdin.read()
"""


def start_child(test, name=""):
    child = subprocess.Popen(
        [sys.executable, "-I", "-S", "-c", CHILD_CODE, name],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
    )

    def clean_up():
        if child.returncode is None:
            child.kill()
        child.wait()
        child.stdin.close()
        child.stdout.close()

    test.addCleanup(clean_up)
    test.assertEqual(child.stdout.readline(), b"ready\n")
    return child


def end_without_reaping(child):
    """Let the child finish but leave it as a zombie."""
    child.stdin.close()
    os.waitid(os.P_PID, child.pid, os.WEXITED | os.WNOWAIT)


def end_and_reap(child):
    child.stdin.close()
    child.wait()


def stat_line(pid, name="editor", state="S"):
    """A /proc/PID/stat line where field N holds 1000 + N, so field 22 is 1022."""
    numbers = " ".join(str(1000 + field) for field in range(4, 53))
    return f"{pid} ({name}) {state} {numbers}\n"


def fake_proc_file(test, path, text=None, error=None):
    """Make opening one /proc file give this text, or raise this error."""
    real_open = io.open
    if error is None:
        handle, replacement = tempfile.mkstemp()
        test.addCleanup(os.unlink, replacement)
        with os.fdopen(handle, "w") as file:
            file.write(text)

    def fake_open(file, *args, **kwargs):
        if not isinstance(file, int) and os.fspath(file) == path:
            if error is not None:
                raise error
            file = replacement
        return real_open(file, *args, **kwargs)

    # open() and pathlib look the function up in different modules.
    for module in (builtins, io):
        patcher = mock.patch.object(module, "open", fake_open)
        patcher.start()
        test.addCleanup(patcher.stop)


class FreeGbTests(unittest.TestCase):
    def fake_drive(self, **changes):
        values = dict(
            f_bsize=4096, f_frsize=4096, f_blocks=100_000_000,
            f_bfree=50_000_000, f_bavail=25_000_000,
            f_files=1000, f_ffree=500, f_favail=500, f_flag=0, f_namemax=255,
        )
        values.update(changes)
        return mock.patch("os.statvfs", return_value=SimpleNamespace(**values))

    def test_counts_only_space_an_ordinary_user_can_use_in_decimal_gb(self):
        # 25,000,000 blocks x 4,096 bytes = 102,400,000,000 bytes = 102.4 GB.
        # Counting the space kept for the system would give 204.8,
        # and binary gigabytes would give about 95.4.
        with self.fake_drive():
            result = free_gb("/")
        self.assertIsInstance(result, float)
        self.assertAlmostEqual(result, 102.4, places=6)

    def test_uses_the_fragment_size_as_the_block_unit(self):
        # 25,000,000 x 1,024 bytes = 25.6 GB, whatever f_bsize says.
        with self.fake_drive(f_bsize=1_048_576, f_frsize=1024):
            self.assertAlmostEqual(free_gb("/"), 25.6, places=6)

    def test_full_drive_has_zero_free(self):
        with self.fake_drive(f_bavail=0):
            self.assertEqual(free_gb("/"), 0.0)

    def test_asks_about_the_drive_holding_the_given_path(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.fake_drive() as statvfs:
                free_gb(folder)
        self.assertEqual(os.fspath(statvfs.call_args.args[0]), folder)

    def test_works_on_a_real_folder_and_a_real_file(self):
        with tempfile.NamedTemporaryFile() as file:
            for path in (os.path.dirname(file.name), file.name):
                with self.subTest(path=path):
                    drive = os.statvfs(path)
                    expected = drive.f_bavail * drive.f_frsize / 1e9
                    # Other programs may write to the drive meanwhile.
                    self.assertAlmostEqual(free_gb(path), expected, delta=1.0)


class ProcessAliveTests(unittest.TestCase):
    def test_running_process_is_alive(self):
        self.assertIs(process_alive(start_child(self).pid), True)

    def test_finished_process_is_not_alive(self):
        child = start_child(self)
        end_and_reap(child)
        self.assertIs(process_alive(child.pid), False)

    def test_finished_process_is_not_alive_when_start_time_is_given(self):
        child = start_child(self)
        started = process_start_time(child.pid)
        end_and_reap(child)
        self.assertIs(process_alive(child.pid, started), False)

    def test_zombie_is_not_alive(self):
        child = start_child(self)
        started = process_start_time(child.pid)
        end_without_reaping(child)
        self.assertTrue(os.path.exists(f"/proc/{child.pid}/stat"))
        self.assertIs(process_alive(child.pid), False)
        self.assertIs(process_alive(child.pid, started), False)

    def test_matching_start_time_is_alive(self):
        child = start_child(self)
        started = process_start_time(child.pid)
        self.assertIs(process_alive(child.pid, started), True)
        self.assertIs(process_alive(child.pid, start_time=started), True)

    def test_different_start_time_means_a_reused_pid(self):
        child = start_child(self)
        started = process_start_time(child.pid)
        self.assertIs(process_alive(child.pid, started - 1), False)
        self.assertIs(process_alive(child.pid, started + 1), False)

    def test_start_time_of_zero_still_counts_as_given(self):
        self.assertIs(process_alive(start_child(self).pid, 0), False)

    def test_running_process_with_an_awkward_name_is_alive(self):
        # Splitting on spaces or on the first bracket would read state Z.
        for name in ("Unreal Editor", "a) Z 1 (b", "((x) Z) 5"):
            with self.subTest(name=name):
                child = start_child(self, name)
                self.assertIs(process_alive(child.pid), True)

    def test_zombie_with_an_awkward_name_is_not_alive(self):
        child = start_child(self, "a) S 1 (b")
        end_without_reaping(child)
        self.assertIs(process_alive(child.pid), False)

    def test_each_process_state(self):
        # Sleeping, running, waiting on disk, stopped and idle are all open.
        pid = os.getpid()
        cases = {"S": True, "R": True, "D": True, "T": True, "I": True,
                 "Z": False, "X": False}
        for state, expected in cases.items():
            with self.subTest(state=state):
                # Each subtest replaces the file set by the one before.
                fake_proc_file(self, f"/proc/{pid}/stat",
                               stat_line(pid, state=state))
                self.assertIs(process_alive(pid), expected)
                self.assertIs(process_alive(pid, 1022), expected)

    def test_process_that_vanishes_during_the_read_is_not_alive(self):
        pid = os.getpid()
        fake_proc_file(self, f"/proc/{pid}/stat", error=ProcessLookupError())
        self.assertIs(process_alive(pid), False)


class ProcessStartTimeTests(unittest.TestCase):
    def test_is_field_22(self):
        pid = os.getpid()
        fake_proc_file(self, f"/proc/{pid}/stat", stat_line(pid))
        result = process_start_time(pid)
        self.assertIsInstance(result, int)
        self.assertEqual(result, 1022)

    def test_is_field_22_when_the_name_has_spaces_and_brackets(self):
        pid = os.getpid()
        fake_proc_file(self, f"/proc/{pid}/stat",
                       stat_line(pid, name="a) Z 1 (b c"))
        self.assertEqual(process_start_time(pid), 1022)

    def test_real_process_started_moments_ago(self):
        child = start_child(self, "a) Z 1 (b")
        with open("/proc/uptime") as file:
            uptime = float(file.read().split()[0])
        started = process_start_time(child.pid) / os.sysconf("SC_CLK_TCK")
        self.assertAlmostEqual(started, uptime, delta=30)

    def test_stays_the_same_for_the_same_process(self):
        child = start_child(self)
        self.assertEqual(process_start_time(child.pid),
                         process_start_time(child.pid))

    def test_missing_process_raises_process_lookup_error(self):
        child = start_child(self)
        end_and_reap(child)
        with self.assertRaises(ProcessLookupError):
            process_start_time(child.pid)


class MemoryMbTests(unittest.TestCase):
    def test_reads_resident_memory_in_decimal_mb(self):
        # Linux writes "kB" but means 1,024 bytes:
        # 250,000 x 1,024 = 256,000,000 bytes = 256 MB.
        pid = os.getpid()
        fake_proc_file(
            self, f"/proc/{pid}/status",
            "Name:\teditor\nVmPeak:\t  900000 kB\nVmSize:\t  800000 kB\n"
            "VmHWM:\t  700000 kB\nVmRSS:\t  250000 kB\n"
            "RssAnon:\t  100000 kB\nVmSwap:\t  50000 kB\n")
        result = memory_mb(pid)
        self.assertIsInstance(result, float)
        self.assertAlmostEqual(result, 256.0, places=6)

    def test_matches_a_real_idle_process(self):
        child = start_child(self)
        with open(f"/proc/{child.pid}/status") as file:
            line = next(line for line in file if line.startswith("VmRSS:"))
        expected = int(line.split()[1]) * 1024 / 1e6
        self.assertGreater(expected, 0)
        self.assertAlmostEqual(memory_mb(child.pid), expected, delta=2.0)

    def test_finished_process_uses_no_memory(self):
        child = start_child(self)
        end_and_reap(child)
        result = memory_mb(child.pid)
        self.assertIsInstance(result, float)
        self.assertEqual(result, 0.0)

    def test_zombie_uses_no_memory(self):
        # A zombie's status file has no VmRSS line at all.
        child = start_child(self)
        end_without_reaping(child)
        self.assertEqual(memory_mb(child.pid), 0.0)

    def test_process_that_vanishes_during_the_read_uses_no_memory(self):
        pid = os.getpid()
        fake_proc_file(self, f"/proc/{pid}/status", error=ProcessLookupError())
        self.assertEqual(memory_mb(pid), 0.0)


class FakeEditor:
    """A made-up process, with a clock that moves only when watch() sleeps."""

    PID = 4242
    BEGIN = 1000.0  # The clock does not start at zero.

    def __init__(self, dies_at=None, memory=lambda seconds: 100.0,
                 oversleep=0.0):
        self.now = self.BEGIN
        self.dies_at = dies_at
        self.memory_at = memory
        self.oversleep = oversleep
        self.calls = []
        self.sleeps = []
        self.checks = []  # Seconds since the start, for each alive check.
        self.start_times_given = []

    @property
    def seconds(self):
        return self.now - self.BEGIN

    def clock(self):
        return self.now

    def sleep(self, seconds):
        if seconds < 0:
            raise ValueError("sleep length must not be negative")
        self.sleeps.append(seconds)
        if len(self.sleeps) > 10_000:
            raise AssertionError("watch() never finished")
        self.now += max(seconds + self.oversleep, 0.001)

    def start_time(self, pid):
        self.calls.append(("start_time", pid))
        return 777

    def alive(self, pid, start_time=None):
        self.calls.append(("alive", pid))
        self.checks.append(self.seconds)
        self.start_times_given.append(start_time)
        return self.dies_at is None or self.seconds < self.dies_at

    def memory(self, pid):
        self.calls.append(("memory", pid))
        return self.memory_at(self.seconds)

    def watch(self, minutes, **options):
        settings = dict(clock=self.clock, sleep=self.sleep, alive=self.alive,
                        memory=self.memory, start_time=self.start_time)
        settings.update(options)
        return watch(self.PID, minutes, **settings)


class WatchStaysOpenTests(unittest.TestCase):
    def test_result_when_it_stays_open(self):
        result = FakeEditor().watch(10)
        self.assertEqual(
            set(result), {"stayed_open", "minutes", "peak_memory_mb", "reason"})
        self.assertIs(result["stayed_open"], True)
        self.assertIsInstance(result["minutes"], float)
        self.assertAlmostEqual(result["minutes"], 10.0, places=6)
        self.assertIsInstance(result["peak_memory_mb"], float)
        self.assertEqual(result["peak_memory_mb"], 100.0)
        self.assertEqual(result["reason"], "")

    def test_part_of_a_minute(self):
        editor = FakeEditor()
        result = editor.watch(0.5)
        self.assertIs(result["stayed_open"], True)
        self.assertAlmostEqual(result["minutes"], 0.5, places=6)
        self.assertGreaterEqual(editor.checks[-1], 30.0)

    def test_final_check_is_not_before_the_full_time(self):
        # 60 seconds does not divide evenly by 7: checks fall at 56, then later.
        editor = FakeEditor()
        result = editor.watch(1, poll_seconds=7)
        self.assertGreaterEqual(editor.checks[-1], 60.0)
        self.assertGreaterEqual(result["minutes"], 1.0)
        self.assertLessEqual(result["minutes"], 67 / 60)

    def test_final_check_is_not_early_when_sleep_wakes_early(self):
        editor = FakeEditor(oversleep=-0.01)
        self.assertIs(editor.watch(1)["stayed_open"], True)
        self.assertGreaterEqual(editor.checks[-1], 60.0)

    def test_poll_longer_than_the_whole_watch(self):
        editor = FakeEditor()
        self.assertIs(editor.watch(1, poll_seconds=300)["stayed_open"], True)
        self.assertGreaterEqual(editor.checks[-1], 60.0)

    def test_sleeping_too_long_reports_the_time_really_seen(self):
        # Each 5 second sleep takes 25, so checks fall at 25, 50 and 75.
        editor = FakeEditor(oversleep=20.0)
        result = editor.watch(1, poll_seconds=5)
        self.assertIs(result["stayed_open"], True)
        self.assertAlmostEqual(result["minutes"], 75 / 60, places=6)

    def test_waits_five_seconds_between_checks_by_default(self):
        editor = FakeEditor()
        editor.watch(1)
        self.assertEqual(editor.sleeps[0], 5)
        self.assertLessEqual(max(editor.sleeps), 5)
        # 60 / 5 = 12 waits, with no rapid checking in between.
        self.assertEqual(len(editor.sleeps), 12)

    def test_waits_as_long_as_it_is_told_to(self):
        editor = FakeEditor()
        editor.watch(1, poll_seconds=20)
        self.assertEqual(editor.sleeps, [20, 20, 20])


class WatchGoesAwayTests(unittest.TestCase):
    def test_result_when_it_goes_away_early(self):
        # Gone at 752 s. It was last seen open at 750 s = 12.5 minutes,
        # and found missing at 755 s = 12.6 minutes.
        editor = FakeEditor(dies_at=752)
        result = editor.watch(20)
        self.assertEqual(
            set(result), {"stayed_open", "minutes", "peak_memory_mb", "reason"})
        self.assertIs(result["stayed_open"], False)
        self.assertIsInstance(result["minutes"], float)
        self.assertAlmostEqual(result["minutes"], 12.5, places=6)
        self.assertEqual(result["peak_memory_mb"], 100.0)

    def test_reason_says_when_and_gives_both_explanations(self):
        reason = FakeEditor(dies_at=752).watch(20)["reason"]
        self.assertIsInstance(reason, str)
        self.assertRegex(reason, r"\b12\b")  # "12.5 minutes" or "12 minutes 30"
        self.assertRegex(reason.lower(), r"\bcrash")
        self.assertRegex(reason.lower(), r"\bclosed\b")

    def test_stops_watching_once_it_has_gone(self):
        editor = FakeEditor(dies_at=752)
        editor.watch(20)
        self.assertEqual(editor.checks[-1], 755.0)

    def test_going_away_just_before_the_end_is_noticed(self):
        # The last regular check is at 56 s, so only a final one can see this.
        editor = FakeEditor(dies_at=58)
        result = editor.watch(1, poll_seconds=7)
        self.assertIs(result["stayed_open"], False)
        self.assertAlmostEqual(result["minutes"], 56 / 60, places=6)
        self.assertNotEqual(result["reason"], "")

    def test_gone_at_the_final_check_is_a_failure(self):
        editor = FakeEditor(dies_at=60)
        result = editor.watch(1)
        self.assertIs(result["stayed_open"], False)
        self.assertAlmostEqual(result["minutes"], 55 / 60, places=6)
        self.assertNotEqual(result["reason"], "")

    def test_gone_by_the_first_check(self):
        result = FakeEditor(dies_at=0).watch(1)
        self.assertIs(result["stayed_open"], False)
        self.assertEqual(result["minutes"], 0.0)
        self.assertNotEqual(result["reason"], "")

    def test_never_running_is_a_failure_with_a_reason(self):
        def no_such_process(pid):
            raise ProcessLookupError(f"No process {pid}")

        editor = FakeEditor(dies_at=0, memory=lambda seconds: 0.0)
        result = editor.watch(1, start_time=no_such_process)
        self.assertIs(result["stayed_open"], False)
        self.assertEqual(result["minutes"], 0.0)
        self.assertEqual(result["peak_memory_mb"], 0.0)
        self.assertNotEqual(result["reason"], "")


class WatchProcessIdentityTests(unittest.TestCase):
    def test_records_the_start_time_before_anything_else(self):
        editor = FakeEditor()
        editor.watch(1)
        self.assertEqual(editor.calls[0], ("start_time", editor.PID))

    def test_every_check_uses_the_pid_and_the_recorded_start_time(self):
        editor = FakeEditor()
        editor.watch(1)
        self.assertEqual({pid for _, pid in editor.calls}, {editor.PID})
        self.assertEqual(set(editor.start_times_given), {777})

    def test_reused_pid_counts_as_gone(self):
        # At 32 s another program takes over the pid, with a new start time.
        editor = FakeEditor()

        def start_time(pid):
            return 111 if editor.seconds < 32 else 222

        def alive(pid, start_time=None):
            return start_time == (111 if editor.seconds < 32 else 222)

        result = editor.watch(1, start_time=start_time, alive=alive)
        self.assertIs(result["stayed_open"], False)
        self.assertAlmostEqual(result["minutes"], 0.5, places=6)


class WatchMemoryTests(unittest.TestCase):
    def test_keeps_the_highest_memory_seen(self):
        # 200 MB, one reading of 900 MB at 30 s, then back to 300 MB.
        def memory(seconds):
            if seconds < 30:
                return 200.0
            return 900.0 if seconds < 35 else 300.0

        result = FakeEditor(memory=memory).watch(1)
        self.assertEqual(result["peak_memory_mb"], 900.0)

    def test_keeps_the_peak_when_it_goes_away(self):
        editor = FakeEditor(
            dies_at=32, memory=lambda seconds: 640.0 if seconds < 32 else 0.0)
        self.assertEqual(editor.watch(1)["peak_memory_mb"], 640.0)


class WatchDefaultsTests(unittest.TestCase):
    def test_defaults(self):
        # Only time.monotonic leaves out time the computer spent suspended.
        parameters = inspect.signature(watch).parameters
        expected = {
            "poll_seconds": 5,
            "clock": time.monotonic,
            "sleep": time.sleep,
            "alive": watch_module.process_alive,
            "memory": watch_module.memory_mb,
            "start_time": watch_module.process_start_time,
        }
        for name, default in expected.items():
            with self.subTest(name=name):
                self.assertEqual(parameters[name].default, default)
                self.assertIs(parameters[name].kind,
                              inspect.Parameter.KEYWORD_ONLY)


class WatchRealProcessTests(unittest.TestCase):
    """The real /proc functions together with the fake clock."""

    def test_never_signals_or_stops_the_process(self):
        child = start_child(self)
        editor = FakeEditor()
        with mock.patch.object(os, "kill") as kill, \
                mock.patch.object(os, "killpg") as killpg, \
                mock.patch.object(signal, "pidfd_send_signal") as pidfd_send:
            result = watch(child.pid, 1, clock=editor.clock, sleep=editor.sleep)
        self.assertIs(result["stayed_open"], True)
        self.assertGreater(result["peak_memory_mb"], 0.0)
        kill.assert_not_called()
        killpg.assert_not_called()
        pidfd_send.assert_not_called()
        self.assertIsNone(child.poll())

    def test_notices_a_real_process_ending(self):
        child = start_child(self)
        editor = FakeEditor()

        def sleep(seconds):
            editor.sleep(seconds)
            if editor.seconds == 30:
                end_without_reaping(child)

        result = watch(child.pid, 1, clock=editor.clock, sleep=sleep)
        self.assertIs(result["stayed_open"], False)
        # Last seen open at 25 s.
        self.assertAlmostEqual(result["minutes"], 25 / 60, places=6)
        self.assertGreater(result["peak_memory_mb"], 0.0)


if __name__ == "__main__":
    unittest.main()

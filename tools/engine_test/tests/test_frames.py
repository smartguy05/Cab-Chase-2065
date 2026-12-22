"""Tests for engine_test.frames: reading, summarising and judging frame times."""

import json
import tempfile
import unittest
from pathlib import Path

from engine_test.frames import judge, read_frames, summarise

LIMITS_FILE = Path(__file__).resolve().parents[1] / "limits.json"

UNREAL_HEADER = "EVENTS,GameThreadTime,FrameTime,GPUTime\n"
UNREAL_METADATA = '[Platform],Linux,[Config],Test,"[HasHeaderRowAtEnd]","1"\n'

MANGO_HEAD = (
    "os,cpu,gpu,ram,kernel,driver,cpuscheduler\n"
    "Ubuntu 24.04,Some CPU,Some GPU,32000000,6.8.0,Some Driver,performance\n"
    "fps,frametime,cpu_load,gpu_load\n"
)

# (what is in the frame time cell, what the error should mention)
BAD_VALUES = [
    ("", "missing|empty|blank"),
    ("abc", "number"),
    ("nan", "finite|number"),
    ("inf", "finite"),
    ("-inf", "finite|zero|positive"),
    ("0", "zero|positive"),
    ("-16.5", "zero|positive"),
]


class RecordingTestCase(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.path = Path(folder.name) / "capture_7.csv"

    def read(self, text):
        self.path.write_text(text, encoding="utf-8")
        return read_frames(self.path)

    def assert_rejected(self, text, reason):
        """The error must name the file and give a reason matching a pattern."""
        with self.assertRaises(ValueError) as caught:
            self.read(text)
        message = str(caught.exception)
        self.assertIn(self.path.name, message)
        without_file = message.replace(str(self.path), "").replace(self.path.name, "")
        self.assertRegex(without_file.lower(), reason)


class ReadUnrealTests(RecordingTestCase):
    def test_reads_frame_times_in_order_as_floats(self):
        result = self.read(
            UNREAL_HEADER + ",5.0,16.5,9.0\n" + ",6.0,33.25,10.0\n" + ",4.0,8,7.0\n"
        )
        self.assertEqual(result, [16.5, 33.25, 8.0])
        self.assertIsInstance(result, list)
        self.assertTrue(all(type(value) is float for value in result))

    def test_accepts_the_path_as_a_string(self):
        self.path.write_text(UNREAL_HEADER + ",5.0,16.5,9.0\n", encoding="utf-8")
        self.assertEqual(read_frames(str(self.path)), [16.5])

    def test_frame_time_column_can_be_anywhere(self):
        files = {
            "first": "FrameTime,GPUTime,EVENTS\n16.5,9.0,\n17.5,8.0,\n",
            "middle": "GPUTime,FrameTime,EVENTS\n9.0,16.5,\n8.0,17.5,\n",
            "last": "EVENTS,GPUTime,FrameTime\n,9.0,16.5\n,8.0,17.5\n",
        }
        for position, text in files.items():
            with self.subTest(position=position):
                self.assertEqual(self.read(text), [16.5, 17.5])

    def test_column_name_must_match_exactly(self):
        result = self.read(
            "FrameTimeAverage,frametime,GameFrameTime,FrameTime\n"
            "1.0,2.0,3.0,16.5\n"
        )
        self.assertEqual(result, [16.5])

    def test_events_cells_may_hold_text(self):
        result = self.read(
            UNREAL_HEADER
            + "Loading tile 3;Hitch 99.9,5.0,16.5,9.0\n"
            + ",5.0,17.5,9.0\n"
            + "Camera drop started,5.0,18.5,9.0\n"
        )
        self.assertEqual(result, [16.5, 17.5, 18.5])

    def test_early_rows_can_be_shorter_than_later_rows(self):
        result = self.read(
            UNREAL_HEADER
            + ",5.0,16.5,9.0\n"
            + ",5.0,17.5,9.0,1.0\n"
            + ",5.0,18.5,9.0,1.0,2.0\n"
            + "EVENTS,GameThreadTime,FrameTime,GPUTime,Streaming,Audio\n"
            + UNREAL_METADATA
        )
        self.assertEqual(result, [16.5, 17.5, 18.5])

    def test_repeated_header_and_metadata_are_not_frames(self):
        result = self.read(
            UNREAL_HEADER
            + ",5.0,16.5,9.0\n"
            + ",5.0,17.5,9.0\n"
            + UNREAL_HEADER
            + UNREAL_METADATA
        )
        self.assertEqual(result, [16.5, 17.5])

    def test_metadata_without_a_repeated_header_is_not_a_frame(self):
        result = self.read(
            UNREAL_HEADER
            + ",5.0,16.5,9.0\n"
            + ",5.0,17.5,9.0\n"
            + "[Platform],Linux,[Config],Test\n"
        )
        self.assertEqual(result, [16.5, 17.5])

    def test_metadata_without_a_line_ending_costs_no_frames(self):
        result = self.read(
            UNREAL_HEADER
            + ",5.0,16.5,9.0\n"
            + ",5.0,17.5,9.0\n"
            + UNREAL_HEADER
            + UNREAL_METADATA.rstrip("\n")
        )
        self.assertEqual(result, [16.5, 17.5])

    def test_last_header_is_the_right_one(self):
        # The first header puts FrameTime second, the last one puts it third.
        result = self.read(
            "EVENTS,FrameTime,GPUTime\n"
            ",5.0,16.5,9.0\n"
            ",6.0,17.5,8.0\n"
            "EVENTS,GameThreadTime,FrameTime,GPUTime\n" + UNREAL_METADATA
        )
        self.assertEqual(result, [16.5, 17.5])

    def test_bad_frame_time_is_an_error(self):
        for value, reason in BAD_VALUES:
            with self.subTest(value=value):
                self.assert_rejected(
                    UNREAL_HEADER
                    + ",5.0,16.5,9.0\n"
                    + f",5.0,{value},9.0\n"
                    + ",5.0,17.5,9.0\n",
                    reason,
                )

    def test_row_too_short_to_hold_a_frame_time_is_an_error(self):
        self.assert_rejected(
            UNREAL_HEADER + ",5.0,16.5,9.0\n" + ",5.0\n" + ",5.0,17.5,9.0\n",
            "missing|empty|blank|short",
        )

    def test_bad_last_frame_before_the_repeated_header_is_an_error(self):
        # The file was finished properly, so this row was not cut off.
        self.assert_rejected(
            UNREAL_HEADER
            + ",5.0,16.5,9.0\n"
            + ",5.0\n"
            + UNREAL_HEADER
            + UNREAL_METADATA,
            "missing|empty|blank|short",
        )

    def test_complete_but_bad_final_row_is_an_error(self):
        for value, reason in BAD_VALUES:
            with self.subTest(value=value):
                self.assert_rejected(
                    UNREAL_HEADER + ",5.0,16.5,9.0\n" + f",5.0,{value},9.0\n",
                    reason,
                )

    def test_truncated_final_row_is_dropped(self):
        endings = {
            "before the frame time": ",5.",
            "just before the frame time": ",5.0,",
            "inside the frame time": ",5.0,1",
        }
        for place, ending in endings.items():
            with self.subTest(cut=place):
                result = self.read(
                    UNREAL_HEADER + ",5.0,16.5,9.0\n" + ",5.0,17.5,9.0\n" + ending
                )
                self.assertEqual(result, [16.5, 17.5])

    def test_truncated_final_row_does_not_hide_an_earlier_bad_row(self):
        self.assert_rejected(
            UNREAL_HEADER + ",5.0,16.5,9.0\n" + ",5.0,abc,9.0\n" + ",5.",
            "number",
        )

    def test_no_frames_is_an_error(self):
        files = {
            "header only": UNREAL_HEADER,
            "headers and metadata": UNREAL_HEADER + UNREAL_HEADER + UNREAL_METADATA,
            "only a truncated row": UNREAL_HEADER + ",5.",
        }
        for name, text in files.items():
            with self.subTest(file=name):
                self.assert_rejected(text, "no .*frame")


class ReadMangoHudTests(RecordingTestCase):
    def test_reads_frametime_not_fps_in_order(self):
        result = self.read(
            MANGO_HEAD + "62.5,16.0,40,90\n" + "25.0,40.0,41,95\n" + "125,8,42,80\n"
        )
        self.assertEqual(result, [16.0, 40.0, 8.0])
        self.assertTrue(all(type(value) is float for value in result))

    def test_columns_are_found_by_name(self):
        result = self.read(
            "os,cpu,gpu\n"
            "Ubuntu,Some CPU,Some GPU\n"
            "cpu_load,frametime,gpu_load,fps\n"
            "40,16.0,90,62.5\n"
        )
        self.assertEqual(result, [16.0])

    def test_bad_frame_time_is_an_error(self):
        for value, reason in BAD_VALUES:
            with self.subTest(value=value):
                self.assert_rejected(
                    MANGO_HEAD
                    + "62.5,16.0,40,90\n"
                    + f"62.5,{value},40,90\n"
                    + "62.5,16.0,40,90\n",
                    reason,
                )

    def test_row_too_short_to_hold_a_frame_time_is_an_error(self):
        self.assert_rejected(
            MANGO_HEAD + "62.5,16.0,40,90\n" + "62.5\n" + "62.5,16.0,40,90\n",
            "missing|empty|blank|short",
        )

    def test_complete_but_bad_final_row_is_an_error(self):
        self.assert_rejected(
            MANGO_HEAD + "62.5,16.0,40,90\n" + "62.5,abc,40,90\n", "number"
        )

    def test_truncated_final_row_is_dropped(self):
        for ending in ("62.", "62.5,", "62.5,1"):
            with self.subTest(ending=ending):
                result = self.read(
                    MANGO_HEAD + "62.5,16.0,40,90\n" + "50.0,20.0,40,90\n" + ending
                )
                self.assertEqual(result, [16.0, 20.0])

    def test_no_frames_is_an_error(self):
        for name, text in {
            "headers only": MANGO_HEAD,
            "only a truncated row": MANGO_HEAD + "62.",
        }.items():
            with self.subTest(file=name):
                self.assert_rejected(text, "no .*frame")


class UnknownFormatTests(RecordingTestCase):
    def test_unknown_format_is_an_error(self):
        files = {
            "plain text": "These are my notes.\nIt felt smooth.\n",
            "other columns": "time,speed\n1.0,2.0\n",
            "no FrameTime column": "EVENTS,GameThreadTime,GPUTime\n,5.0,9.0\n",
            "wrong capitals": "EVENTS,Frametime,GPUTime\n,16.5,9.0\n",
        }
        for name, text in files.items():
            with self.subTest(file=name):
                self.assert_rejected(text, "format|recogni")

    def test_empty_file_is_an_error(self):
        self.assert_rejected("", "format|recogni|empty|no .*frame")


class SummariseTests(unittest.TestCase):
    def test_small_recording(self):
        # 10 + 20 + 30 + 40 = 100 ms = 0.1 s, and 4 frames / 0.1 s = 40 fps.
        # The mean of the per-frame rates would be about 52 fps, which is wrong.
        # 99% of 4 is 3.96, so the 99th percentile is the 4th value.
        summary = summarise([10.0, 20.0, 30.0, 40.0])
        self.assertEqual(
            set(summary), {"frames", "seconds", "average_fps", "p99_ms", "worst_ms"}
        )
        self.assertEqual(summary["frames"], 4)
        self.assertAlmostEqual(summary["seconds"], 0.1)
        self.assertAlmostEqual(summary["average_fps"], 40.0)
        self.assertEqual(summary["p99_ms"], 40.0)
        self.assertEqual(summary["worst_ms"], 40.0)

    def test_single_frame(self):
        summary = summarise([20.0])
        self.assertEqual(summary["frames"], 1)
        self.assertAlmostEqual(summary["seconds"], 0.02)
        self.assertAlmostEqual(summary["average_fps"], 50.0)
        self.assertEqual(summary["p99_ms"], 20.0)
        self.assertEqual(summary["worst_ms"], 20.0)

    def test_p99_is_the_nearest_rank(self):
        # Frame times are 1, 2, 3 ... so the value equals its rank.
        # Rank = 99% of the count, rounded up.
        for count, expected in [
            (50, 50.0),  # 49.5
            (99, 99.0),  # 98.01
            (100, 99.0),  # 99 exactly
            (101, 100.0),  # 99.99
            (150, 149.0),  # 148.5
            (200, 198.0),  # 198 exactly
            (1000, 990.0),  # 990 exactly
        ]:
            with self.subTest(count=count):
                summary = summarise([float(n) for n in range(1, count + 1)])
                self.assertEqual(summary["p99_ms"], expected)
                self.assertEqual(summary["worst_ms"], float(count))

    def test_order_does_not_matter_and_input_is_unchanged(self):
        frames = [float(n) for n in range(100, 0, -1)]
        before = list(frames)
        summary = summarise(frames)
        self.assertEqual(summary["p99_ms"], 99.0)
        self.assertEqual(summary["worst_ms"], 100.0)
        self.assertEqual(frames, before)

    def test_empty_list_is_an_error(self):
        with self.assertRaises(ValueError):
            summarise([])


def make_summary(**changes):
    summary = {
        "frames": 5000,
        "seconds": 100.0,
        "average_fps": 50.0,
        "p99_ms": 25.0,
        "worst_ms": 80.0,
    }
    summary.update(changes)
    return summary


class JudgeTests(unittest.TestCase):
    def assert_one_reason(self, reasons):
        self.assertIsInstance(reasons, list)
        self.assertEqual(len(reasons), 1, reasons)
        self.assertIsInstance(reasons[0], str)
        self.assertTrue(reasons[0].strip())

    def test_each_limit_passes_on_or_inside_and_fails_outside(self):
        # The summary has 50 fps, p99 25 ms, worst 80 ms, 100 seconds.
        for key, inside, exact, outside in [
            ("min_average_fps", 49.9, 50, 50.1),
            ("max_p99_ms", 25.1, 25.0, 24.9),
            ("max_worst_ms", 80.1, 80.0, 79.9),
            ("min_seconds", 99.9, 100, 100.1),
        ]:
            with self.subTest(key=key):
                self.assertEqual(judge(make_summary(), {key: inside}), [])
                self.assertEqual(judge(make_summary(), {key: exact}), [])
                self.assert_one_reason(judge(make_summary(), {key: outside}))

    def test_short_recording_says_it_is_too_short(self):
        reasons = judge(make_summary(seconds=5.0), {"min_seconds": 60})
        self.assert_one_reason(reasons)
        self.assertIn("too short", reasons[0].lower())

    def test_only_a_short_recording_is_called_too_short(self):
        reasons = judge(
            make_summary(), {"min_average_fps": 60, "max_p99_ms": 20, "max_worst_ms": 70}
        )
        self.assertEqual(len(reasons), 3, reasons)
        self.assertNotIn("too short", " ".join(reasons).lower())

    def test_every_failure_is_reported(self):
        limit = {
            "min_average_fps": 60,
            "max_p99_ms": 20.0,
            "max_worst_ms": 70.0,
            "min_seconds": 120,
        }
        reasons = judge(make_summary(), limit)
        self.assertEqual(len(reasons), 4, reasons)
        self.assertEqual(len(set(reasons)), 4, reasons)

    def test_only_failed_limits_are_reported(self):
        limit = {"min_average_fps": 60, "max_p99_ms": 30.0, "min_seconds": 60}
        self.assert_one_reason(judge(make_summary(), limit))

    def test_unknown_key_is_an_error(self):
        for name, limit in {
            "alone": {"max_p95_ms": 20.0},
            "with passing limits": {"min_seconds": 60, "max_p95_ms": 20.0},
            "with failing limits": {"min_seconds": 600, "max_p95_ms": 20.0},
        }.items():
            with self.subTest(limit=name):
                with self.assertRaises(ValueError) as caught:
                    judge(make_summary(), limit)
                self.assertIn("max_p95_ms", str(caught.exception))

    def test_every_frame_time_entry_in_the_limits_file_works(self):
        limits = json.loads(LIMITS_FILE.read_text(encoding="utf-8"))
        for name in ("busy_scene", "drop", "split_screen", "steam_deck"):
            limit = limits[name]
            on_the_limit = make_summary(
                seconds=limit["min_seconds"],
                average_fps=limit.get("min_average_fps", 50.0),
                p99_ms=limit["max_p99_ms"],
                worst_ms=limit.get("max_worst_ms", 80.0),
            )
            outside = make_summary(
                seconds=limit["min_seconds"] - 1,
                average_fps=limit.get("min_average_fps", 50.0) - 1,
                p99_ms=limit["max_p99_ms"] + 1,
                worst_ms=limit.get("max_worst_ms", 80.0) + 1,
            )
            with self.subTest(entry=name):
                self.assertEqual(judge(on_the_limit, limit), [])
                self.assertEqual(len(judge(outside, limit)), len(limit))


if __name__ == "__main__":
    unittest.main()

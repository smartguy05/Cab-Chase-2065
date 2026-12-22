"""Tests for engine_test.results: keeping the seven check results and the verdict."""

import copy
import json
import os
import re
import tempfile
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from unittest import mock

import engine_test.results as results

NOW = datetime(2165, 3, 4, 5, 6, 7)
LATER = datetime(2165, 3, 5, 8, 9, 10)

CHECK_IDS = [
    "editor_stays_open",
    "busy_scene",
    "drop",
    "split_screen",
    "builds",
    "steam_deck",
    "disk",
]
PLAIN_IDS = [check for check in CHECK_IDS if check not in ("builds", "drop")]
BUILD_PARTS = ["linux_build", "linux_run", "windows_build", "windows_run"]


def empty():
    return {"engine_version": "", "checks": {}}


def entry(status="pass", **changes):
    """One stored check record, written out by hand."""
    record = {
        "status": status,
        "measured": {},
        "reasons": [],
        "note": "",
        "recorded": "2165-03-04T05:06:07",
    }
    record.update(changes)
    return record


def stored(engine_version="5.6.1", **checks):
    return {"engine_version": engine_version, "checks": checks}


def all_passed():
    return stored(**{check: entry() for check in CHECK_IDS})


def with_builds(current, **parts):
    for part, ok in parts.items():
        current = results.record_build(current, part, ok, now=NOW)
    return current


class ChecksTest(unittest.TestCase):
    def test_ids_are_the_seven_checks_in_document_order(self):
        self.assertEqual(list(results.CHECKS), CHECK_IDS)

    def test_each_check_has_its_own_description(self):
        for check, description in results.CHECKS.items():
            with self.subTest(check=check):
                self.assertIsInstance(description, str)
                self.assertTrue(description.strip())
        self.assertEqual(len(set(results.CHECKS.values())), 7)


class FileCase(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.path = self.folder / "results.json"


class LoadTest(FileCase):
    def assert_rejected(self, content):
        self.path.write_text(json.dumps(content), encoding="utf-8")
        with self.assertRaises(ValueError) as caught:
            results.load(self.path)
        self.assertIn("results.json", str(caught.exception))

    def test_missing_file_gives_empty_results(self):
        self.assertEqual(results.load(self.path), empty())
        self.assertFalse(self.path.exists())

    def test_missing_file_gives_a_fresh_dict_each_time(self):
        results.load(self.path)["checks"]["disk"] = entry()
        self.assertEqual(results.load(self.path), empty())

    def test_reads_a_valid_file(self):
        content = stored(
            busy_scene=entry("fail", measured={"p99_ms": 25.5}, reasons=["Too slow."]),
            disk=entry(measured={"free_gb": 250}, note="Main drive"),
        )
        self.path.write_text(json.dumps(content), encoding="utf-8")
        self.assertEqual(results.load(self.path), content)

    def test_text_that_is_not_json_names_the_file(self):
        for text in ("", "{not json", '{"engine_version": "5.6.1", "checks": {'):
            with self.subTest(text=text):
                self.path.write_text(text, encoding="utf-8")
                with self.assertRaises(ValueError) as caught:
                    results.load(self.path)
                self.assertIn("results.json", str(caught.exception))

    def test_bytes_that_are_not_utf8_name_the_file(self):
        self.path.write_bytes(b'{"engine_version": "\xff", "checks": {}}')
        with self.assertRaises(ValueError) as caught:
            results.load(self.path)
        self.assertIn("results.json", str(caught.exception))

    def test_wrong_overall_shape_is_rejected(self):
        bad = {
            "a list": [],
            "null": None,
            "empty object": {},
            "no checks": {"engine_version": "5.6.1"},
            "no engine version": {"checks": {}},
            "engine version is a number": {"engine_version": 5.6, "checks": {}},
            "checks is a list": {"engine_version": "5.6.1", "checks": []},
        }
        for name, content in bad.items():
            with self.subTest(name):
                self.assert_rejected(content)

    def test_record_that_is_not_an_object_is_rejected(self):
        for record in (None, "pass", []):
            with self.subTest(record=record):
                self.assert_rejected(stored(disk=record))

    def test_record_with_a_missing_field_is_rejected(self):
        for field in ("status", "measured", "reasons", "note", "recorded"):
            with self.subTest(field=field):
                record = entry()
                del record[field]
                self.assert_rejected(stored(disk=record))

    def test_record_with_a_field_of_the_wrong_type_is_rejected(self):
        bad = [
            ("measured", []),
            ("measured", None),
            ("reasons", "Too slow."),
            ("reasons", [1]),
            ("note", None),
            ("recorded", 12345),
            ("recorded", "yesterday"),
        ]
        for field, value in bad:
            with self.subTest(field=field, value=value):
                self.assert_rejected(stored(disk=entry(**{field: value})))

    def test_unknown_check_is_rejected(self):
        self.assert_rejected(stored(ray_tracing=entry()))

    def test_unknown_status_is_rejected(self):
        for status in ("maybe", "PASS", "", None, True, []):
            with self.subTest(status=status):
                self.assert_rejected(stored(disk=entry(status)))

    def test_incomplete_is_allowed_for_builds_and_drop(self):
        content = stored(
            builds=entry("incomplete", measured={"linux_build": True}),
            drop=entry("incomplete", measured={"looked_smooth": True}),
        )
        self.path.write_text(json.dumps(content), encoding="utf-8")
        self.assertEqual(results.load(self.path), content)

    def test_incomplete_is_rejected_for_every_other_check(self):
        for check in PLAIN_IDS:
            with self.subTest(check=check):
                self.assert_rejected(stored(**{check: entry("incomplete")}))


class SaveTest(FileCase):
    def test_saved_results_load_back_the_same(self):
        current = stored()
        current = results.record(
            current, "disk", reasons=[], measured={"free_gb": 250.5}, now=NOW
        )
        current = with_builds(current, linux_build=True)
        current = results.record_drop(
            current, reasons=[], measured={"p99_ms": 21.5}, now=NOW
        )
        results.save(self.path, current)
        self.assertEqual(results.load(self.path), current)

    def test_file_is_indented_utf8(self):
        current = stored(disk=entry(note="Größe \u2713"))
        results.save(self.path, current)
        text = self.path.read_bytes().decode("utf-8")
        self.assertEqual(json.loads(text), current)
        self.assertIn("Größe \u2713", text)
        self.assertRegex(text, r'(?m)^[ \t]+"engine_version"')

    def test_creates_missing_parent_folders(self):
        path = self.folder / "one" / "two" / "results.json"
        results.save(path, stored())
        self.assertEqual(json.loads(path.read_text(encoding="utf-8")), stored())

    def test_replaces_an_old_file_and_leaves_nothing_else(self):
        results.save(self.path, stored("5.5"))
        results.save(self.path, stored("5.6"))
        self.assertEqual(results.load(self.path), stored("5.6"))
        self.assertEqual(os.listdir(self.folder), ["results.json"])

    def test_moves_a_finished_temporary_file_from_the_same_folder(self):
        moves = []
        real_replace = os.replace

        def watch(source, target, **options):
            content = json.loads(Path(source).read_text(encoding="utf-8"))
            moves.append((Path(source), Path(target), content))
            return real_replace(source, target, **options)

        with mock.patch("os.replace", side_effect=watch):
            results.save(self.path, stored())
        self.assertEqual(len(moves), 1)
        source, target, content = moves[0]
        self.assertEqual(target, self.path)
        self.assertNotEqual(source, self.path)
        self.assertEqual(source.parent, self.folder)
        self.assertEqual(content, stored())

    def test_old_file_survives_when_the_save_fails(self):
        results.save(self.path, stored("5.5"))
        with mock.patch("os.replace", side_effect=OSError("disk trouble")):
            with self.assertRaises(OSError):
                results.save(self.path, stored("5.6"))
        self.assertEqual(results.load(self.path), stored("5.5"))


class RecordTest(unittest.TestCase):
    def test_no_reasons_is_a_pass(self):
        new = results.record(
            stored(), "disk", reasons=[], measured={"free_gb": 250}, note="SSD", now=NOW
        )
        self.assertEqual(
            new, stored(disk=entry("pass", measured={"free_gb": 250}, note="SSD"))
        )

    def test_any_reason_is_a_fail(self):
        new = results.record(
            stored(),
            "busy_scene",
            reasons=["Too slow.", "Too short."],
            measured={"average_fps": 41.5},
            now=NOW,
        )
        self.assertEqual(
            new,
            stored(
                busy_scene=entry(
                    "fail",
                    measured={"average_fps": 41.5},
                    reasons=["Too slow.", "Too short."],
                )
            ),
        )

    def test_works_for_every_ordinary_check(self):
        for check in PLAIN_IDS:
            with self.subTest(check=check):
                new = results.record(empty(), check, reasons=[], measured={}, now=NOW)
                self.assertEqual(new["checks"], {check: entry()})

    def test_recorded_keeps_the_time_zone(self):
        now = datetime(2165, 3, 4, 5, 6, 7, tzinfo=timezone(timedelta(hours=2)))
        new = results.record(empty(), "disk", reasons=[], measured={}, now=now)
        saved = datetime.fromisoformat(new["checks"]["disk"]["recorded"])
        self.assertEqual(saved, now)
        self.assertEqual(saved.utcoffset(), timedelta(hours=2))

    def test_does_not_change_its_input(self):
        old = stored(disk=entry("fail", reasons=["Too full."]))
        before = copy.deepcopy(old)
        measured = {"free_gb": 250}
        reasons = []
        new = results.record(old, "disk", reasons=reasons, measured=measured, now=NOW)
        self.assertIsNot(new, old)
        self.assertEqual(old, before)
        self.assertEqual(measured, {"free_gb": 250})
        self.assertEqual(reasons, [])

    def test_recording_again_replaces_only_that_record(self):
        old = stored(
            disk=entry("fail", measured={"old": 1}, reasons=["Too full."], note="old"),
            steam_deck=entry(note="keep me"),
        )
        new = results.record(old, "disk", reasons=[], measured={"free_gb": 250}, now=LATER)
        self.assertEqual(
            new,
            stored(
                disk=entry(measured={"free_gb": 250}, recorded="2165-03-05T08:09:10"),
                steam_deck=entry(note="keep me"),
            ),
        )

    def test_unknown_check_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "ray_tracing"):
            results.record(empty(), "ray_tracing", reasons=[], measured={}, now=NOW)

    def test_builds_and_drop_point_to_their_own_functions(self):
        for check, function in (("builds", "record_build"), ("drop", "record_drop")):
            for reasons in ([], ["Bad."]):
                with self.subTest(check=check, reasons=reasons):
                    with self.assertRaisesRegex(ValueError, function):
                        results.record(
                            empty(), check, reasons=reasons, measured={}, now=NOW
                        )


class RecordBuildTest(unittest.TestCase):
    def assert_names_only(self, reasons, parts):
        text = " ".join(reasons)
        self.assertEqual([part for part in BUILD_PARTS if part in text], parts)

    def test_one_good_part_is_incomplete(self):
        for part in BUILD_PARTS:
            with self.subTest(part=part):
                new = results.record_build(stored(), part, True, note="ok", now=NOW)
                builds = new["checks"]["builds"]
                self.assertEqual(builds["status"], "incomplete")
                self.assertEqual(builds["measured"], {part: True})
                self.assertEqual(builds["note"], "ok")
                self.assertEqual(builds["recorded"], "2165-03-04T05:06:07")
                self.assertEqual(new["engine_version"], "5.6.1")

    def test_three_good_parts_are_still_incomplete(self):
        new = with_builds(empty(), linux_build=True, linux_run=True, windows_build=True)
        self.assertEqual(new["checks"]["builds"]["status"], "incomplete")

    def test_four_good_parts_pass(self):
        new = with_builds(empty(), **{part: True for part in BUILD_PARTS})
        builds = new["checks"]["builds"]
        self.assertEqual(builds["status"], "pass")
        self.assertEqual(builds["measured"], {part: True for part in BUILD_PARTS})
        self.assertEqual(builds["reasons"], [])

    def test_one_bad_part_fails_even_before_the_others_are_recorded(self):
        for part in BUILD_PARTS:
            with self.subTest(part=part):
                builds = with_builds(empty(), **{part: False})["checks"]["builds"]
                self.assertEqual(builds["status"], "fail")
                self.assertEqual(builds["measured"], {part: False})
                self.assert_names_only(builds["reasons"], [part])

    def test_every_failed_part_is_named_and_no_other(self):
        new = with_builds(
            empty(),
            linux_build=True,
            linux_run=False,
            windows_build=True,
            windows_run=False,
        )
        builds = new["checks"]["builds"]
        self.assertEqual(builds["status"], "fail")
        self.assert_names_only(builds["reasons"], ["linux_run", "windows_run"])

    def test_a_later_good_part_does_not_hide_a_failure(self):
        new = with_builds(empty(), linux_build=False, windows_build=True)
        self.assertEqual(new["checks"]["builds"]["status"], "fail")

    def test_fixing_the_failed_part_clears_the_failure(self):
        failed = with_builds(
            empty(), linux_build=True, linux_run=True, windows_build=True, windows_run=False
        )
        new = results.record_build(failed, "windows_run", True, now=LATER)
        builds = new["checks"]["builds"]
        self.assertEqual(builds["status"], "pass")
        self.assertEqual(builds["reasons"], [])
        self.assertEqual(builds["recorded"], "2165-03-05T08:09:10")

    def test_unknown_part_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "mac_build"):
            results.record_build(empty(), "mac_build", True, now=NOW)

    def test_does_not_change_its_input_or_other_checks(self):
        old = with_builds(stored(disk=entry()), linux_build=True)
        before = copy.deepcopy(old)
        new = results.record_build(old, "linux_run", False, now=LATER)
        self.assertEqual(old, before)
        self.assertEqual(new["checks"]["disk"], entry())


class RecordDropTest(unittest.TestCase):
    def test_good_recording_alone_is_incomplete(self):
        new = results.record_drop(
            stored(), now=NOW, reasons=[], measured={"p99_ms": 21.5}, note="run 1"
        )
        drop = new["checks"]["drop"]
        self.assertEqual(drop["status"], "incomplete")
        self.assertEqual(drop["measured"]["recording"], {"p99_ms": 21.5, "reasons": []})
        self.assertIsNone(drop["measured"].get("looked_smooth"))
        self.assertEqual(drop["note"], "run 1")
        self.assertEqual(drop["recorded"], "2165-03-04T05:06:07")
        self.assertEqual(new["engine_version"], "5.6.1")

    def test_good_judgement_alone_is_incomplete(self):
        drop = results.record_drop(empty(), now=NOW, looked_smooth=True)["checks"]["drop"]
        self.assertEqual(drop["status"], "incomplete")
        self.assertIs(drop["measured"]["looked_smooth"], True)
        self.assertIsNone(drop["measured"].get("recording"))

    def test_both_good_halves_pass_in_either_order_or_together(self):
        recording = {"reasons": [], "measured": {"p99_ms": 21.5}}
        judgement = {"looked_smooth": True}
        orders = {
            "recording first": [recording, judgement],
            "judgement first": [judgement, recording],
            "together": [{**recording, **judgement}],
        }
        for name, calls in orders.items():
            with self.subTest(name):
                current = empty()
                for call in calls:
                    current = results.record_drop(current, now=NOW, **call)
                drop = current["checks"]["drop"]
                self.assertEqual(drop["status"], "pass")
                self.assertEqual(drop["reasons"], [])
                self.assertEqual(
                    drop["measured"],
                    {
                        "recording": {"p99_ms": 21.5, "reasons": []},
                        "looked_smooth": True,
                    },
                )

    def test_bad_recording_fails_whatever_the_judgement(self):
        for looked_smooth in (None, True):
            with self.subTest(looked_smooth=looked_smooth):
                new = results.record_drop(
                    empty(),
                    now=NOW,
                    reasons=["Worst frame was too long."],
                    measured={"worst_ms": 180.5},
                    looked_smooth=looked_smooth,
                )
                drop = new["checks"]["drop"]
                self.assertEqual(drop["status"], "fail")
                self.assertIn("Worst frame was too long.", drop["reasons"])
                self.assertEqual(
                    drop["measured"]["recording"],
                    {"worst_ms": 180.5, "reasons": ["Worst frame was too long."]},
                )

    def test_bad_judgement_fails_with_or_without_a_recording(self):
        for recording in ({}, {"reasons": [], "measured": {"p99_ms": 21.5}}):
            with self.subTest(recording=recording):
                new = results.record_drop(
                    empty(), now=NOW, looked_smooth=False, **recording
                )
                drop = new["checks"]["drop"]
                self.assertEqual(drop["status"], "fail")
                self.assertTrue(drop["reasons"])
                self.assertIs(drop["measured"]["looked_smooth"], False)

    def test_both_bad_halves_give_a_reason_each(self):
        new = results.record_drop(
            empty(), now=NOW, reasons=["Too slow."], measured={}, looked_smooth=False
        )
        drop = new["checks"]["drop"]
        self.assertEqual(drop["status"], "fail")
        self.assertIn("Too slow.", drop["reasons"])
        self.assertEqual(len(drop["reasons"]), 2)

    def test_a_good_second_half_does_not_hide_a_bad_first_half(self):
        bad_recording = results.record_drop(
            empty(), now=NOW, reasons=["Too slow."], measured={"p99_ms": 50.5}
        )
        new = results.record_drop(bad_recording, now=LATER, looked_smooth=True)
        drop = new["checks"]["drop"]
        self.assertEqual(drop["status"], "fail")
        self.assertIn("Too slow.", drop["reasons"])
        self.assertEqual(drop["recorded"], "2165-03-05T08:09:10")

        bad_judgement = results.record_drop(empty(), now=NOW, looked_smooth=False)
        new = results.record_drop(bad_judgement, now=LATER, reasons=[], measured={})
        self.assertEqual(new["checks"]["drop"]["status"], "fail")
        self.assertTrue(new["checks"]["drop"]["reasons"])

    def test_recording_a_half_again_replaces_that_half_only(self):
        old = results.record_drop(
            empty(),
            now=NOW,
            reasons=["Too slow."],
            measured={"p99_ms": 50.5},
            looked_smooth=True,
        )
        new = results.record_drop(old, now=LATER, reasons=[], measured={"worst_ms": 40.5})
        drop = new["checks"]["drop"]
        self.assertEqual(drop["status"], "pass")
        self.assertEqual(drop["reasons"], [])
        self.assertEqual(
            drop["measured"],
            {"recording": {"worst_ms": 40.5, "reasons": []}, "looked_smooth": True},
        )

    def test_a_call_with_neither_half_is_rejected(self):
        with self.assertRaises(ValueError):
            results.record_drop(empty(), now=NOW)

    def test_measurements_without_reasons_are_rejected(self):
        # Without reasons nobody has said whether the recording was good.
        with self.assertRaises(ValueError):
            results.record_drop(empty(), now=NOW, measured={"p99_ms": 21.5})

    def test_does_not_change_its_input_or_other_checks(self):
        old = results.record_drop(
            stored(disk=entry()), now=NOW, reasons=[], measured={"p99_ms": 21.5}
        )
        before = copy.deepcopy(old)
        measured = {"p99_ms": 50.5}
        new = results.record_drop(
            old, now=LATER, reasons=["Too slow."], measured=measured, looked_smooth=False
        )
        self.assertEqual(old, before)
        self.assertEqual(measured, {"p99_ms": 50.5})
        self.assertEqual(new["checks"]["disk"], entry())


class VerdictTest(unittest.TestCase):
    def test_nothing_recorded_is_incomplete(self):
        self.assertEqual(results.verdict(empty()), "incomplete")

    def test_all_seven_passed_is_a_pass(self):
        self.assertEqual(results.verdict(all_passed()), "pass")

    def test_any_one_missing_is_incomplete(self):
        for check in CHECK_IDS:
            with self.subTest(check=check):
                current = all_passed()
                del current["checks"][check]
                self.assertEqual(results.verdict(current), "incomplete")

    def test_any_one_failure_is_a_fail(self):
        for check in CHECK_IDS:
            with self.subTest(check=check):
                current = all_passed()
                current["checks"][check] = entry("fail", reasons=["Bad."])
                self.assertEqual(results.verdict(current), "fail")

    def test_one_failure_is_enough_when_the_rest_are_not_done(self):
        current = stored(
            disk=entry("fail", reasons=["Bad."]), drop=entry("incomplete")
        )
        self.assertEqual(results.verdict(current), "fail")

    def test_a_half_done_check_is_incomplete(self):
        for check in ("builds", "drop"):
            with self.subTest(check=check):
                current = all_passed()
                current["checks"][check] = entry("incomplete")
                self.assertEqual(results.verdict(current), "incomplete")


class ReportTest(unittest.TestCase):
    def rows(self, current):
        """The seven table rows by check id, each as a list of cells."""
        lines = [
            line.strip()
            for line in results.report(current).splitlines()
            if line.lstrip().startswith("|")
        ]
        self.assertEqual(len(lines), 9, "want a heading, a divider and seven rows")
        table = [re.split(r"(?<!\\)\|", line)[1:-1] for line in lines]
        self.assertEqual({len(cells) for cells in table}, {len(table[0])})
        self.assertRegex(lines[1], r"^[|\-: ]+$")
        for check, line in zip(CHECK_IDS, lines[2:]):
            self.assertTrue(self.names(line, check), f"{check} is not in row: {line}")
        return dict(zip(CHECK_IDS, table[2:]))

    def names(self, text, check):
        return check in text or results.CHECKS[check].lower() in text.lower()

    def last_line(self, current):
        return results.report(current).rstrip().splitlines()[-1]

    def assert_result(self, cells, wanted):
        found = [cell.strip(" *`").lower() for cell in cells]
        self.assertIn(wanted, found)

    def test_shows_the_engine_version(self):
        self.assertIn("5.6.1", results.report(stored("5.6.1")))

    def test_checks_without_a_record_are_not_run(self):
        for check, cells in self.rows(empty()).items():
            with self.subTest(check=check):
                self.assert_result(cells, "not run")

    def test_shows_each_result(self):
        rows = self.rows(
            stored(
                disk=entry(),
                busy_scene=entry("fail", reasons=["Bad."]),
                drop=entry("incomplete", measured={"looked_smooth": True}),
            )
        )
        self.assert_result(rows["disk"], "pass")
        self.assert_result(rows["busy_scene"], "fail")
        self.assert_result(rows["drop"], "incomplete")
        self.assert_result(rows["steam_deck"], "not run")

    def test_shows_measurements_reasons_and_notes(self):
        rows = self.rows(
            stored(
                busy_scene=entry(
                    "fail",
                    measured={"average_fps": 41.5},
                    reasons=["Too slow.", "Too short."],
                ),
                disk=entry(measured={"free_gb": 250.5}, note="Main drive"),
            )
        )
        slow = "|".join(rows["busy_scene"])
        for text in ("41.5", "Too slow.", "Too short."):
            self.assertIn(text, slow)
        disk = "|".join(rows["disk"])
        self.assertIn("250.5", disk)
        self.assertIn("Main drive", disk)

    def test_shows_measurements_from_the_drop_recording(self):
        current = results.record_drop(
            empty(),
            now=NOW,
            reasons=["Too slow."],
            measured={"p99_ms": 47.5},
            looked_smooth=True,
        )
        row = "|".join(self.rows(current)["drop"])
        self.assertIn("47.5", row)
        self.assertIn("Too slow.", row)

    def test_names_a_failed_build_part(self):
        row = "|".join(self.rows(with_builds(empty(), windows_run=False))["builds"])
        self.assertIn("windows_run", row)

    def test_escapes_pipes_in_cells(self):
        rows = self.rows(
            stored(
                disk=entry(measured={"drive": "m1|m2"}, note="n1|n2"),
                busy_scene=entry("fail", reasons=["r1|r2"]),
            )
        )
        self.assertIn(r"m1\|m2", "|".join(rows["disk"]))
        self.assertIn(r"n1\|n2", "|".join(rows["disk"]))
        self.assertIn(r"r1\|r2", "|".join(rows["busy_scene"]))

    def test_keeps_text_with_newlines_in_one_row(self):
        for newline in ("\n", "\r\n"):
            with self.subTest(newline=newline):
                rows = self.rows(
                    stored(
                        disk=entry(
                            measured={"drive": f"m1{newline}m2"}, note=f"n1{newline}n2"
                        ),
                        busy_scene=entry("fail", reasons=[f"r1{newline}r2"]),
                    )
                )
                disk = "|".join(rows["disk"])
                for text in ("m1", "m2", "n1", "n2"):
                    self.assertIn(text, disk)
                slow = "|".join(rows["busy_scene"])
                self.assertIn("r1", slow)
                self.assertIn("r2", slow)

    def test_last_line_after_a_pass(self):
        line = self.last_line(all_passed())
        self.assertIn("Unreal passes", line)
        self.assertIn("lock this version", line)
        self.assertNotIn("Godot", line)

    def test_last_line_after_a_fail_even_with_checks_to_do(self):
        line = self.last_line(stored(disk=entry("fail", reasons=["Bad."])))
        self.assertIn("Unreal failed", line)
        self.assertIn("Godot 4", line)
        self.assertNotIn("Unreal passes", line)

    def test_last_line_names_only_the_checks_still_to_do(self):
        current = all_passed()
        del current["checks"]["steam_deck"]
        current["checks"]["drop"] = entry("incomplete")
        line = self.last_line(current)
        named = [check for check in CHECK_IDS if self.names(line, check)]
        self.assertEqual(named, ["drop", "steam_deck"])
        for text in ("Unreal passes", "Unreal failed", "Godot"):
            self.assertNotIn(text, line)

    def test_last_line_names_all_seven_when_nothing_is_done(self):
        line = self.last_line(empty())
        for check in CHECK_IDS:
            with self.subTest(check=check):
                self.assertTrue(self.names(line, check))


if __name__ == "__main__":
    unittest.main()

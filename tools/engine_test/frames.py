"""Turn a frame-time recording into numbers, and judge them against a limit."""

import csv
import math
from pathlib import Path

UNREAL_COLUMN = "FrameTime"
MANGOHUD_COLUMN = "frametime"
MANGOHUD_HEADER_ROW = 2  # after the system-info header and its values


def read_frames(path):
    """Return the frame times in milliseconds, in order.

    Reads Unreal CSV profiler files and MangoHud logs. Raises ValueError if the
    file is not one of those, holds no frames, or has a bad frame time.
    """
    text = Path(path).read_text(encoding="utf-8-sig", errors="replace")
    # Each line is parsed alone, so a stray quote cannot swallow later rows.
    rows = [next(csv.reader([line]), []) for line in text.split("\n")]
    # The piece after the last line ending is empty, unless the game was killed
    # while writing it. A cut-off row is dropped even if its frame time looks
    # like a number, because "1" may be the start of "16.5".
    if not (_is_unreal_metadata(rows[-1]) or UNREAL_COLUMN in rows[-1]):
        rows.pop()

    first, end, column = _find_frames(path, rows)
    if first >= end:
        raise ValueError(f"{path}: no frames in this recording")
    return [
        _frame_time(path, number, row, column)
        for number, row in enumerate(rows[first:end], start=first + 1)
    ]


def _is_unreal_metadata(row):
    return bool(row) and row[0].startswith("[") and row[0].endswith("]")


def _find_frames(path, rows):
    """Return the first frame row, the row after the last one, and the column."""
    end = len(rows)
    if end and _is_unreal_metadata(rows[end - 1]):
        end -= 1
    if end > 1 and UNREAL_COLUMN in rows[end - 1]:
        # Columns can be added during a capture, so the header repeated at the
        # end is the right one for every row.
        return 1, end - 1, rows[end - 1].index(UNREAL_COLUMN)
    if end and UNREAL_COLUMN in rows[0]:
        return 1, end, rows[0].index(UNREAL_COLUMN)

    if len(rows) > MANGOHUD_HEADER_ROW:
        header = rows[MANGOHUD_HEADER_ROW]
        if "fps" in header and MANGOHUD_COLUMN in header:
            first = MANGOHUD_HEADER_ROW + 1
            return first, len(rows), header.index(MANGOHUD_COLUMN)

    raise ValueError(
        f"{path}: unknown format, expected an Unreal CSV profiler file "
        "or a MangoHud log"
    )


def _frame_time(path, line_number, row, column):
    where = f"{path}, line {line_number}"
    cell = row[column].strip() if column < len(row) else ""
    if not cell:
        raise ValueError(f"{where}: the frame time is missing")
    try:
        value = float(cell)
    except ValueError:
        raise ValueError(f"{where}: the frame time {cell!r} is not a number") from None
    if not math.isfinite(value):
        raise ValueError(f"{where}: the frame time {cell!r} is not finite")
    if value <= 0:
        raise ValueError(f"{where}: the frame time {cell!r} is not above zero")
    return value


def summarise(frames):
    """Return the frame count, length, average rate and slowest frame times."""
    if not frames:
        raise ValueError("There are no frames to summarise")
    count = len(frames)
    seconds = math.fsum(frames) / 1000
    p99_rank = (99 * count + 99) // 100  # 99% of the count, rounded up
    return {
        "frames": count,
        "seconds": seconds,
        "average_fps": count / seconds,
        "p99_ms": sorted(frames)[p99_rank - 1],
        "worst_ms": max(frames),
    }


# limit key -> (summary key, whether the limit is a minimum, failure message)
_CHECKS = {
    "min_average_fps": (
        "average_fps", True,
        "The average is {value:.2f} frames a second, but at least {limit} is needed",
    ),
    "max_p99_ms": (
        "p99_ms", False,
        "The 99th percentile frame took {value:.2f} ms, but at most {limit} ms is allowed",
    ),
    "max_worst_ms": (
        "worst_ms", False,
        "The worst frame took {value:.2f} ms, but at most {limit} ms is allowed",
    ),
    "min_seconds": (
        "seconds", True,
        "The recording is too short: {value:.2f} seconds, but at least {limit} is needed",
    ),
}


def judge(summary, limit):
    """Return the reasons the summary fails the limit, or an empty list."""
    unknown = sorted(set(limit) - set(_CHECKS))
    if unknown:
        raise ValueError(f"Unknown limit: {', '.join(unknown)}")
    reasons = []
    for key, allowed in limit.items():
        summary_key, is_minimum, message = _CHECKS[key]
        value = summary[summary_key]
        failed = value < allowed if is_minimum else value > allowed
        if failed:
            reasons.append(message.format(value=value, limit=allowed))
    return reasons

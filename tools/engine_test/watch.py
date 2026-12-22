"""Check 1 (the editor stays open for an hour) and check 7 (disk space).

This only looks at the process through /proc. It never signals or stops it.
"""

import shutil
import time


def free_gb(path):
    """Space an ordinary user can still use on the drive holding path."""
    return shutil.disk_usage(path).free / 1e9


def _read_stat(pid):
    """Return (state, start time) from /proc/PID/stat."""
    try:
        with open(f"/proc/{pid}/stat", "rb") as file:
            text = file.read()
    except (FileNotFoundError, ProcessLookupError):
        raise ProcessLookupError(f"There is no process {pid}.") from None
    # The name is in brackets and may itself hold spaces or brackets,
    # so count fields from the last closing bracket. Field 3 comes first.
    fields = text.rpartition(b")")[2].split()
    return fields[0].decode(), int(fields[22 - 3])


def process_start_time(pid):
    """When the process started, in clock ticks since the computer started."""
    return _read_stat(pid)[1]


def process_alive(pid, start_time=None):
    """True if the process is running and, if start_time is given, matches it."""
    try:
        state, started = _read_stat(pid)
    except ProcessLookupError:
        return False
    if state in ("Z", "X"):  # Finished, but not yet cleared away.
        return False
    return start_time is None or started == start_time


def memory_mb(pid):
    """Memory the process holds right now, or 0.0 if it has gone."""
    try:
        with open(f"/proc/{pid}/status", "rb") as file:
            for line in file:
                if line.startswith(b"VmRSS:"):
                    # Linux writes "kB" here but means 1,024 bytes.
                    return int(line.split()[1]) * 1024 / 1e6
    except (FileNotFoundError, ProcessLookupError):
        pass
    return 0.0


def watch(pid, minutes, *, poll_seconds=5, clock=time.monotonic,
          sleep=time.sleep, alive=process_alive, memory=memory_mb,
          start_time=process_start_time):
    """Watch a process until the time is up or it goes away.

    The default clock stops while the computer is suspended, so that time
    does not count.
    """
    def result(reason=""):
        return {
            "stayed_open": not reason,
            "minutes": (last_seen or 0.0) / 60,
            "peak_memory_mb": float(peak),
            "reason": reason,
        }

    last_seen = None  # Seconds into the watch.
    peak = 0.0
    not_running = f"Process {pid} was not running when the watch began."

    try:
        started = start_time(pid)
    except ProcessLookupError:
        return result(not_running)

    full_time = minutes * 60
    begin = clock()
    while True:
        # Read the clock before checking, so the last check is never early.
        elapsed = clock() - begin
        if not alive(pid, started):
            if last_seen is None:
                return result(not_running)
            return result(
                f"Process {pid} went away early. It was last seen open "
                f"{last_seen / 60:.1f} minutes into a {minutes:g} minute "
                "watch. Either it crashed or someone closed it.")
        last_seen = elapsed
        peak = max(peak, memory(pid))
        if elapsed >= full_time:
            return result()
        sleep(min(poll_seconds, full_time - elapsed))

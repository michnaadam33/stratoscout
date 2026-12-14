#!/usr/bin/env python3
"""Add real time and time from launch to the photos in the camera's log.csv.

The ESP32-CAM has no clock. Before launch, let it photograph a phone that shows the time with
seconds, then give that photo and the time seen in it:

  python3 tools/photo_times.py log.csv --ref 5/3=2026-12-20T10:15:30 \\
      --launch 2026-12-20T10:40:00 -o photo_times.csv

5/3 is boot_0005/img_00003.jpg. Times without a zone are in this computer's time zone.
The clock survives restarts but not a loss of power; after one, give another --ref for a
photo whose time is known.
"""
import argparse
import csv
import re
import sys
from datetime import datetime, timedelta, timezone

NEEDED = ("boot", "since_power_on_ms", "event", "file", "write_ms", "reset_reason")


def parse_time(text):
    try:
        return datetime.fromisoformat(text).astimezone()
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a time like 2026-12-20T10:15:30: {text}")


def parse_ref(text):
    match = re.fullmatch(r"(\d+)/(\d+)=(.+)", text)
    if not match:
        raise argparse.ArgumentTypeError(f"expected BOOT/PHOTO=TIME, got: {text}")
    return int(match[1]), int(match[2]), parse_time(match[3])


def read_photos(path):
    """Return (photos, columns, skipped lines). 'run' counts periods of unbroken power."""
    photos, skipped, run = [], 0, 0
    last_boot = last_ms = None
    with open(path, newline="", encoding="utf-8", errors="replace") as f:
        reader = csv.DictReader(line.replace("\0", "") for line in f)
        columns = reader.fieldnames or []
        missing = [c for c in NEEDED if c not in columns]
        if missing:
            sys.exit(f"{path}: missing columns {', '.join(missing)} (log from older firmware?)")
        for row in reader:
            try:
                if None in row or None in row.values():
                    raise ValueError
                boot, ms = int(row["boot"]), int(row["since_power_on_ms"])
                write_ms = int(row["write_ms"])
                number = 0
                if row["event"] == "PHOTO":
                    number = int(re.search(r"img_(\d+)\.jpg$", row["file"])[1])
            except (ValueError, TypeError):  # e.g. a line cut by a loss of power
                skipped += 1
                continue
            if last_boot is not None and boot != last_boot:
                if row["reset_reason"] == "POWERON" or ms < last_ms:
                    run += 1
            last_boot, last_ms = boot, ms
            if number:
                # The row is written after the file, so step back to the capture.
                photos.append({"row": row, "boot": boot, "number": number, "run": run,
                               "ms": ms - write_ms})
    return photos, columns, skipped


def from_launch(delta):
    seconds = round(delta.total_seconds())
    sign = "-" if seconds < 0 else "+"
    seconds = abs(seconds)
    return f"T{sign}{seconds // 3600:02}:{seconds // 60 % 60:02}:{seconds % 60:02}"


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log")
    parser.add_argument("--ref", type=parse_ref, action="append", required=True,
                        metavar="BOOT/PHOTO=TIME", help="photo with a known time; repeatable")
    parser.add_argument("--launch", type=parse_time, metavar="TIME")
    parser.add_argument("-o", "--output", help="output CSV (default: standard output)")
    args = parser.parse_args()

    photos, columns, skipped = read_photos(args.log)
    power_on = {}  # run -> real time when its clock was 0
    for boot, number, when in args.ref:
        photo = next((p for p in photos if (p["boot"], p["number"]) == (boot, number)), None)
        if photo is None:
            sys.exit(f"--ref: photo {boot}/{number} is not in the log")
        power_on.setdefault(photo["run"], when - timedelta(milliseconds=photo["ms"]))

    out = open(args.output, "w", newline="", encoding="utf-8") if args.output else sys.stdout
    writer = csv.writer(out)
    writer.writerow(["local_time", "utc_time", "from_launch", *columns])
    unknown = 0
    for p in photos:
        local = utc = launch = ""
        if p["run"] in power_on:
            when = power_on[p["run"]] + timedelta(milliseconds=p["ms"])
            local = when.astimezone().strftime("%Y-%m-%d %H:%M:%S")
            utc = when.astimezone(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
            if args.launch:
                launch = from_launch(when - args.launch)
        else:
            unknown += 1
        writer.writerow([local, utc, launch, *(p["row"][c] for c in columns)])
    if args.output:
        out.close()
    print(f"{len(photos)} photos, {unknown} without a known time, {skipped} damaged lines skipped",
          file=sys.stderr)


if __name__ == "__main__":
    main()

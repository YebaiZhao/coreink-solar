#!/usr/bin/env python3
"""Set CoreInk RTC from host local time (with UTC offset), or observe wake logs."""
import argparse
import datetime
import re
import time

import serial


def parse_tz(spec: str) -> datetime.timezone:
    if spec.upper() == "Z":
        return datetime.timezone.utc
    match = re.fullmatch(r"([+-])(\d{2}):?(\d{2})", spec)
    if not match:
        raise argparse.ArgumentTypeError("Use +HH:MM, -HH:MM, or Z (e.g. +08:00, -05:00)")
    sign = -1 if match.group(1) == "-" else 1
    hours = int(match.group(2))
    minutes = int(match.group(3))
    delta = datetime.timedelta(minutes=sign * (hours * 60 + minutes))
    if minutes > 59 or delta < datetime.timedelta(hours=-12) or delta > datetime.timedelta(hours=14):
        raise argparse.ArgumentTypeError("UTC offset must be between -12:00 and +14:00")
    return datetime.timezone(delta)


def format_offset(dt: datetime.datetime) -> str:
    offset = dt.utcoffset() or datetime.timedelta(0)
    total_min = int(offset.total_seconds() // 60)
    sign = "-" if total_min < 0 else "+"
    total_min = abs(total_min)
    return f"{sign}{total_min // 60:02d}:{total_min % 60:02d}"


parser = argparse.ArgumentParser()
parser.add_argument("port")
parser.add_argument("--set-clock", action="store_true")
parser.add_argument("--seconds", type=int, default=15)
parser.add_argument("--tz", type=parse_tz, help="Override host local UTC offset (+HH:MM, -HH:MM, Z)")
parser.add_argument("--at", help="Explicit ISO date/time for alarm validation only")
args = parser.parse_args()
local_zone = args.tz or datetime.datetime.now().astimezone().tzinfo

with serial.Serial(args.port, 115200, timeout=0.2) as device:
    device.dtr = False
    device.rts = False
    deadline = time.monotonic() + args.seconds
    last_send = 0
    synchronized = False
    while time.monotonic() < deadline:
        if args.set_clock and not synchronized and time.monotonic() - last_send >= 1:
            if args.at:
                now = datetime.datetime.fromisoformat(args.at)
                if now.tzinfo is None:
                    now = now.replace(tzinfo=local_zone)
            else:
                now = datetime.datetime.now(local_zone)
            cmd = f"{now.strftime('SET %Y-%m-%d %H:%M:%S')} {format_offset(now)}\n"
            device.write(cmd.encode("ascii"))
            last_send = time.monotonic()
        line = device.readline().decode("utf-8", errors="replace").rstrip()
        if line:
            print(datetime.datetime.now(local_zone).isoformat(timespec="seconds"), line, flush=True)
            if "TIME SET" in line:
                synchronized = True
    if args.set_clock and not synchronized:
        raise SystemExit("Clock was not acknowledged. Hold EXT and power on, then retry.")

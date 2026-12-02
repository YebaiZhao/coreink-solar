#!/usr/bin/env python3
"""Set CoreInk RTC from host time, or observe wake logs (requires pyserial)."""
import argparse
import datetime
import time

import serial

parser = argparse.ArgumentParser()
parser.add_argument("port")
parser.add_argument("--set-clock", action="store_true")
parser.add_argument("--seconds", type=int, default=15)
parser.add_argument("--at", help="Explicit local ISO date/time for alarm validation only")
args = parser.parse_args()
zone = datetime.timezone(datetime.timedelta(hours=8))

with serial.Serial(args.port, 115200, timeout=0.2) as device:
    device.dtr = False
    device.rts = False
    deadline = time.monotonic() + args.seconds
    last_send = 0
    synchronized = False
    while time.monotonic() < deadline:
        if args.set_clock and not synchronized and time.monotonic() - last_send >= 1:
            now = datetime.datetime.fromisoformat(args.at) if args.at else datetime.datetime.now(zone)
            device.write(now.strftime("SET %Y-%m-%d %H:%M:%S\n").encode("ascii"))
            last_send = time.monotonic()
        line = device.readline().decode("utf-8", errors="replace").rstrip()
        if line:
            print(datetime.datetime.now(zone).isoformat(timespec="seconds"), line, flush=True)
            if "TIME SET" in line:
                synchronized = True
    if args.set_clock and not synchronized:
        raise SystemExit("Clock was not acknowledged. Hold EXT and power on, then retry.")

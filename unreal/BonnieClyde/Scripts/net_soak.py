#!/usr/bin/env python3
"""Plays the game with six robots over a bad line and checks that nobody notices.

    python3 Scripts/net_soak.py                          six players, 100 ms, 2% loss, everything below, about 7 minutes
    python3 Scripts/net_soak.py --players 2 --only join  a short check
    python3 Scripts/net_soak.py --game path/to/BonnieClyde.exe   a packaged build instead of the editor

Scenarios, in this order (choose with --only join,late,drop,leave,crash,takeover):
    join      everybody joins by code within 90 s and sees all bodies
    late      the last player joins a minute after the others
    drop      player 2 loses the line for 12 s and gets the same character and money back
    leave     player 3 leaves politely; the place is free at once
    crash     player 4's program dies and is started again; it gets its place back
    takeover  the host's program dies; another player hosts within 45 s and the others follow

Runs under Windows, macOS and Linux. Reads the lines "BCSOAK {json}" that Source/BCOnline/Private/BCSoak.cpp writes. Exit code 0 when all is well.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROJECT = ROOT / "BonnieClyde.uproject"
LOGS = ROOT / "Saved" / "Logs"
CAST = ["clyde", "bonnie", "buck", "blanche", "dillinger", "floyd"]
SCENARIOS = ["join", "late", "drop", "leave", "crash", "takeover"]
HOSTING, JOINED = 2, 4  # EBCOnlineState


def find_editor():
    places = [os.environ.get("UE_ROOT"), "/Users/Shared/Epic Games/UE_5.8", "/Users/Shared/Epic Games/UE_5.9", r"C:\Program Files\Epic Games\UE_5.8",
              str(Path.home() / "UnrealEngine"), "/opt/UnrealEngine"]
    binaries = ["Win64/UnrealEditor.exe", "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor", "Linux/UnrealEditor"]
    for place in filter(None, places):
        for binary in binaries:
            path = Path(place) / "Engine" / "Binaries" / binary
            if path.exists():
                return path
    return None


class Robot:
    def __init__(self, number, command, options, net):
        self.number = number
        self.log = LOGS / f"bc_soak_{number}.log"
        self.log.unlink(missing_ok=True)
        self.orders = LOGS / f"bc_soak_{number}.txt"
        self.orders.write_text("")
        self.offset = 0
        self.reports = []
        self.errors = []
        self.code = ""
        self.started = time.time()
        args = command + [f"-BCUser=soak{number}", f"-BCName=Robot{number}", f"-abslog={self.log}", f"-BCOrders={self.orders}", f"-BCNet={net}",
                          "-BCBot", "-unattended", "-nosplash", "-nosound", "-nullrhi", "-log"] + options
        self.process = subprocess.Popen(args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def poll(self):
        if not self.log.exists():
            return
        with open(self.log, "rb") as handle:
            handle.seek(self.offset)
            data = handle.read()
        end = data.rfind(b"\n") + 1
        self.offset += end
        for line in data[:end].decode("utf-8", "replace").splitlines():
            found = re.search(r"BCSOAK (\{.*\})", line)
            if found:
                try:
                    report = json.loads(found.group(1))
                except ValueError:
                    continue
                report["at"] = time.time()
                self.reports.append(report)
                if report["code"]:
                    self.code = report["code"]
            elif "Fatal error" in line or "Ensure condition failed" in line or "Unhandled Exception" in line:
                self.errors.append(line.strip()[-200:])

    def order(self, text):
        with open(self.orders, "a", encoding="utf-8") as handle:
            handle.write(text + "\n")

    @property
    def last(self):
        return self.reports[-1] if self.reports else {}

    def alive(self):
        return self.process.poll() is None

    def state(self):
        return self.last.get("state", -1) if self.alive() else -1

    def kill(self):
        if self.alive():
            self.process.kill()
            self.process.wait()


class Soak:
    def __init__(self, options):
        self.options = options
        self.robots = []
        self.failures = []
        if options.game:
            self.command = [str(options.game)]
        else:
            editor = find_editor()
            if not editor:
                sys.exit("Unreal Engine 5.8 was not found. Set UE_ROOT to its folder, or use --game.")
            self.command = [str(editor), str(PROJECT), "-game"]
        self.net = f"{options.lag // 2},{options.loss},{options.jitter}"

    def poll(self):
        for robot in self.robots:
            robot.poll()

    def wait(self, text, test, seconds):
        begin = time.time()
        while time.time() - begin < seconds:
            self.poll()
            if test():
                print(f"  ok    {text} ({time.time() - begin:.0f} s)")
                return True
            time.sleep(0.5)
        self.fail(f"{text}: not within {seconds} s")
        return False

    def fail(self, text):
        print(f"  FAIL  {text}")
        self.failures.append(text)

    def check(self, text, passed):
        if passed:
            print(f"  ok    {text}")
        else:
            self.fail(text)

    def start(self, number, options):
        robot = Robot(number, self.command, options, self.net)
        self.robots.append(robot)
        return robot

    def full(self, robots, count):
        return all(r.last.get("crew") == count and r.last.get("bodies") == count and r.last.get("away") == 0 for r in robots)

    def run(self):
        wanted = self.options.only
        players = self.options.players
        LOGS.mkdir(parents=True, exist_ok=True)
        print(f"{players} players, {self.options.lag} ms, {self.options.loss}% loss")

        host = self.start(1, ["-BCHost", "-BCAccess=1"])
        if not self.wait("the host opens the world", lambda: host.state() == HOSTING and host.code, self.options.load):
            return
        print(f"  code {host.code}")
        late = "late" in wanted and players > 2
        first = players - 1 if late else players
        for number in range(2, first + 1):
            self.start(number, [f"-BCJoin={host.code}"])
            time.sleep(self.options.stagger)
        guests = self.robots[1:]
        self.wait("everybody is in and sees everybody", lambda: self.full(self.robots, first), self.options.load + 60)
        casts = [r.last.get("cast") for r in self.robots]
        self.check("nobody shares a character", len(set(casts)) == len(casts))
        self.wait("every guest holds a copy of the world", lambda: all(r.last.get("copy", 0) > 0 for r in guests), 40)

        if late:
            time.sleep(20)
            self.poll()
            self.start(players, [f"-BCJoin={host.code}"])
            self.wait("the late player sees the whole crew", lambda: self.full(self.robots, players), self.options.load + 30)

        if "drop" in wanted and players > 1:
            robot = self.robots[1]
            before = dict(robot.last)
            robot.order("drop 12")
            self.wait("the host notices the dead line and keeps the place", lambda: host.last.get("away", 0) == 1, 40)
            self.wait("the player is back", lambda: robot.state() == JOINED and host.last.get("away") == 0, 60)
            time.sleep(6)
            self.poll()
            self.check("with the same character and money", (robot.last.get("cast"), robot.last.get("money")) == (before.get("cast"), before.get("money")))

        if "leave" in wanted and players > 2:
            robot = self.robots[2]
            count = host.last.get("crew", 0)
            robot.order("BC.Online.Leave")
            self.wait("a polite goodbye frees the place at once", lambda: host.last.get("crew", 9) == count - 1 and host.last.get("away") == 0, 20)
            robot.kill()
            self.robots.remove(robot)

        if "crash" in wanted and len(self.robots) > 2:
            robot = self.robots[2]
            before = dict(robot.last)
            robot.kill()
            self.wait("the place of a dead program is kept", lambda: host.last.get("away", 0) == 1, 30)
            again = self.start(robot.number, [f"-BCJoin={host.code}"])
            self.robots.remove(robot)
            # The grace may be over before a slow computer has started the game again; the record in the save then does the same.
            self.wait("a restarted program is back", lambda: again.state() == JOINED and host.last.get("away") == 0, self.options.load + 90)
            self.wait("with the same money", lambda: again.last.get("money") == before.get("money"), 15)

        if "takeover" in wanted and players > 1:
            time.sleep(12)
            self.poll()
            before = host.last.get("generation", 1)
            left = [r for r in self.robots if r is not host and r.alive()]
            host.kill()
            begin = time.time()
            heirs = lambda: [r for r in left if r.state() == HOSTING and r.last.get("generation", 0) > before]
            if self.wait("another player is the host", lambda: len(heirs()) > 0, 45 + self.options.load / 2):
                self.wait("everybody followed", lambda: all(r.state() in (HOSTING, JOINED) for r in left) and heirs()[0].last.get("away", 0) <= 1, 90)
                self.check("exactly one host", len(heirs()) == 1)
                print(f"  the game stood still for about {time.time() - begin:.0f} s")
            host = None

        self.summary()

    def summary(self):
        print("player  jumps/min  longest cm  mean ping  in B/s  out B/s")
        for robot in self.robots:
            rows = [r for r in robot.reports if r["state"] in (HOSTING, JOINED)][4:]
            if not rows:
                continue
            minutes = max(len(rows) * 5 / 60, 0.1)
            jumps = sum(r["jumps"] for r in rows) / minutes
            mean = lambda key: sum(r[key] for r in rows) / len(rows)
            print(f"{robot.number:6}  {jumps:9.2f}  {max(r['longest'] for r in rows):10.0f}  {mean('ping'):9.0f}  {mean('in'):6.0f}  {mean('out'):7.0f}")
            if jumps > 3:
                self.fail(f"player {robot.number} is pulled about: {jumps:.1f} jumps a minute")
            if rows[-1]["state"] == JOINED and mean("in") > 40000:
                self.fail(f"player {robot.number} receives {mean('in'):.0f} bytes a second, the budget is 40000")
        for robot in self.robots:
            for error in robot.errors[:3]:
                self.fail(f"player {robot.number}: {error}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--players", type=int, default=6, choices=range(1, 7))
    parser.add_argument("--lag", type=int, default=100, help="round trip in ms")
    parser.add_argument("--loss", type=int, default=2, help="percent, each way")
    parser.add_argument("--jitter", type=int, default=10, help="ms")
    parser.add_argument("--load", type=int, default=150, help="seconds the slowest start may take")
    parser.add_argument("--stagger", type=float, default=4, help="seconds between two starts")
    parser.add_argument("--only", default=",".join(SCENARIOS))
    parser.add_argument("--game", type=Path, help="a packaged Development build")
    options = parser.parse_args()
    options.only = [name.strip() for name in options.only.split(",")]
    unknown = set(options.only) - set(SCENARIOS)
    if unknown:
        parser.error("unknown scenario: " + ", ".join(sorted(unknown)))
    soak = Soak(options)
    try:
        soak.run()
    except KeyboardInterrupt:
        soak.fail("stopped by hand")
    finally:
        for robot in soak.robots:
            robot.kill()
    print("FAILED: " + str(len(soak.failures)) if soak.failures else "ALL WELL")
    return 1 if soak.failures else 0


if __name__ == "__main__":
    sys.exit(main())

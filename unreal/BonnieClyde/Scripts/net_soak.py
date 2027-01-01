#!/usr/bin/env python3
"""Plays the game with robots over a bad line and checks that nobody notices.

    python3 Scripts/net_soak.py --players 2              two players, 80 ms, 1% loss, everything below: 15 to 25 minutes, by itself
    python3 Scripts/net_soak.py                          the same with six; needs about 40 GB of memory
    python3 Scripts/net_soak.py --players 2 --only join  a short check
    python3 Scripts/net_soak.py --game path/to/BonnieClyde.exe   a packaged Development build instead of the editor

Everything it says is also in Saved/Logs/net_soak_send_back.txt.

Scenarios, in this order (choose with --only join,world,short,...):
    lan       player 2 starts together with the host and finds the game in the list, without code or address, although the host is still loading
    version   somebody with an old copy of the game is told so in a plain sentence
    chase     somebody new joins while the police shoot at the host: on the ground, some way off
    scene     somebody new joins while the host watches a scene: not in the picture
    jail      somebody new joins while the host sits in a cell: outside in the street, and the host is still in the cell
    car       somebody new joins while the host sits in a car
    join      everybody joins by code within 90 s and sees all bodies
    late      the last player joins a minute after the others
    world     the same date, the same hour, and everybody hears the horn of the host
    short     player 2 loses the line for 10 s and plays on in the same world, without loading
    drop      player 2 loses the line for 25 s and gets the same character and money back
    leave     player 3 leaves politely; the place is free at once
    crash     player 4's program dies and is started again; it gets its place back
    reload    the host opens another game; everybody follows
    long      only with --long MINUTES: everybody walks about, the host leaves a car behind every minute and shoots; what grows is told for each hour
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
SCENARIOS = ["lan", "version", "chase", "scene", "jail", "car", "join", "late", "world", "short", "drop", "leave", "crash", "long", "reload", "takeover"]
SEND_BACK = LOGS / "net_soak_send_back.txt"
HOSTING, JOINED = 2, 4  # EBCOnlineState


def say(text):
    print(text, flush=True)
    with open(SEND_BACK, "a", encoding="utf-8") as handle:
        handle.write(text + "\n")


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
        self.extra = {}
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
            more = re.search(r"BCSOAK2 (\{.*\})", line)
            if more:
                try:
                    self.extra = json.loads(more.group(1))
                except ValueError:
                    pass
                continue
            found = re.search(r"BCSOAK (\{.*\})", line)
            if found:
                try:
                    report = json.loads(found.group(1))
                except ValueError:
                    continue
                report = {**self.extra, **report}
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
        if os.name != "nt":
            # Scripts/reporters.sh: a helper of this very program that stays behind is ended. Nobody waits for it.
            subprocess.Popen(["bash", "-c", '. "$0"; crc_after "$1" "$2"', str(Path(__file__).resolve().parent / "reporters.sh"), str(self.process.pid), str(self.log)],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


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
                say(f"  ok    {text} ({time.time() - begin:.0f} s)")
                return True
            time.sleep(0.5)
        self.fail(f"{text}: not within {seconds} s")
        return False

    def fail(self, text):
        say(f"  FAIL  {text}")
        self.failures.append(text)

    def check(self, text, passed):
        if passed:
            say(f"  ok    {text}")
        else:
            self.fail(text)

    def start(self, number, options):
        robot = Robot(number, self.command, options, self.net)
        self.robots.append(robot)
        return robot

    def rest(self, seconds):
        """Goes on reading meanwhile."""
        until = time.time() + seconds
        while time.time() < until:
            self.poll()
            time.sleep(0.5)

    def visitor(self, number, text, host, test):
        """Somebody new comes in, is looked at, and leaves again."""
        guest = self.start(number, [f"-BCJoin={host.code}"])
        # Every world of a robot is counted, and the title is the first.
        if self.wait(f"{text}: somebody new gets in", lambda: guest.state() == JOINED and guest.last.get("bodies", 0) >= 2, self.options.load + 30):
            self.rest(6)
            last = guest.last
            self.check(f"{text}: {test[0]} (at {last.get('near', -1):.0f} m, {last.get('above', 0):+.1f} m high)", test[1](last))
            self.check(f"{text}: the guest and the host know the same date", last.get("date") == host.last.get("date"))
        guest.order("BC.Online.Leave")
        self.wait(f"{text}: the place is free again", lambda: host.last.get("crew", 9) == 1, 30)
        guest.kill()
        self.robots.remove(guest)

    def states(self, wanted, host):
        """What the host may be doing when a friend comes."""
        if "version" in wanted:
            old = self.start(90, [f"-BCJoin={host.code}", "-BCVersion=0.1.0-1-5.8-00000000"])
            self.wait("an old copy of the game is told that it is older", lambda: "newer version" in old.last.get("error", "") or "made with Unreal" in old.last.get("error", ""), self.options.load)
            say(f"  the sentence: {old.last.get('error', '')}")
            old.kill()
            self.robots.remove(old)
        if "chase" in wanted:
            host.order("wanted 3")
            self.rest(6)
            self.visitor(91, "in a chase", host, ("on the ground and some way off", lambda r: r.get("near", 0) >= 10 and abs(r.get("above", 99)) < 6))
            host.order("wanted 0")
        if "scene" in wanted:
            host.order("BC.Mission.Start gv_opening")
            seen = self.wait("the host watches a scene", lambda: host.last.get("scene") == 1, 40)
            if seen:
                # Starting a program takes longer than the scene, so the scene is started again and again until somebody has come.
                guest = self.start(92, [f"-BCJoin={host.code}"])
                begin, asked = time.time(), time.time()
                while time.time() - begin < self.options.load + 30 and guest.state() != JOINED:
                    self.poll()
                    if host.last.get("scene") == 0 and time.time() - asked > 12:
                        host.order("BC.Mission.Start gv_opening")
                        asked = time.time()
                    time.sleep(0.5)
                self.check("in a scene: somebody new gets in", guest.state() == JOINED)
                self.rest(6)
                say(f"  in a scene: the guest stands {guest.last.get('near', -1):.0f} m away, the scene {'was' if host.last.get('scene') else 'was not'} still running")
                guest.order("BC.Online.Leave")
                self.wait("in a scene: the place is free again", lambda: host.last.get("crew", 9) == 1, 30)
                guest.kill()
                self.robots.remove(guest)
        if "jail" in wanted:
            host.order("wanted 3")
            self.rest(4)
            host.order("arrest")
            if self.wait("the host sits in a cell", lambda: host.last.get("custody") == 2, 60):
                self.visitor(94, "in jail", host, ("on the street outside", lambda r: r.get("near", 0) >= 12 and r.get("custody") == 0 and host.last.get("custody") == 2))
                host.order("payfine")
                self.wait("the host is free again", lambda: host.last.get("custody") == 0, 20)
            host.order("wanted 0")
            self.rest(3)
        if "car" in wanted:
            host.order("wheel")
            if self.wait("the host sits in a car", lambda: host.last.get("seated") == 1, 20):
                self.visitor(93, "beside a car", host, ("near the host", lambda r: 0 <= r.get("near", -1) < 60))
            host.order("leavecar")

    def long_run(self, host):
        minutes = self.options.long
        say(f"  a long evening: {minutes} minutes")
        begin, orders, marks = time.time(), 0, []
        while time.time() - begin < minutes * 60 and host.alive():
            self.poll()
            passed = time.time() - begin
            if passed > orders * 60:
                host.order(["steal", "leavecar", "wanted 2", "wanted 0"][orders % 4])
                orders += 1
            if passed > len(marks) * minutes * 60 / 12:
                marks.append((passed / 3600, dict(host.last)))
                last = host.last
                say(f"    {passed / 60:4.0f} min: {last.get('gb', 0):.2f} GB, {last.get('objects', 0)} objects, {last.get('actors', 0)} actors, {last.get('cars', 0)} cars, save {last.get('save', 0) / 1024:.0f} KB, "
                    f"slowest part of it {last.get('slowsave', 0) * 1000:.1f} ms, worst frame {max((r.get('worstframe', 0) for r in host.reports[-60:]), default=0):.2f} s")
            time.sleep(1)
        # The first third fills pools and loads what is near; only what comes after counts.
        marks = marks[len(marks) // 3:]
        if len(marks) > 3 and marks[-1][0] > marks[0][0]:
            hours = marks[-1][0] - marks[0][0]
            grow = lambda key: (marks[-1][1].get(key, 0) - marks[0][1].get(key, 0)) / hours
            self.check(f"memory grows by {grow('gb'):.2f} GB an hour, 0.5 is the limit", grow("gb") < 0.5)
            self.check(f"objects grow by {grow('objects'):.0f} an hour, 5000 is the limit", grow("objects") < 5000)
            self.check(f"the save grows by {grow('save') / 1024:.0f} KB an hour, 150 is the limit", grow("save") / 1024 < 150)
        self.check(f"no more than 60 cars ({host.last.get('cars', 0)})", host.last.get("cars", 0) <= 60)

    def full(self, robots, count):
        return all(r.last.get("crew") == count and r.last.get("bodies") == count and r.last.get("away") == 0 for r in robots)

    def run(self):
        wanted = self.options.only
        players = self.options.players
        say(f"{players} players, {self.options.lag} ms, {self.options.loss}% loss, {', '.join(wanted)}")

        host = self.start(1, ["-BCHost", "-BCAccess=3"])
        brother = self.start(2, ["-BCJoin=LAN"]) if "lan" in wanted and players > 1 else None
        if not self.wait("the host opens the world", lambda: host.state() == HOSTING and host.code, self.options.load):
            return
        say(f"  code {host.code}")
        if brother:
            self.wait("a game on the home network is found and joined without a code", lambda: brother.state() == JOINED and brother.last.get("code") == host.code, self.options.load)
            if any(name in wanted for name in ("version", "chase", "scene", "jail", "car")):
                brother.order("BC.Online.Leave")
                self.wait("the first guest leaves", lambda: host.last.get("crew", 9) == 1, 30)
                brother.kill()
                self.robots.remove(brother)
                brother = None
        self.states(wanted, host)
        if players > 1 and not set(wanted) - {"lan", "version", "chase", "scene", "jail", "car"}:
            self.summary()
            return
        late = "late" in wanted and players > 2
        first = players - 1 if late else players
        for number in range(3 if brother else 2, first + 1):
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

        if "world" in wanted and players > 1:
            guests = [r for r in self.robots if r is not host]
            self.check("everybody has the same date", len({r.last.get("date") for r in self.robots}) == 1)
            hours = [r.last.get("hour", 0) for r in self.robots]
            self.check(f"and the same hour ({min(hours):.2f} to {max(hours):.2f})", max(hours) - min(hours) < 0.35 or max(hours) - min(hours) > 23.6)
            host.order("wheel")
            if self.wait("the host sits in a car", lambda: host.last.get("seated") == 1, 20):
                self.rest(4)
                heard = {r.number: r.last.get("horns", 0) for r in self.robots}
                host.order("horn")
                self.wait("everybody hears the horn", lambda: all(r.last.get("horns", 0) > heard[r.number] for r in self.robots), 20)
                host.order("leavecar")

        if "short" in wanted and players > 1:
            robot = [r for r in self.robots if r is not host][0]
            before = dict(robot.last)
            seen = len(host.reports)
            robot.order("drop 10")
            self.rest(20)
            self.check("ten seconds without a line: the guest stays in the same world, nothing is loaded", robot.last.get("worlds") == before.get("worlds") and robot.state() == JOINED)
            self.check(f"and the line lives again (last word {robot.last.get('silence', 99):.1f} s ago)", robot.last.get("silence", 99) < 2)
            self.check("and the host never gave the place away", all(r.get("away", 1) == 0 for r in host.reports[seen:]))
            self.rest(10)

        if "drop" in wanted and players > 1:
            robot = [r for r in self.robots if r is not host][0]
            before = dict(robot.last)
            robot.order("drop 25")
            self.wait("the host notices the dead line and keeps the place", lambda: host.last.get("away", 0) == 1, 40)
            self.wait("the player is back", lambda: robot.state() == JOINED and host.last.get("away") == 0, 60 + self.options.load / 2)
            self.rest(6)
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

        if self.options.long > 0 and "long" in wanted:
            self.long_run(host)

        if "reload" in wanted and players > 1:
            count = len(self.robots)
            worlds = host.last.get("worlds", 1)
            host.order("BC.Online.Host 3")
            self.wait("the host opens another game", lambda: host.last.get("worlds", 0) > worlds and host.state() == HOSTING, self.options.load)
            self.wait("everybody followed the host into it", lambda: self.full(self.robots, count), self.options.load + 30)

        if "takeover" in wanted and players > 1:
            self.rest(12)
            before = host.last.get("generation", 1)
            left = [r for r in self.robots if r is not host and r.alive()]
            host.kill()
            begin = time.time()
            heirs = lambda: [r for r in left if r.state() == HOSTING and r.last.get("generation", 0) > before]
            if self.wait("another player is the host", lambda: len(heirs()) > 0, 45 + self.options.load / 2):
                self.wait("everybody followed", lambda: all(r.state() in (HOSTING, JOINED) for r in left) and heirs()[0].last.get("away", 0) <= 1, 90)
                self.check("exactly one host", len(heirs()) == 1)
                say(f"  the game stood still for about {time.time() - begin:.0f} s")
            host = None

        self.summary()

    def summary(self):
        say("player  jumps/min  longest cm  mean ping  in B/s  out B/s  worst frame s")
        for robot in self.robots:
            rows = [r for r in robot.reports if r["state"] in (HOSTING, JOINED)][4:]
            if not rows:
                continue
            minutes = max(len(rows) * 5 / 60, 0.1)
            jumps = sum(r["jumps"] for r in rows) / minutes
            mean = lambda key: sum(r[key] for r in rows) / len(rows)
            say(f"{robot.number:6}  {jumps:9.2f}  {max(r['longest'] for r in rows):10.0f}  {mean('ping'):9.0f}  {mean('in'):6.0f}  {mean('out'):7.0f}  {max(r['worstframe'] for r in rows):13.2f}")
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
    parser.add_argument("--lag", type=int, default=80, help="round trip in ms")
    parser.add_argument("--loss", type=int, default=1, help="percent, each way")
    parser.add_argument("--jitter", type=int, default=10, help="ms")
    parser.add_argument("--load", type=int, default=150, help="seconds the slowest start may take")
    parser.add_argument("--stagger", type=float, default=4, help="seconds between two starts")
    parser.add_argument("--only", default=",".join(SCENARIOS))
    parser.add_argument("--long", type=float, default=0, help="minutes of the scenario long, for example 240")
    parser.add_argument("--game", type=Path, help="a packaged Development build")
    options = parser.parse_args()
    options.only = [name.strip() for name in options.only.split(",")]
    unknown = set(options.only) - set(SCENARIOS)
    if unknown:
        parser.error("unknown scenario: " + ", ".join(sorted(unknown)))
    LOGS.mkdir(parents=True, exist_ok=True)
    SEND_BACK.write_text("")
    soak = Soak(options)
    try:
        soak.run()
    except KeyboardInterrupt:
        soak.fail("stopped by hand")
    finally:
        for robot in soak.robots:
            robot.kill()
    say("FAILED: " + str(len(soak.failures)) if soak.failures else "ALL WELL")
    return 1 if soak.failures else 0


if __name__ == "__main__":
    sys.exit(main())

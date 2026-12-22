#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 robotdevl1
"""Drives a case in Supermodel along a line recorded in ours: core's vpad.py
(its options, a virtual pad) with the wheel and pedals worked out from the
car's place, read from the memory of the Supermodel it started.

  sm_drive.py LINE LOG [vpad.py's options] -- ./supermodel ...

LINE: siren603_headless --record-line. LOG gets, every 60 frames, "FRAME: METRES
m at LINE-INDEX health H off M m KM/H"; LINE-INDEX + 2790 is our frame at the
same place (sm_pairs.sh puts the pictures side by side). The steering is
src/drive.h's (Driver::along); the addresses are in program_map.csv.
"""
import math, os, re, struct, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../core/tools/dev"))
import vpad

FROM = 2790          # our frame of the line's first point
SEARCH = 2600        # the car's memory looked for from here: a search takes ~1 s
HEALTH, CAR_X, CAR_Z, SPEED, FWD_X, FWD_Z, LEFT = 0x2AC120, 0x2AC194, 0x2AC19C, 0x2AC1E0, 0x2AC1FC, 0x2AC204, 0x3B44C8
MARK = 0x2AC208      # 2108, 300, 300, 300, 300: five floats beside the car's place


class Driver:
    def __init__(self, line, log):
        self.line = [tuple(map(float, l.split())) for l in open(line)]
        self.log = open(log, "w")
        self.mem, self.base, self.end = None, 0, "<"
        self.at, self.worst, self.next_search, self.next_say, self.done = 0, 0.0, 0, 0, False

    def say(self, s): print(s, file=self.log, flush=True)

    def get(self, a, kind="f"):
        self.mem.seek(self.base + a)
        return struct.unpack(self.end + kind, self.mem.read(4))[0]

    def search(self):
        pids = subprocess.run(["pgrep", "-x", "supermodel"], capture_output=True, text=True).stdout.split()
        if not pids: return
        mem = open(f"/proc/{pids[-1]}/mem", "rb", 0)
        for l in open(f"/proc/{pids[-1]}/maps"):
            a, b, rights = re.match(r"(\w+)-(\w+) (\S+)", l).groups()
            a, b = int(a, 16), int(b, 16)
            if "rw" not in rights or not 0x700000 < b - a < 0x20000000 or "/dev/" in l: continue
            try: mem.seek(a); data = mem.read(b - a)
            except OSError: continue
            for end in "<>":
                pat = struct.pack(end + "5f", 2108, 300, 300, 300, 300)
                i = data.find(pat)
                while i >= 0:
                    self.mem, self.base, self.end = mem, a + i - MARK, end
                    try:
                        if abs(math.hypot(self.get(FWD_X), self.get(FWD_Z)) - 1) < 0.05: return
                    except OSError: pass
                    self.mem = None
                    i = data.find(pat, i + 4)

    def pad(self, f):
        """the pad at frame f: buttons, wheel -1..1, pedals (-1 gas, 1 brake); None: the script's"""
        if f < SEARCH: return None
        if self.done: return set(), 0.0, 0.0
        waiting = (set(), 0.0, -1.0 if f > FROM - 40 else 0.0)
        if not self.mem:
            if f >= self.next_search:
                self.search(); self.next_search = f + 60
                self.say(f"{f:.0f} search: {'found' if self.mem else 'not found'}")
            return waiting
        if f < FROM or (self.at == 0 and self.get(SPEED) < 0.02): return waiting
        x, z, v, fx, fz = (self.get(a) for a in (CAR_X, CAR_Z, SPEED, FWD_X, FWD_Z))
        left, health = self.get(LEFT, "i"), self.get(HEALTH, "i") / 58.9
        if f > FROM + 200 and (left <= 3 or health <= 0):
            self.done = True
            self.say(f"{'arrived' if left <= 3 else 'the patient lost'} {f:.0f}, {left} m left, health {health:.1f}, at most {self.worst / 10:.1f} m off the line")
            return set(), 0.0, 0.0
        near = range(self.at, min(len(self.line), self.at + 200))
        self.at = min(near, key=lambda i: (self.line[i][0] - x) ** 2 + (self.line[i][1] - z) ** 2)
        px, pz, _, pfx, pfz, wheel = self.line[self.at]
        off = math.hypot(px - x, pz - z)
        self.worst = max(self.worst, off)
        turn = math.atan2(fx * pfz - fz * pfx, fx * pfx + fz * pfz)
        side = pfx * (pz - z) - pfz * (px - x)
        w = max(0.0, min(255.0, wheel + 200 * turn + 0.5 * side))
        want = max(1.5, self.line[min(len(self.line) - 1, self.at + 8)][2])
        if f >= self.next_say:
            self.next_say = (f // 60 + 1) * 60
            self.say(f"{f:.0f}: {left} m at {self.at} health {health:.1f} off {off / 10:.1f} m {v * 21.7:.0f} km/h")
        return set(), max(-1.0, min(1.0, (w - 128) / 127)), -1.0 if v < want + 0.12 else 1.0 if v > want + 0.6 else 0.0


if __name__ == "__main__":
    if len(sys.argv) < 4: sys.exit(__doc__)
    driver = Driver(sys.argv[1], sys.argv[2])
    del sys.argv[1:3]
    script = vpad.state_at

    def state_at(events, t, steer=None, fps=0):
        return (driver.pad(t * fps) if fps else None) or script(events, t, steer, fps)
    vpad.state_at = state_at
    vpad.main()

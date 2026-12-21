#!/usr/bin/env python3

import sys
from collections import OrderedDict
from dataclasses import dataclass
from pprint import pprint


@dataclass
class Bench:
    diffs: list[int]

    @property
    def min(self) -> int:
        return min(self.diffs)

    @property
    def max(self) -> int:
        return max(self.diffs)

    @property
    def median(self) -> int:
        self.diffs.sort()
        if len(self.diffs) % 2 == 1:
            return self.diffs[len(self.diffs) // 2]
        half_up = len(self.diffs) // 2
        a = self.diffs[half_up]
        b = self.diffs[half_up - 1]
        return (a + b) // 2

    def __str__(self):
        return f"""  median: {self.median:,}
  min: {self.min:,}
  max: {self.max:,}
  diffs: {self.diffs}"""


benches: OrderedDict[str, Bench] = OrderedDict()

while line := sys.stdin.readline():
    print(line)
    line = line.strip()
    if not line:
        continue
    diffs = [int(val) for val in sys.stdin.readline().strip().split(" ")]
    benches[line] = Bench(diffs)

for label, bench in benches.items():
    print(label)
    print(bench)

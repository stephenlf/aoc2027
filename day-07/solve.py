import sys
import os
from dataclasses import dataclass, field
import logging
from logging import debug
from pathlib import Path
from collections import Counter

instructions = {}

if os.environ.get("DEBUG"):
    logging.basicConfig(level=logging.DEBUG, format="%(message)s")


@dataclass
class Coord:
    x: float
    y: float

    @staticmethod
    def from_str(s: str) -> "Coord":
        [x, y] = s.split(",")
        return Coord(int(x), int(y))

    def __add__(self, other):
        if not isinstance(other, Coord):
            return NotImplemented
        return Coord(x=self.x + other.x, y=self.y + other.y)

    def __mul__(self, other):
        if not isinstance(other, (float, int)):
            return NotImplemented
        return Coord(x=self.x * other, y=self.y * other)


@dataclass
class Instruction:
    label: str
    children: set[str] = field(default_factory=set)


@dataclass
class Shell(Instruction): ...


@dataclass
class Exact(Instruction):
    val: Coord | None = None


@dataclass
class Relative(Instruction):
    loc: Coord | None = None
    relative_to: str | None = None


@dataclass
class Between(Instruction):
    dep_1: str | Coord | None = None
    dep_2: str | Coord | None = None


dupes = []

all_parsed = []

input = Path("data/7.solve").read_text()
for line in input.splitlines():
    instruction: Instruction
    match line.strip().split(" "):
        case [label, "is", "at", loc]:
            instruction = Exact(
                label=label,
                val=Coord.from_str(loc),
                children=instructions.get(label, Instruction(".")).children,
            )
        case [label, "is", loc, "from", relative_to]:
            relative_to_data: Instruction = instructions.get(
                relative_to, Shell(label=relative_to)
            )
            relative_to_data.children.add(label)
            instructions[relative_to] = relative_to_data
            instruction = Relative(
                label=label,
                loc=Coord.from_str(loc),
                relative_to=relative_to,
                children=instructions.get(label, Instruction(".")).children,
            )
        case [label, "is", "between", dep_1, "and", dep_2]:
            dep_1_data: Instruction = instructions.get(dep_1, Shell(label=dep_1))
            dep_1_data.children.add(label)
            instructions[dep_1] = dep_1_data
            dep_2_data: Instruction = instructions.get(dep_2, Shell(label=dep_1))
            dep_2_data.children.add(label)
            instructions[dep_2] = dep_2_data
            instruction = Between(
                label=label,
                dep_1=dep_1,
                dep_2=dep_2,
                children=instructions.get(label, Instruction(".")).children,
            )

        case _:
            label = "!"
            debug(f"Could not parse {line}")
    instructions[instruction.label] = instruction
    all_parsed.append(instruction)


def debug_instructions():
    for instruction in instructions.values():
        debug(instruction)
    debug("")


debug_instructions()


# while not isinstance(instructions["SHOVEL"], Exact):
again = True
while again:
    again = False
    for label in instructions.keys():
        instruction = instructions[label]
        if not isinstance(instruction, Exact):
            debug(f"Skipping {instruction.label}")
            continue
        for child in instruction.children:
            if isinstance(instructions[child], Exact):
                continue
            debug(f"Trickling {instruction.label} to {instruction.children}")
            child_data = instructions[child]
            if isinstance(child_data, Relative):
                again = True
                instructions[child] = Exact(
                    label=child,
                    val=instruction.val + child_data.loc,
                    children=child_data.children,
                )
                continue
            assert isinstance(child_data, Between)
            if child_data.dep_1 == label:
                child_data.dep_1 = instruction.val
            elif child_data.dep_2 == label:
                child_data.dep_2 = instruction.val
            if isinstance(child_data.dep_1, Coord) and isinstance(
                child_data.dep_2, Coord
            ):
                instructions[child] = Exact(
                    label=child,
                    val=(child_data.dep_1 + child_data.dep_2) * 0.5,
                    children=child_data.children,
                )
            again = True
        instruction.children = set()

    debug_instructions()

shovel = instructions["SHOVEL"].val
print(f"Part 1: {shovel.x},{shovel.y}")

dupes = [
    label
    for label, count in Counter(instruction.label for instruction in all_parsed).items()
    if count > 1
]

soe = [instruction for instruction in all_parsed if instruction.label in dupes]


def simplify():
    for i in range(len(soe)):
        e = soe[i]
        if isinstance(instructions[e.label], Exact):
            debug(f"Already calculated {e.label}")
            soe[i] = instructions[e.label]
            continue
        if isinstance(e, Relative) and isinstance(instructions[e.relative_to], Exact):
            debug(f"Simplifying {e}")
            soe[i] = Exact(label=e.label, val=e.loc + instructions[e.relative_to].val)
            instructions[e.label] = soe[i]
        if (
            isinstance(e, Between)
            and not isinstance(e.dep_1, Coord)
            and isinstance(instructions[e.dep_1], Exact)
        ):
            debug(f"Simplify {e} dep_1")
            e.dep_1 = instructions[e.dep_1].val
        if (
            isinstance(e, Between)
            and not isinstance(e.dep_2, Coord)
            and isinstance(instructions[e.dep_2], Exact)
        ):
            debug(f"Simplify {e} dep_2")
            e.dep_2 = instructions[e.dep_2].val
        if (
            isinstance(e, Between)
            and isinstance(e.dep_1, Coord)
            and isinstance(e.dep_2, Coord)
        ):
            debug(f"Resolving {e}")
            soe[i] = Exact(val=(e.dep_1 + e.dep_2) * 0.5, label=e.label)
            instructions[e.label] = soe[i]


simplify()
soe_labels = [e.label for e in soe]
for instruction in instructions:
    instructions[instruction].children = set()
all_instructions = list(instructions.values()) + soe

tree = []
scan_queue = {"X"}
already_scanned = set()
while len(scan_queue) > 0:
    debug(f"Scanning for {scan_queue}")
    to_scan = scan_queue.pop()
    already_scanned.add(to_scan)
    for inst in all_instructions:
        if not (
            inst.label == to_scan
            or (isinstance(inst, Relative) and inst.relative_to == to_scan)
            or (
                isinstance(inst, Between)
                and (inst.dep_1 == to_scan or inst.dep_2 == to_scan)
            )
        ):
            continue
        debug(f"Found dependency: {inst}, {type(inst)=}")
        tree.append(inst)
        if inst.label not in already_scanned:
            scan_queue.add(inst.label)
        if isinstance(inst, Relative) and inst.relative_to not in already_scanned:
            scan_queue.add(inst.relative_to)
        if (
            isinstance(inst, Between)
            and isinstance(inst.dep_1, str)
            and inst.dep_1 not in already_scanned
        ):
            scan_queue.add(inst.dep_1)
        if (
            isinstance(inst, Between)
            and isinstance(inst.dep_2, str)
            and inst.dep_2 not in already_scanned
        ):
            scan_queue.add(inst.dep_2)

already_printed = set()
for inst in tree:
    if id(inst) in already_printed:
        continue
    print(inst)
    already_printed.add(id(inst))

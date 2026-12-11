import sys
import os
from dataclasses import dataclass, field
import logging
from logging import debug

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


for line in sys.stdin.readlines():
    match line.strip().split(" "):
        case [label, "is", "at", loc]:
            instructions[label] = Exact(
                label=label,
                val=Coord.from_str(loc),
                children=instructions.get(label, Instruction(".")).children,
            )
        case [label, "is", loc, "from", relative_to]:
            relative_to_data: Instruction = instructions.get(
                relative_to, Instruction(label=relative_to)
            )
            relative_to_data.children.add(label)
            instructions[relative_to] = relative_to_data
            instructions[label] = Relative(
                label=label,
                loc=Coord.from_str(loc),
                relative_to=relative_to,
                children=instructions.get(label, Instruction(".")).children,
            )
        case [label, "is", "between", dep_1, "and", dep_2]:
            dep_1_data: Instruction = instructions.get(dep_1, Instruction(label=dep_1))
            dep_1_data.children.add(label)
            instructions[dep_1] = dep_1_data
            dep_2_data: Instruction = instructions.get(dep_2, Instruction(label=dep_1))
            dep_2_data.children.add(label)
            instructions[dep_2] = dep_2_data
            instructions[label] = Between(
                label=label,
                dep_1=dep_1,
                dep_2=dep_2,
                children=instructions.get(label, Instruction(".")).children,
            )

        case _:
            debug(f"Could not parse {line}")


def debug_instructions():
    for instruction in instructions.values():
        debug(instruction)
    debug("")


debug_instructions()

while not isinstance(instructions["SHOVEL"], Exact):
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
        instruction.children = set()

    debug_instructions()

shovel = instructions["SHOVEL"].val
print(f"{shovel.x},{shovel.y}")

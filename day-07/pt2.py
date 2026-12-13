from abc import abstractmethod
from pathlib import Path
import argparse
from dataclasses import dataclass, field
from typing import NamedTuple, Protocol, Literal
from itertools import permutations
import numpy as np
import sympy as sp
import pickle

type Var = str


class Coord(NamedTuple):
    x: float
    y: float


def to_coord(s: str) -> Coord:
    [x, y] = s.split(",")
    return Coord(float(x), float(y))


input = Path("./data/7.solve").read_text()


@dataclass(frozen=True)
class Exact:
    var: Var
    pos: Coord


@dataclass(frozen=True)
class Relative:
    var: Var
    rel: Var
    off: Coord


@dataclass(frozen=True)
class Between:
    var: Var
    a: Var
    b: Var


type Statement = Exact | Relative | Between


def get_deps(statement: Statement) -> tuple[str, ...]:
    match statement:
        case Exact(var, _):
            return (var,)
        case Relative(var, rel, _):
            return (var, rel)
        case Between(var, a, b):
            return (var, a, b)


# Match all statements. The sum of all expressions in each statement is 0
@dataclass
class DepTree:
    data: dict[str, set[str]] = field(default_factory=dict)

    def load_dep(self, a: str, b: str):
        if a in self.data:
            self.data[a].add(b)
        else:
            self.data[a] = {b}


statements: list[Statement] = []
dep_tree = DepTree()

for line in input.splitlines():
    match line.strip().split():
        case [var, "is", "at", pos]:
            statement = Exact(var=var, pos=to_coord(pos))
            statements.append(statement)
        case [var, "is", "between", a, "and", b]:
            statement = Between(var=var, a=a, b=b)
            statements.append(statement)
            for permutation in permutations([var, a, b], 2):
                dep_tree.load_dep(*permutation)
        case [var, "is", off, "from", rel]:
            statement = Relative(var=var, off=to_coord(off), rel=rel)
            statements.append(statement)
            dep_tree.load_dep(var, rel)
            dep_tree.load_dep(rel, var)
        case _:
            print(f"Didn't match {line}")


x_deps: set[str] = set()
scan_queue: set[str] = {"X"}

while len(scan_queue) > 0:
    to_scan = scan_queue.pop()
    x_deps.add(to_scan)
    for dep in dep_tree.data[to_scan]:
        if dep in x_deps:
            # Already scanned
            continue
        scan_queue.add(dep)

idxs = sorted(x_deps)

matrix: list[list[float | Coord | None]] = []

for statement in statements:
    if not any(dep in x_deps for dep in get_deps(statement)):
        continue
    row: list[None | Coord | float] = [None for _ in range(len(idxs) + 1)]
    match statement:
        case Exact(var, pos):
            row[idxs.index(var)] = -1.0
            row[-1] = pos
        case Relative(var, rel, off):
            row[idxs.index(var)] = -1.0
            row[idxs.index(rel)] = 1.0
            row[-1] = off
        case Between(var, a, b):
            row[idxs.index(var)] = -1.0
            row[idxs.index(a)] = 0.5
            row[idxs.index(b)] = 0.5
    matrix.append(row)


def normalize(val: Coord | float | None, axis: Literal["x", "y"]) -> float:
    if val is None:
        return 0.0
    if isinstance(val, Coord) and axis == "x":
        return val.x
    if isinstance(val, Coord) and axis == "y":
        return val.y
    assert isinstance(val, float)
    return val


x_matrix = sp.Matrix([[normalize(val, "x") for val in row] for row in matrix])
y_matrix = sp.Matrix([[normalize(val, "y") for val in row] for row in matrix])

x_rref = x_matrix.rref()[0]
y_rref = y_matrix.rref()[0]

with open("x_rref.pkl", "wb") as file:
    pickle.dump(x_rref, file)
with open("y_rref.pkl", "wb") as file:
    pickle.dump(y_rref, file)

print(x_rref[-1])
print(y_rref[-1])

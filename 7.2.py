from dataclasses import dataclass
from typing import Protocol

import numpy as np
import sympy

from copy import deepcopy

import pickle


class Instruction(Protocol):
    label: str


@dataclass(frozen=True)
class Exact:
    label: str
    pos: tuple[float, float]


@dataclass(frozen=True)
class Relative:
    label: str
    relative_to: str
    offset: tuple[float, float]


@dataclass(frozen=True)
class Between1:
    label: str
    a: str
    b: tuple[float, float]


@dataclass(frozen=True)
class Between2:
    label: str
    a: str
    b: str


with open("solved", "r") as input:
    instructions: list[Instruction] = []
    for line in input:
        fields = (
            field.removesuffix(",")
            for field in line.strip()
            .removeprefix("Instruction(")
            .removesuffix("),")
            .replace("'", "")
            .split()
        )
        fields = dict(tuple(field.split("=")) for field in fields)
        if "pos" in fields:
            fields["pos"] = tuple(
                float(val)
                for val in fields["pos"].removeprefix("(").removesuffix(")").split(",")
            )
        if "offset" in fields:
            fields["offset"] = tuple(
                float(val)
                for val in fields["offset"]
                .removeprefix("(")
                .removesuffix(")")
                .split(",")
            )
        if fields["type"] == "EXACT":
            del fields["type"]
            instructions.append(Exact(**fields))
        elif fields["type"] == "RELATIVE":
            instructions.append(
                Relative(
                    label=fields["label"],
                    relative_to=fields["relativeTo"],
                    offset=fields["offset"],
                )
            )
        elif fields["type"] == "BETWEEN1":
            del fields["type"]
            fields["b"] = tuple(
                float(val)
                for val in fields["b"]
                .strip()
                .removesuffix(")")
                .removeprefix("(")
                .split(",")
            )
            instructions.append(Between1(**fields))
        elif fields["type"] == "BETWEEN2":
            del fields["type"]
            instructions.append(Between2(**fields))

processing_queue = ["X"]
x_dependencies = ["X"]
relevant_instructions: set[Instruction] = set()


def register_to_process(label: str):
    if label in x_dependencies:
        return
    processing_queue.append(label)
    x_dependencies.append(label)


def get_dependencies(instruction: Instruction):
    register_to_process(instruction.label)
    relevant_instructions.add(instruction)
    if isinstance(instruction, (Relative)):
        register_to_process(instruction.relative_to)
    elif isinstance(instruction, (Between1)):
        register_to_process(instruction.a)
    elif isinstance(instruction, (Between2)):
        register_to_process(instruction.a)
        register_to_process(instruction.b)


while len(processing_queue) > 0:
    to_process = processing_queue.pop()
    for instruction in instructions:
        if (
            instruction.label == to_process
            or (
                isinstance(instruction, (Relative))
                and instruction.relative_to == to_process
            )
            or (isinstance(instruction, (Between1)) and instruction.b == to_process)
            or (
                isinstance(instruction, (Between2))
                and (instruction.a == to_process or instruction.b == to_process)
            )
        ):
            get_dependencies(instruction)

    print(f"{processing_queue=}")

for instruction in relevant_instructions:
    print(instruction)

labels = ["const"]


def get_label_index(label: str) -> int:
    if label in labels:
        return labels.index(label)
    labels.append(label)
    return len(labels) - 1


matrix = [[None for _ in range(1024)] for _ in range(len(relevant_instructions))]
matrix_height = 0

for instruction in relevant_instructions:
    print(instruction)
    row = matrix[matrix_height]
    matrix_height += 1
    label_index = get_label_index(instruction.label)
    row[label_index] = -1
    if isinstance(instruction, Exact):
        row[0] = instruction.pos
    elif isinstance(instruction, Relative):
        relative_to_index = get_label_index(instruction.relative_to)
        row[0] = instruction.offset
        row[relative_to_index] = 1
    elif isinstance(instruction, Between1):
        b_index = get_label_index(instruction.a)
        x, y = instruction.b
        row[0] = (x / 2, y / 2)
        row[b_index] = 0.5
    elif isinstance(instruction, Between2):
        a_index = get_label_index(instruction.a)
        b_index = get_label_index(instruction.b)
        row[a_index] = 0.5
        row[b_index] = 0.5


matrix = [row[1:] + row[:1] for row in matrix]
labels = labels[1:] + labels[:1]


x_matrix = deepcopy(matrix)
for row in x_matrix:
    if row[-1] is None:
        continue
    row[-1] = row[-1][0]
x_matrix = np.array(x_matrix)
x_matrix = np.where(x_matrix == None, 0, x_matrix).astype(float)
x_coefficients = x_matrix[:, :-1]
x_constant = np.array(x_matrix[:, -1])
print(x_coefficients)
print(x_coefficients.shape)
x_reduced, pivot_columns = sympy.Matrix(x_coefficients).rref()
with open("x_reduced.pkl", "wb") as file:
    pickle.dump(x_reduced, file)

breakpoint()


def solve(val: str):
    index = get_label_index(val)
    for row in x_reduced.tolist():
        if abs(row[index]) == 1:
            print("x: ", row[index], row[-1])


y_matrix = deepcopy(matrix)
for row in y_matrix:
    if row[-1] is None:
        continue
    row[-1] = row[-1][0]

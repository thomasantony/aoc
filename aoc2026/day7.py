import re
from typing import Dict, List, Tuple, Optional
from enum import Enum
from dataclasses import dataclass
import collections as cl
import numpy as np


class OpKind(Enum):
    Undefined = 0
    AbsPos = 1
    RelPos = 2
    Between = 3


@dataclass(frozen=True)
class Instruction:
    subject: str
    kind: OpKind
    pos: Optional[Tuple[int, int]] = None
    target: Optional[str] = None
    target2: Optional[str] = None

    @property
    def variables(self) -> tuple[str, ...]:
        return tuple(
            v for v in (self.subject, self.target, self.target2) if v is not None
        )


REGEX_LIST = {
    OpKind.AbsPos: re.compile(r"([A-Z]+) is at ([\d+-]+),([\d+-]+)"),
    OpKind.RelPos: re.compile(r"([A-Z]+) is ([\d+-]+),([\d+-]+) from ([A-Z]+)"),
    OpKind.Between: re.compile(r"([A-Z]+) is between ([A-Z]+) and ([A-Z]+)"),
}


instructions: Dict[str, List[Instruction]] = cl.defaultdict(list)

def parse_line(line: str):
    found = False
    for kind, regex in REGEX_LIST.items():
        match = regex.prefixmatch(line)
        if not match:
            continue
        found = True
        name = match.group(1)
        if kind == OpKind.AbsPos:
            inst = Instruction(
                name,
                kind,
                pos = (int(match.group(2)), int(match.group(3))),
            )

        elif kind == OpKind.RelPos:
            inst = Instruction(
                name,
                kind,
                pos = (int(match.group(2)), int(match.group(3))),
                target = match.group(4),
            )
        else:
            inst = Instruction(
                name,
                kind,
                target = match.group(2),
                target2 = match.group(3),
            )

        for var in inst.variables:
            instructions[var].append(inst)
        break


    if not found:
        raise RuntimeError("Could not parse line:", line)



def solve_for_position(inst_list: List[Instruction], variables: List[str]) -> Dict[str, Tuple[int, int]]:
    """Returns A and b"""
    # column index by name
    items = dict(enumerate(sorted(set(variables))))
    item_indices = {name: idx for idx, name in items.items()}

    A = np.zeros((len(inst_list), len(items)))
    b = np.zeros((len(inst_list), 2))  # x and y coords

    for row, inst in enumerate(inst_list):
        if inst.kind == OpKind.AbsPos:
            A[row][item_indices[inst.subject]] = 1.0
            b[row] = inst.pos
        elif inst.kind == OpKind.RelPos:
            A[row][item_indices[inst.subject]] = 1.0
            A[row][item_indices[inst.target]] = -1.0
            b[row] = inst.pos
        elif inst.kind == OpKind.Between:
            A[row][item_indices[inst.subject]] = 1.0
            A[row][item_indices[inst.target]] = -0.5
            A[row][item_indices[inst.target2]] = -0.5
            b[row] = (0., 0.)

    sol, _, _, _ = np.linalg.lstsq(A, b)
    
    return {
        name: tuple([round(i) for i in pos])
        for ((_, name), pos) in zip(items.items(), sol)
    }


def traverse(q: str):
    queue = [q]

    relevant: set[Instruction] = set()
    seen = {q}
    while queue:
        item = queue.pop()
        for inst in instructions[item]:
            if inst in relevant:
                continue
            relevant.add(inst)
            for var in inst.variables:
                if var in seen:
                    continue
                seen.add(var)
                queue.append(var)

    return relevant, seen


def query(q: str):
    relevant, variables = traverse(q)
    sol = solve_for_position(relevant, variables)
    return sol[q]


def main():
    example = """A is at 10606,13707
B is +17,-161 from A
C is -91,+60 from D
E is at 10379,13888
G is +0,-0 from H
SHOVEL is between F and C
F is at 9960,13817
D is between E and B
"""
    for line in example.splitlines():
        parse_line(line)
    assert(query("SHOVEL") == (10185,13797))

    instructions.clear()
    with open("day7.txt", "r", encoding="utf-8") as f:
        for line in f:
            parse_line(line)

    print('Part 1:', query("SHOVEL"))
    print('Part 2:', query("X"))


if __name__ == '__main__':
    main()

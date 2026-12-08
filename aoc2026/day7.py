import collections as cl
from dataclasses import dataclass
import re
import numpy as np


@dataclass(frozen=True)
class AbsPos:
    subject: str
    pos: tuple[int, int]

    @property
    def variables(self) -> tuple[str, ...]:
        return (self.subject,)


@dataclass(frozen=True)
class RelPos:
    subject: str
    pos: tuple[int, int]
    target: str

    @property
    def variables(self) -> tuple[str, ...]:
        return (self.subject, self.target)


@dataclass(frozen=True)
class Between:
    subject: str
    target: str
    target2: str

    @property
    def variables(self) -> tuple[str, ...]:
        return (self.subject, self.target, self.target2)


Instruction = AbsPos | RelPos | Between

ABS_RE = re.compile(r"([A-Z]+) is at ([\d+-]+),([\d+-]+)")
REL_RE = re.compile(r"([A-Z]+) is ([\d+-]+),([\d+-]+) from ([A-Z]+)")
BETWEEN_RE = re.compile(r"([A-Z]+) is between ([A-Z]+) and ([A-Z]+)")

instructions: dict[str, list[Instruction]] = cl.defaultdict(list)


def parse_line(line: str) -> None:
    inst: Instruction
    if m := ABS_RE.match(line):
        inst = AbsPos(m.group(1), (int(m.group(2)), int(m.group(3))))
    elif m := REL_RE.match(line):
        inst = RelPos(m.group(1), (int(m.group(2)), int(m.group(3))), m.group(4))
    elif m := BETWEEN_RE.match(line):
        inst = Between(m.group(1), m.group(2), m.group(3))
    else:
        raise RuntimeError(f"Could not parse line: {line!r}")

    for var in inst.variables:
        instructions[var].append(inst)


def solve_for_position(
    inst_list: set[Instruction], variables: set[str]
) -> dict[str, tuple[int, int]]:
    """Solve linear system Ax = b for all variable coordinates."""
    # column index by name
    items = dict(enumerate(sorted(variables)))
    item_indices = {name: idx for idx, name in items.items()}

    A = np.zeros((len(inst_list), len(items)))
    b = np.zeros((len(inst_list), 2))  # x and y coords

    for row, inst in enumerate(inst_list):
        match inst:
            case AbsPos(subject, pos):
                A[row, item_indices[subject]] = 1.0
                b[row] = pos
            case RelPos(subject, pos, target):
                A[row, item_indices[subject]] = 1.0
                A[row, item_indices[target]] = -1.0
                b[row] = pos
            case Between(subject, target, target2):
                A[row, item_indices[subject]] = 1.0
                A[row, item_indices[target]] = -0.5
                A[row, item_indices[target2]] = -0.5
                b[row] = (0.0, 0.0)

    sol, _, _, _ = np.linalg.lstsq(A, b, rcond=None)

    return {
        name: (round(float(pos[0])), round(float(pos[1])))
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

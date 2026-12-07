from typing import List, Optional
from dataclasses import dataclass
from enum import Enum
from collections.abc import Iterator


class ActionKind(Enum):
    APPEND = 1
    MUL = 2
    DIV = 3
    REPLACE = 4
    OCT = 5
    BKSP = 6


@dataclass
class Node:
    val: int

    def is_valid(self):
        return self.val < 10000

    def __hash__(self):
        return self.val


@dataclass
class Action:
    """Represents the action performed by a button"""

    kind: ActionKind
    op1: Optional[int] = None
    op2: Optional[int] = None

    def apply(self, val: int) -> int:
        """Applies the given action to an integer value"""
        if self.kind == ActionKind.APPEND:
            assert self.op1 is not None
            return val * 10 + self.op1
        elif self.kind == ActionKind.MUL:
            assert self.op1 is not None
            return val * self.op1
        elif self.kind == ActionKind.DIV:
            assert self.op1 is not None
            return val // self.op1
        elif self.kind == ActionKind.REPLACE:
            assert self.op1 is not None and self.op2 is not None
            return int(str(val).replace(str(self.op1), str(self.op2)))
        elif self.kind == ActionKind.OCT:
            return int(oct(val)[2:])
        elif self.kind == ActionKind.BKSP:
            return val // 10


def parse_actions(raw: str) -> List[Action]:
    """Parse a whitespace-separated string of button tokens into Actions."""
    actions: List[Action] = []
    for token in raw.split():
        if not (token.startswith("[") and token.endswith("]")):
            raise ValueError(f"Invalid action token: {token!r}")
        inner = token[1:-1]
        if inner == "oct":
            actions.append(Action(ActionKind.OCT))
        elif inner == "bksp":
            actions.append(Action(ActionKind.BKSP))
        elif "->" in inner:
            op1, op2 = inner.split("->", 1)
            actions.append(Action(ActionKind.REPLACE, int(op1), int(op2)))
        elif inner.startswith("*"):
            actions.append(Action(ActionKind.MUL, int(inner[1:])))
        elif inner.startswith("/"):
            actions.append(Action(ActionKind.DIV, int(inner[1:])))
        elif inner.isdigit():
            actions.append(Action(ActionKind.APPEND, int(inner)))
        else:
            raise ValueError(f"Unknown action token: {token!r}")
    return actions


def expand_node(node: Node, valid_actions: List[Action]) -> Iterator[Node]:
    for action in valid_actions:
        yield Node(action.apply(node.val))


def bfs_find_reachable(
    root: Node, valid_actions: List[Action], num_steps: int
) -> set[Node]:
    """Find all reachable nodes for the graph using breadth-first-search"""

    frontier = set([root])
    seen = set([root])

    for step in range(num_steps):
        next_frontier = set()

        for node in frontier:
            for new_node in expand_node(node, valid_actions):
                if new_node not in seen and new_node.is_valid():
                    seen.add(new_node)
                    next_frontier.add(new_node)

        # We are done if there are no more new nodes to expand
        if not next_frontier:
            break
        frontier = next_frontier
    return seen


def part1(input_actions: List[Action]) -> int:
    """Finds sum of every distinct number that can be reached using 3 button presses"""
    output = bfs_find_reachable(Node(0), input_actions, 3)
    return sum([n.val for n in output])


def part2(input_actions: List[Action]) -> int:
    """Finds sum of every distinct number that can be reached using *any number* of
    button presses"""
    output = bfs_find_reachable(Node(0), input_actions, 1000)
    return sum([n.val for n in output])


def main():
    example_actions = parse_actions("[9] [*9] [/2] [1->9] [oct] [bksp]")
    assert part1(example_actions) == 4268

    input_actions = parse_actions("[oct] [0->7] [1->9] [bksp] [*9] [/2] [4] [9] [*8]")
    part1_sol = part1(input_actions)
    print("Part 1:", part1_sol)

    assert part2(example_actions) == 35332647
    part2_sol = part2(input_actions)
    print("Part 2:", part2_sol)


if __name__ == "__main__":
    main()

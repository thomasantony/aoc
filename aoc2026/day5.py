from collections.abc import Callable, Iterator
from dataclasses import dataclass

Action = Callable[[int], int]


@dataclass
class Node:
    val: int

    def is_valid(self) -> bool:
        return self.val < 10000

    def __hash__(self) -> int:
        return self.val


def parse_action(token: str) -> Action:
    """Parse a single button token like '[*9]' into an int -> int callable."""
    if not (token.startswith("[") and token.endswith("]")):
        raise ValueError(f"Invalid action token: {token!r}")
    inner = token[1:-1]
    if inner == "oct":
        return lambda v: int(oct(v)[2:])
    if inner == "bksp":
        return lambda v: v // 10
    if "->" in inner:
        a, b = inner.split("->", 1)
        return lambda v: int(str(v).replace(a, b))
    if inner.startswith("*"):
        n = int(inner[1:])
        return lambda v: v * n
    if inner.startswith("/"):
        n = int(inner[1:])
        return lambda v: v // n
    if inner.isdigit():
        n = int(inner)
        return lambda v: v * 10 + n
    raise ValueError(f"Unknown action token: {token!r}")


def parse_actions(raw: str) -> list[Action]:
    """Parse a whitespace-separated string of button tokens into Actions."""
    return [parse_action(token) for token in raw.split()]


def expand_node(node: Node, valid_actions: list[Action]) -> Iterator[Node]:
    for action in valid_actions:
        yield Node(action(node.val))


def bfs_find_reachable(
    root: Node, valid_actions: list[Action], num_steps: int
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


def part1(input_actions: list[Action]) -> int:
    """Finds sum of every distinct number that can be reached using 3 button presses"""
    output = bfs_find_reachable(Node(0), input_actions, 3)
    return sum([n.val for n in output])


def part2(input_actions: list[Action]) -> int:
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

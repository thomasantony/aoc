from math import sqrt, ceil


def extend_seed_until(seed: str, length: int):
    """Naive algorithm"""
    i = 0
    while len(seed) < length:
        ext = seed[i : i + i + 1][::-1]
        seed = seed + ext
        i = i + 1
    return seed


def get_char_at_index(seed: str, idx: int) -> str:
    # idx is zero-based
    if idx < len(seed):
        return seed[idx]
    # Quadratic formula to find the iteration number for this index
    d = sqrt(1 - 4 * -2 * (idx - len(seed) + 1))
    n = ceil((-1 + d) / 2)

    # "local" offset of the target within the chunk added in this iteration
    local_idx = idx - n * (n + 1) / 2

    # Recursive expression for position of character before this iteration
    new_idx = int(len(seed) +  n - 2 - local_idx)
    return get_char_at_index(seed, new_idx)


def get_password(seed: str, start: int, pass_len: int):
    return "".join(get_char_at_index(seed, start + i) for i in range(pass_len))


seed = "abcde"
start = 60
length = 8
extended = extend_seed_until(seed, start + length)
example_sol = extended[start - 1 : start + length - 1]

assert example_sol == "dceacbed"
assert get_password(seed, start - 1, length) == "dceacbed"
assert get_password(seed, start + 100000000000000 - 1, length) == "edebcaac"

seed = "bckpswvt"
start = 1227
length = 16
part1_sol = get_password(seed, start - 1, length)
print("Part 1:", part1_sol)

start = 1227 + 100000000000000
part2_sol = get_password(seed, start - 1, length)
print("Part 2:", part2_sol)

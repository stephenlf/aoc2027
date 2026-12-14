import sys
from pathlib import Path
import functools
import math

input = Path(sys.argv[1]).read_text().splitlines()
seed = input[0].split()[1]
start = int(input[1].split()[2])
length = int(input[2].split()[2])


# The t-th triangular number
def tri(t: int) -> int:
    return int(t * (t + 1) / 2)


def get_span(n: int) -> int:
    """Get which span contains number n"""
    return math.ceil((math.sqrt(8 * n + 1) - 1) / 2)


# Get index of nth input character (includes seed and generated)
#
@functools.lru_cache
def index_of(N: int) -> int:
    """Get index of Nth input char. Includes seed and generated. 1-indexed"""
    seed_len = len(seed)
    if N <= seed_len:
        return N
    n = N - seed_len
    span = get_span(n)
    return index_of((2 * span) - 1 - (n - tri(span - 1)) + 1)


"""
0  1  2  3  4  |5  6  7  8  9  10 11 12 13 14 15 16 17 18 19 20
a  b  c  d  e  |0  2  1  4  3  2  6  5  4  3  8  7  6  5  4  10 9  8  7  6  5
               |_  ____  _______  __________  _____________  _________________
a  b  c  d  e  |a  c  b  e  d  c  c  a  e  d  e  b  c  a  e  c  d  e  b  c  a
"""

print("Part 1: ", "".join(seed[index_of(i) - 1] for i in range(start, start + length)))
print(
    "Part 2: ",
    "".join(
        seed[index_of(i) - 1] for i in range(10**14 + start, 10**14 + start + length)
    ),
)

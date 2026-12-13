from os import readinto
from pathlib import Path
import sys
import re
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Cost:
    up: int
    down: int
    left: int
    right: int


@dataclass
class RawRoom:
    label: str
    recurse: list[list[str]] = field(default_factory=list)
    # True is walkable
    mundane: list[list[Cost]] = field(default_factory=list)


ROOM_RE = re.compile(r'Room "(.)"')
rooms = {}
with open(Path(sys.argv[1]), "r") as file:
    curr_room: RawRoom
    for line in file.readlines():
        line = line.strip()
        if line.startswith("Room"):
            room_id = ROOM_RE.match(line).group(1)
            curr_room = RawRoom(label=room_id)
            rooms[room_id] = curr_room
        elif len(line) == 0:
            pass
        elif line[0] in (".", "#"):
            curr_room.mundane.append(
                [Cost(1, 1, 1, 1) if char == "." else Cost(0, 0, 0, 0) for char in line]
            )
        else:
            curr_room.recurse.append(list(iter(line)))

print(rooms)

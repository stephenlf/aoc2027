debug file:
  @gcc -Wal -Wextra -fsanitize=address,undefined -g {{file}}.c -o {{file}} 

build day:
  @gcc -O0 -Wall -Wextra -DDEBUG -g day-0{{day}}/main.c -fsanitize=address,undefined -o build/day-0{{day}}

build-release day:
  @gcc -O3 -DNDEBUG -g day-0{{day}}/main.c -march=native -DNDEBUG -o build/day-0{{day}}

_solve day env: (build day)
  ./build/day-0{{day}} < data/{{day}}.{{env}}

test day: (_solve day "test")

solve day: (_solve day "solve")


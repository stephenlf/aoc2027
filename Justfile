debug file:
  @gcc -Wal -Wextra -fsanitize=address,undefined -g {{file}}.c -o {{file}} 

_solve day env:
  @gcc -Wall -Wextra -g day-{{day}}/main.c -o build/day-{{day}}
  ./build/day-{{day}} < data/{{day}}.{{env}}

test day: (_solve day "test")

solve day: (_solve day "solve")


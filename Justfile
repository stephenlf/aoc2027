build file:
  @gcc -Wall -Wextra -g {{file}}.c -o {{file}}

debug file:
  @gcc -Wal -Wextra -fsanitize=address,undefined -g {{file}}.c -o {{file}} 

run file input: (build file)
  ./{{file}} < {{input}}

_solve day env:
  @gcc -Wall -Wextra -g day-{{day}}.c -o day-{{day}}
  ./day-{{day}} < data/{{day}}.{{env}}

test day: (_solve day "test")

solve day: (_solve day "solve")


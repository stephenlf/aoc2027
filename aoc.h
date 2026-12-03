#ifndef AOC_H
#define AOC_H

#include <stdio.h>
#include <stdlib.h>

#define DEBUG(...)                                                             \
  do {                                                                         \
    if (getenv("DEBUG") != NULL)                                               \
      fprintf(stderr, __VA_ARGS__);                                            \
  } while (0)

#endif

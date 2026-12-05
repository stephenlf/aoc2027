#ifndef AOC_H
#define AOC_H

#include <stdio.h>
#include <stdlib.h>

#ifdef DEBUG
#define LOG_DEBUG(...)                                                         \
  do {                                                                         \
    if (getenv("DEBUG") != NULL)                                               \
      fprintf(stderr, __VA_ARGS__);                                            \
  } while (0)
#else
#define LOG_DEBUG(...) ((void)0)
#endif
#endif

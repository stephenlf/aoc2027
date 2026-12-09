#ifndef AOC_H
#define AOC_H

#include <stdbit.h>
#include <stdint.h>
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

static inline uint32_t next_pow2(uint32_t n) {
  return n == 0 ? 1 : 1u << (32 - __builtin_clz(n));
}

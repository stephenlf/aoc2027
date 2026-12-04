#include "../aoc.h"
#include <assert.h>
#include <ctype.h>
#include <immintrin.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define LEN(a) (sizeof(a) / sizeof((a)[0]))

int hash(int c) {
  return c == '?' ? 0xFF : 1u << (((c >> 2) ^ (c >> 3)) & 0b111);
}

void parseBarcodes() {
  char line[8192];
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    // Solve puzzle
    int minInstructions = 0;
    for (int i = 0; true; i++) {
      if (line[i] == '\0') {
        break;
      }
    }
  }
}

int main(void) {
  int64_t part1 = 0;
  int64_t part2 = 0;

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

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

#include <unistd.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define LEN(a) (sizeof(a) / sizeof((a)[0]))

// Maps each letter roygbv into a unique flag
// in an 8-bit bitmask
int hash(int c) {
  return c == '?' ? 0xFF : 1u << (((c >> 2) ^ (c >> 3)) & 0b111);
}

typedef struct Line {
  char *start;
  size_t len;
} Line;

// Algorithm:
// 1. hash each character
// 2. total += (logical AND the whole line) > 0

// Solve a single line naively

char buf[65536];
size_t bufLen;
Line lines[4096];
size_t linesLen;

int loadInput() {
  // Load stdin into buf
  bufLen = fread(buf, 1, sizeof(buf) - 1, stdin);
  if (ferror(stdin)) {
    perror("fread");
    return 1;
  }
  return 0;
}

void parseInput() {
  Line line = {NULL, 0};
  linesLen = 0;
  for (size_t i = 0; i < bufLen; i++) {
    if (buf[i] == '\r') {
      continue;
    }
    if (line.start == NULL && buf[i] != '\n') {
      // We are at the start of a new line
      line.start = &(buf[i]);
      line.len = 1;
    } else if ((buf[i] == '\n' || buf[i] == EOF) && line.start != NULL) {
      // We have reached the end of an input line.
      // Copy into "lines"
      lines[linesLen] = line;
      linesLen++;
      line.len = 0;
      line.start = NULL;
    } else {
      line.len++;
    }
    if (buf[i] == '\n' || buf[i] == EOF) {
      buf[i] = '\0';
    }
  }
}

static inline __attribute__((always_inline)) int countPart1Naive(Line line) {
  // Iterate over lines
  for (size_t instructionCount = 1; instructionCount <= line.len;
       instructionCount++) {
    bool ok = true;
    for (size_t offset = 0; offset < instructionCount; offset++) {
      int acc = 0xFF;
      for (size_t i = offset; i < line.len; i += instructionCount) {
        int h = hash(line.start[i]);
        acc &= h;
      }
      if (acc == 0) {
        ok = false;
        break;
      }
    }
    if (ok) {
      return (int)instructionCount;
    }
  }
  return -1;
}

void debugInput() {
  for (size_t i = 0; i < linesLen; i++) {
    Line line = lines[i];
    LOG_DEBUG("Line %ld { start: %p, len: %ld }\n", i, line.start, line.len);
    LOG_DEBUG("%s\n", line.start);
    LOG_DEBUG("%d\n\n", countPart1Naive(line));
  }
}

int64_t solve1() {
  int64_t part1 = 0;
  for (size_t i = 0; i < linesLen; i++) {
    Line line = lines[i];
    int count = countPart1Naive(line);
    LOG_DEBUG("BBB %d\t%s\n", count, line.start);
    part1 += count;
  }
  return part1;
}

int64_t solve2() {
  char bigLineBuf[65536];
  Line bigLine = {bigLineBuf, 0};
  for (size_t i = 0; i < linesLen; i++) {
    Line line = lines[i];
    strcat(bigLineBuf, line.start);
  }
  bigLine.len = strlen(bigLineBuf);
  return countPart1Naive(bigLine);
}

int main(void) {
  if (loadInput()) {
    // Error
    return 1;
  }

  parseInput();
#ifdef DEBUG
  debugInput();
#endif

  printf("Part 1: %" PRId64 "\n", solve1());
  printf("Part 2: %" PRId64 "\n", solve2());

  return 0;
}

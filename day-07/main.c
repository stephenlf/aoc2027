#include "../aoc.h"
#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define LEN(a) (sizeof(a) / sizeof((a)[0]))

#define EXPR_COUNT 1023
#define LABEL_SIZE 8

typedef struct Coord {
  int64_t x;
  int64_t y;
} Coord;

Coord coNeg(Coord coord) {
  coord.x *= -1;
  coord.y *= -1;
  return coord;
}

Coord coAdd(Coord left, Coord right) {
  left.x += right.x;
  left.y += right.y;
  return left;
}

Coord coMult(Coord coord, int64_t scalar) {
  coord.x *= scalar;
  coord.y *= scalar;
  return coord;
}

/**
 * Turn a variable into an index into `labels`
 * Column [0] is reserved for constants.
 * E.g. These equations:
 *   A = 10,20
 *   B = A (+4,-2)
 *   C = (A + B) / 2
 * becomes this matrix:
 *   10,20 - A           = 0
 *   4,-2  + A   - B     = 0
 *         A/2 + B/2 - C = 0
 *
 * Const  A   B   C
 * 10,20  -1
 * +4,-2   1  -1
 *        .5  .5  -1
 */
char labels[EXPR_COUNT][LABEL_SIZE];
int numLabels = 1;
int64_t getIndex(char *label) {
  for (int64_t i = 1; i < EXPR_COUNT; i++) {
    if (!labels[i][0]) {
      strcpy(labels[i], label);
      numLabels++;
      LOG_DEBUG("Added label %s at idx %ld\n", label, i);
      return i;
    }
    if (strcmp(labels[i], label) == 0) {
      LOG_DEBUG("Found label %s at %ld\n", label, i);
      return i;
    }
  }
  LOG_DEBUG("Couldn't find %s\n", label);
  return -1;
}

Coord matrix[EXPR_COUNT][EXPR_COUNT];

void printMatrix() {
  LOG_DEBUG("          ");
  for (int i = 0; i < numLabels; i++) {
    LOG_DEBUG("[       %-10s]", labels[i]);
  }
  LOG_DEBUG("\n");
  for (int row = 1; row < numLabels; row++) {
    LOG_DEBUG("%8s  ", labels[row]);
    for (int col = 0; col < numLabels; col++) {
      Coord coord = matrix[row][col];
      LOG_DEBUG("(%8ld,%8ld)", coord.x, coord.y);
    }
    LOG_DEBUG("\n");
  }
}

const Coord IDENT = {1, 1};

void parseExpressions() {
  char line[63];
  while (fgets(line, sizeof(line), stdin)) {
    // Three patterns:
    // 1. $label is at x,y
    // 2. $label is [+-]x,[+-]y from $firstNeighbor
    // 3. $label is between $firstNeighbor and $secondNeighbor

    char *space = strchr(line, ' ');
    if (!space) {
      continue;
    }
    space = strchr(&space[1], ' ');

    LOG_DEBUG("Key char: %c\n", space[1]);

    if (space[1] == 'a') {
      // is at ...
      char label[LABEL_SIZE] = {};
      Coord pos = {0, 0};
      sscanf(line, "%s is at %ld,%ld", label, &pos.x, &pos.y);
      LOG_DEBUG("Parsed %s is at %ld,%ld\n", label, pos.x, pos.y);
      int64_t idx = getIndex(label);
      matrix[idx][idx] = coNeg(IDENT);
      matrix[idx][0] = pos;
    } else if (space[1] == 'b') {
      // is between ...
      char label[LABEL_SIZE] = {};
      char firstNeighbor[LABEL_SIZE] = {};
      char secondNeighbor[LABEL_SIZE] = {};
      sscanf(line, "%s is between %s and %s", label, firstNeighbor,
             secondNeighbor);
      LOG_DEBUG("Parsed %s is between %s and %s\n", label, firstNeighbor,
                secondNeighbor);
      int64_t idx = getIndex(label);
      int64_t firstNeighIdx = getIndex(firstNeighbor);
      int64_t secondNeighIdx = getIndex(secondNeighbor);
      matrix[idx][idx] = coMult(IDENT, -2);
      matrix[idx][firstNeighIdx] = IDENT;
      matrix[idx][secondNeighIdx] = IDENT;
    } else {
      char label[LABEL_SIZE] = {};
      Coord offset = {0, 0};
      char neighbor[LABEL_SIZE] = {};
      sscanf(line, "%s is %li,%li from %s", label, &offset.x, &offset.y,
             neighbor);
      LOG_DEBUG("Parsed %s is %li,%li from %s\n", label, offset.x, offset.y,
                neighbor);
      int64_t idx = getIndex(label);
      int64_t neighIdx = getIndex(neighbor);
      matrix[idx][idx] = coNeg(IDENT);
      matrix[idx][0] = offset;
      matrix[idx][neighIdx] = IDENT;
    }
  }

  printMatrix();
}

int main(void) {
  int64_t part1 = 0;
  int64_t part2 = 0;

  strcpy(labels[0], "Const\0");

  parseExpressions();

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

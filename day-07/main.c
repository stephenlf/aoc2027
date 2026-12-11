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

bool coEq(Coord left, Coord right) {
  return left.x == right.x && left.y == right.y;
}

/**
 * Turn a variable into an index into `labels`
 * Column [0] is reserved for constants.
 * E.g. These equations:
 *   A = 10,20
 *   B = A (+4,-2)
 *   C = (A + B) / 2
 * becomes this matrix:
 *   10,20 =  A
 *   4,-2  = -A  +  B
 *   0,0   =  -A + -B + C*2
 *
 * Const  A   B   C
 * 10,20   1
 * +4,-2  -1   1
 *        -1  -1  2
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
      return i;
    }
  }
  LOG_DEBUG("Couldn't find %s\n", label);
  return -1;
}

Coord matrix[EXPR_COUNT][EXPR_COUNT];

/** Scalar multiply a row in place */
void rowMult(Coord *row, int64_t scalar) {
  for (int col = 0; col < numLabels; col++) {
    row[col] = coMult(row[col], scalar);
  }
}

/** Integer divide a row in place */
void rowDiv(Coord *row, int64_t scalar) {
  for (int col = 0; col < numLabels; col++) {
    row[col].x /= scalar;
    row[col].y /= scalar;
  }
}

void rowSwap(Coord *left[EXPR_COUNT], Coord *right[EXPR_COUNT]) {
  if (*left == *right) {
    return;
  }
  Coord *tmp = *left;
  *left = *right;
  *right = tmp;
}

/** Add right INTO left, modifying left in place */
void rowAdd(Coord left[EXPR_COUNT], Coord right[EXPR_COUNT]) {
  for (int i = 0; i < numLabels; i++) {
    left[i] = coAdd(left[i], right[i]);
  }
}

/** Scalar multiply a row and return a copy. Copy must be `free`d */
Coord *rowClone(Coord *row) {
  size_t rowSize = sizeof(Coord) * EXPR_COUNT;
  Coord *cpy = malloc(rowSize);
  memcpy(cpy, row, rowSize);
  return cpy;
}

void reallyPrintMatrix(Coord matrix[EXPR_COUNT][EXPR_COUNT], int highlightRow);
void printMatrix(Coord matrix[EXPR_COUNT][EXPR_COUNT], int highlightRow) {
  if (numLabels > 10) {
    return;
  }
  reallyPrintMatrix(matrix, highlightRow);
}
void reallyPrintMatrix(Coord matrix[EXPR_COUNT][EXPR_COUNT], int highlightRow) {
  LOG_DEBUG("          ");
  for (int i = 0; i < numLabels; i++) {
    LOG_DEBUG("[       %-10s]", labels[i]);
  }
  LOG_DEBUG("\n");
  for (int row = 1; row < numLabels; row++) {
    if (row == highlightRow) {
      LOG_DEBUG("\x1b[31;1m");
    } else {
      LOG_DEBUG("\x1b[0m");
    }
    LOG_DEBUG("%8s  ", labels[row]);
    for (int col = 0; col < numLabels; col++) {
      Coord coord = matrix[row][col];
      if (col == 0) {

        LOG_DEBUG("(%8ld,%8ld)", coord.x, coord.y);
      } else {
        LOG_DEBUG("(%8ld)", coord.x);
      }
    }
    LOG_DEBUG("\n");
  }
  LOG_DEBUG("\n");
  LOG_DEBUG("\x1b[0m");
}

const Coord IDENT = {1, 1};
const Coord ORIGIN = {0, 0};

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

    if (space[1] == 'a') {
      // is at ...
      char label[LABEL_SIZE] = {};
      Coord pos = {0, 0};
      sscanf(line, "%s is at %ld,%ld", label, &pos.x, &pos.y);
      int64_t idx = getIndex(label);
      matrix[idx][idx] = IDENT;
      matrix[idx][0] = pos;
    } else if (space[1] == 'b') {
      // is between ...
      char label[LABEL_SIZE] = {};
      char firstNeighbor[LABEL_SIZE] = {};
      char secondNeighbor[LABEL_SIZE] = {};
      sscanf(line, "%s is between %s and %s", label, firstNeighbor,
             secondNeighbor);
      int64_t idx = getIndex(label);
      int64_t firstNeighIdx = getIndex(firstNeighbor);
      int64_t secondNeighIdx = getIndex(secondNeighbor);
      matrix[idx][idx] = coMult(IDENT, 2);
      matrix[idx][firstNeighIdx] = coNeg(IDENT);
      matrix[idx][secondNeighIdx] = coNeg(IDENT);
    } else {
      char label[LABEL_SIZE] = {};
      Coord offset = {0, 0};
      char neighbor[LABEL_SIZE] = {};
      sscanf(line, "%s is %li,%li from %s", label, &offset.x, &offset.y,
             neighbor);
      int64_t idx = getIndex(label);
      int64_t neighIdx = getIndex(neighbor);
      matrix[idx][idx] = IDENT;
      matrix[idx][0] = offset;
      matrix[idx][neighIdx] = coNeg(IDENT);
    }
  }

  printMatrix(matrix, 0);
  LOG_DEBUG("\n");
}

void part1() {
  // Implementation of Gaussian Elimination base on description in
  // Elementary Linear Algebra 5e; Howard Anton; 1987; p. 11-12
  int shovelIdx = getIndex("SHOVEL\0");
  for (int col = 1; col < numLabels; col++) {
    if (col % 10 == 0) {
      LOG_DEBUG("Row %d of %d\n", col, numLabels);
    }
    if (!coEq(matrix[col][col], ORIGIN)) {
      // Normalize all roots to factor of 2 to avoid int division issues.
      int overcorrection = matrix[col][col].x;
      rowMult(matrix[col], 2);
      rowDiv(matrix[col], overcorrection);
      printMatrix(matrix, col);
    }
    for (int row = col; row < numLabels; row++) {
      if (row == col) {
        continue;
      }
      if (!coEq(matrix[col][col], coMult(IDENT, 2)) &&
          coEq(matrix[row][col], coMult(IDENT, 2))) {
        // This is the root. Bring it to the top.
        rowSwap((Coord **)&matrix[row], (Coord **)&matrix[col]);
        LOG_DEBUG("Swap %s and %s\n", labels[row], labels[col]);
        char tmp[8] = {};
        strcpy(tmp, labels[row]);
        strcpy(labels[row], labels[col]);
        strcpy(labels[col], tmp);
        printMatrix(matrix, row);
        printMatrix(matrix, col);
        continue;
      }
      if (!coEq(matrix[row][col], ORIGIN)) {
        Coord *root = rowClone(matrix[col]);
        int64_t scale = root[col].x / matrix[row][col].x;
        rowMult(root, -1);
        rowMult(matrix[row], scale);
        rowAdd(matrix[row], root);
        free(root);
        printMatrix(matrix, row);
      }
    }
  }
  LOG_DEBUG("Heading back up!\n");
  printMatrix(matrix, 0);
  for (int row = numLabels - 1; row > 0; row--) {
    for (int col = numLabels - 1; col > row; col--) {
      if (!coEq(matrix[row][col], ORIGIN) && !coEq(matrix[col][col], ORIGIN)) {
        Coord *root = rowClone(matrix[col]);
        int64_t scale = root[col].x / matrix[row][col].x;
        rowDiv(root, -1 * scale);
        rowAdd(matrix[row], root);
        free(root);
        printMatrix(matrix, row);
      }
    }
  }
  printMatrix(matrix, 0);

  LOG_DEBUG("Last pass. Bring it back down to 1.\n");
  for (int row = 1; row < numLabels; row++) {
    rowDiv(matrix[row], 2);
    printMatrix(matrix, row);
  }

  printMatrix(matrix, 0);

  shovelIdx = getIndex("SHOVEL\0");
  LOG_DEBUG("Solving for (%d) SHOVEL\n", shovelIdx);
  printMatrix(matrix, shovelIdx);

  Coord shovel = matrix[shovelIdx][0];
  reallyPrintMatrix(matrix, 0);
  printf("%ld,%ld", shovel.x, shovel.y);
}

int main(void) {
  int64_t part2 = 0;

  strcpy(labels[0], "Const\0");

  parseExpressions();
  reallyPrintMatrix(matrix, 0);

  return 1;

  printf("Part 1: ");
  part1();
  printf("\n");
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

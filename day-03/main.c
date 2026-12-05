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

#define WIDTH 141
#define HEIGHT 8196

static bool forest[WIDTH][HEIGHT];
int rows = 0;
int cols = 0;

void parse_forest() {
  char line[8192];
  bool setCols = true;
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    // Parse forest
    for (int col = 0; true; col++) {
      if (line[col] == '\0') {
        break;
      }
      forest[rows][col] = line[col] == '#';
      if (setCols)
        cols++;
    }
    setCols = false;
    rows++;
  }
}

void print_forest() {
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      LOG_DEBUG(forest[row][col] ? "#" : ".");
    }
    LOG_DEBUG("\n");
  }
}

int64_t solve1() {
  int64_t part1 = 0;
  for (int row = 0; row < rows - 1; row++) {
    for (int col = 0; col < cols - 1; col++) {
      if (forest[row][col]) {
        int buffer = MIN((rows - row), (cols - col));
        for (int gap = 1; gap <= buffer; gap++) {
          part1 += (forest[row + gap][col] && forest[row][col + gap] &&
                    forest[row + gap][col + gap]);
        }
      }
    }
  }
  return part1;
}

/**
 * 1 . 2
 * . . .
 * 4 . 3
 *
 * . 1 .
 * 4 . 2
 * . 3 .
 *
 * OVER > 0
 * DOWN >= 0
 * 1 -> 2 (x + OVER), (y + DOWN).
 *   row + OVER <= rows
 *   col + DOWN <= cols
 * 1 -> 3 (row + OVER - DOWN), (col + OVER + DOWN)
 *   rows => row + OVER - DOWN => 0
 *   0 <= (col + OVER + DOWN) <= cols
 * 1 -> 4 (x - DOWN), (y + OVER)
 *   (col - DOWN) > 0
 *   (row + OVER) <= row
 *
 * OVER > 0
 * DOWN >= 0
 * rows > row
 * cols > col
 * col >= 0
 * row >= 0
 *
 * OVER <= rows - row
 * OVER <= cols - col
 * DOWN <= cols - col
 * DOWN < col
 * DOWN <= cols - col - OVER
 *
 * Solve for OVER and DOWN in terms of row, col, rows, & cols
 * OVER
 */
int64_t solve2() {
  int64_t part2 = 0;
  for (int row = 0; row < rows - 1; row++) {
    for (int col = 0; col < cols - 1; col++) {
      if (!forest[row][col]) {
        continue;
      }
      int maxOver = MIN((rows - row), (cols - col - 1));
      for (int right = 1; right <= maxOver; right++) {
        // down < row; down <= cols - col - right
        int maxDown = MIN(MAX(0, col), rows - row - right);
        LOG_DEBUG("%d\n", maxDown);

        for (int down = 0; down <= maxDown; down++) {
          LOG_DEBUG("Checking (row %d, col %d) over %d down %d\n", row, col, right,
                down);
          int one[3] = {row + down, col + right, 0};
          int two[3] = {(row + down) + right, col + right - down, 0};
          int three[3] = {row + down + right - down, col + right - down - right,
                          0};
          LOG_DEBUG("one ");
          one[2] = (forest[one[0]][one[1]]) ? 1 : 0;
          LOG_DEBUG("two ");
          two[2] = (forest[two[0]][two[1]]) ? 1 : 0;
          LOG_DEBUG("three %d %d", row + down + right - down,
                col + right - down - right);
          three[2] = (forest[three[0]][three[1]]) ? 1 : 0;

          LOG_DEBUG("(%d, %d) %d | ", one[0], one[1], one[2]);
          LOG_DEBUG("(%d, %d) %d | ", two[0], two[1], two[2]);
          LOG_DEBUG("(%d, %d) %d | ", three[0], three[1], three[2]);
          LOG_DEBUG("\n\n");

          part2 += one[2] && two[2] && three[2];
        }
      }
    }
  }
  return part2;
}

int main(void) {

  parse_forest();
  print_forest();

  int64_t part1 = solve1();
  int64_t part2 = solve2();

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

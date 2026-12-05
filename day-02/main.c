#include <assert.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define LEN(a) (sizeof(a) / sizeof((a)[0]))
#define LOG_DEBUG(...)                                                             \
  do {                                                                         \
    if (getenv("LOG_DEBUG") != NULL)                                               \
      fprintf(stderr, __VA_ARGS__);                                            \
  } while (0);

typedef enum Color {
  R,
  O,
  Y,
  G,
  B,
  V,
  Other,
} Color;

Color parse(char c) {
  switch (c) {
  case 'r':
    return R;
  case 'o':
    return O;
  case 'y':
    return Y;
  case 'g':
    return G;
  case 'b':
    return B;
  case 'v':
    return V;
  }
  return Other;
}

// Sort instruction set into largest possible jumps.
// This sorts by the rainbow in reverse, starting with
// RED. (We start on RED, so we want to rank RED the
// highest).
int cmp(const void *a, const void *b) {

  Color x = parse(*(const char *)a);
  int xi = x == R ? 7 : (int)x;

  Color y = parse(*(const int *)b);
  int yi = y == R ? 7 : (int)y;

  return -1 * ((xi > yi) - (yi > xi));
}

int64_t solve(char line[]) {
  int64_t distance = 0;

  Color priorWp = R;
  for (int i = 0; true; i++) {
    Color wp = parse(line[i]);
    if (wp == Other) {
      break;
    }
    int jump;
    if (wp > priorWp) {
      jump = (int)wp - (int)priorWp;
    } else {
      jump = 6 + wp - priorWp;
    }
    distance += jump;
    priorWp = wp;
  }
  return distance;
}

int main(void) {
  char line[8192];

  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';

    LOG_DEBUG("%s\n", line);
    printf("Part 1: %" PRId64 "\n", solve(line));
    qsort(line, strlen(line), sizeof(char), cmp);
    printf("Part 2: %" PRId64 "\n", solve(line));
  }

  return 0;
}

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
#define LOG_DEBUG(...)                                                             \
  do {                                                                         \
    if (getenv("LOG_DEBUG") != NULL)                                               \
      fprintf(stderr, __VA_ARGS__);                                            \
  } while (0);

typedef struct Count {
  int id;
  int count;
} Count;

int cmp(const void *a, const void *b) {
  Count x = *(const Count *)a;
  Count y = *(const Count *)b;
  return (x.count > y.count) - (y.count > x.count);
}

int revCmp(const void *a, const void *b) { return -1 * cmp(a, b); }

void debug(Count cs[], int size) {
  for (int i = 0; i < size; i++) {
    Count c = cs[i];
    LOG_DEBUG("Count {id: %d, count: %d}\n", c.id, c.count);
  }
}

int main(void) {
  char line[8192];
  int64_t part1 = 0;
  int64_t part2 = 0;

  struct Count counts[8192] = {};
  int COUNT_BUFFER_SIZE = sizeof(counts) / sizeof(Count);
  int numCounts = 0;

  while (fgets(line, sizeof(line), stdin)) {
    // Readline
    line[strcspn(line, "\r\n")] = '\0';

    // Parse ID
    int id;
    if (!sscanf(line, "%d", &id)) {
      fprintf(stderr, "Unknown line %s", line);
      return 1;
    }
    assert(id != 0);

    // Add ID to counts, or increment existing count
    for (int i = 0; i < COUNT_BUFFER_SIZE; i++) {
      if (counts[i].id == 0) {
        Count c = {.id = id, .count = 1};
        counts[i] = c;
        numCounts++;
        LOG_DEBUG("Putting id: %d at index %d\n", id, i);
        break;
      } else if (counts[i].id == id) {
        counts[i].count++;
        break;
        LOG_DEBUG("Bumping count of %d to %d\n", id, counts[i].count);
      }
    }
  }

  // Sort counts. Highest at the top.
  qsort(counts, numCounts, sizeof(Count), revCmp);

  debug(counts, numCounts);
  part1 = counts[0].id * counts[1].id * counts[2].id;

  part2 = counts[numCounts - 1].id * counts[numCounts - 2].id *
          counts[numCounts - 3].id;

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

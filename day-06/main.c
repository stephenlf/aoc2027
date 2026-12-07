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
#define NUM_LIGHTS 2048

typedef int Light[4];

Light lights[NUM_LIGHTS] = {};

const int UNASSIGNED = 0;
const int PULLED = -1;

bool isBlank(int *light) {
  return light[0] == UNASSIGNED && light[1] == UNASSIGNED &&
         light[2] == UNASSIGNED && light[3] == UNASSIGNED;
}

bool allNeighborspullped(int *light) {
  return light[0] == PULLED && light[1] == PULLED && light[2] == PULLED &&
         light[3] == PULLED;
}

int neighborCount(int *light) {
  int count = 0;
  for (int i = 0; i < 4; i++) {
    count += light[i] > 0;
  }
  return count;
}

void printLight(Light *lights, int lightId) {
  int *light = lights[lightId];
  LOG_DEBUG("%4d ( %4d %4d %4d %4d )\n", lightId, light[0], light[1], light[2],
            light[3]);
}

void addNeighbor(int lightId, int neighborId) {
  LOG_DEBUG("Link %d to %d\n", lightId, neighborId);
  int *light = lights[lightId];
  for (int i = 0; i < 4; i++) {
    if (light[i] == neighborId) {
      // Already paired
      return;
    }
    if (light[i] == 0) {
      light[i] = neighborId;
      return;
    }
  }
  printf("TOO MANY NEIGHBORS (%d to %d)\n", lightId, neighborId);
}
void printLights(Light *lights) {
  for (int i = 1; i < NUM_LIGHTS; i++) {
    if (!isBlank(lights[i])) {
      printLight(lights, i);
    }
  }
}

void recordNeighbors(int lightId, int neighborId) {
  addNeighbor(lightId, neighborId);
  addNeighbor(neighborId, lightId);
}

void parseLights() {
  char line[8192];
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    int id = 0;
    int neighbor[4] = {};

    int numMatches = sscanf(line, "%d-%d,%d,%d,%d", &id, &neighbor[0],
                            &neighbor[1], &neighbor[2], &neighbor[3]);
    LOG_DEBUG("Parsed %d matches: %d %d %d %d %d\n", numMatches, id,
              neighbor[0], neighbor[1], neighbor[2], neighbor[3]);
    for (int i = 0; i < numMatches - 1; i++) {
      if (neighbor[i]) {
        recordNeighbors(id, neighbor[i]);
      }
    }
  }
}

typedef struct Deq {
  int vals[NUM_LIGHTS];
  int top;
  int bottom;
} Deq;

Deq *initDeq() {
  Deq *s = malloc(sizeof(Deq));
  s->top = -1;
  s->bottom = -1;
  return s;
}

bool isEmpty(Deq *s) { return s->top == s->bottom; }

void push(Deq *s, int val) { s->vals[++(s->top)] = val; }

int pull(Deq *s) {
  LOG_DEBUG("Attempting to pull\n");
  if (isEmpty(s)) {
    return -1;
  }
  int val = s->vals[++(s->bottom)];
  LOG_DEBUG("Pulled %d\n", val);
  return val;
}

bool contains(Deq *s, int val) {
  for (int i = s->bottom; i <= s->top; i++) {
    if ((s->vals)[i] == val) {
      return true;
    }
  }
  return false;
}

bool hasEverContained(Deq *s, int val) {
  for (int i = 0; i <= s->top; i++) {
    if ((s->vals)[i] == val) {
      return true;
    }
  }
  return false;
}

void removeNeighbor(Light *lights, int toModify, int toRemove) {
  int *light = lights[toModify];
  LOG_DEBUG("Removing %d from %d\n", toRemove, toModify);
  for (int i = 0; i < 4; i++) {
    if (light[i] == toRemove) {
      light[i] = -1;
      return;
    }
  }
}

int64_t part1() {
  Light copy[NUM_LIGHTS];
  Deq *s = initDeq();
  memcpy(copy, lights, sizeof(lights));
  printLights(copy);

  while (true) {
    // pullulate stack
    // Only one value to pull at the start of this iteration. This must be the
    // center. (This assumes that the grid is a well-formed, odd square.)
    for (int i = 0; i < NUM_LIGHTS; i++) {
      int *light = copy[i];
      if (isBlank(light)) {
        LOG_DEBUG("%d is blank\n", i);
        continue;
      }
      if (hasEverContained(s, i)) {
        LOG_DEBUG("%d has already been seen\n", i);
        continue;
      }
      if (neighborCount(light) < 4) {
        // This is an edge or corner. Prepare to remove
        LOG_DEBUG("%d is an edge\n", i);
        push(s, i);
        continue;
      }
      LOG_DEBUG("%d is an inner node\n", i);
    }

    if (s->top - s->bottom == 1) {
      LOG_DEBUG("Found it!\n");
      int v = pull(s);
      free(s);
      return v;
    }
    // Remove edges and corners from `copy`
    int edgeId = pull(s);
    while (edgeId != -1) {
      LOG_DEBUG("pulling %d\n", edgeId);
      int *light = copy[edgeId];
      for (int i = 0; i < 4; i++) {
        int neighborId = light[i];
        if (neighborId <= 0) {
          continue;
        }
        light[i] = -1;
        removeNeighbor(copy, neighborId, edgeId);
      }
      edgeId = pull(s);
    }
  }
}

// Calculated previously. sqrt of number of unique light IDs
#define GRID_SIZE 41

void printGrid(int coords[41][41]) {
  for (int y = 0; y < GRID_SIZE; y++) {
    for (int x = 0; x < GRID_SIZE; x++) {
      LOG_DEBUG("%5d", coords[x][y]);
    }
    LOG_DEBUG("\n");
  }
}

bool containsPair(int *light, int valA, int valB) {
  bool aFound, bFound = false;
  if (valA == 0 && valB == 0) {
    return neighborCount(light) == 2;
  }
  for (int i = 0; i < 4; i++) {
    if (light[i] == valA) {
      aFound = true;
    } else if (light[i] == valB) {
      bFound = true;
    }
  }
  return aFound && bFound;
}

// Returns true if val is in light's neighbor list
bool neighbors(int *light, int val) {
  for (int i = 0; i < 4; i++) {
    if (light[i] == val) {
      return true;
    }
  }
  return false;
}

void clearLight(int *light) {
  for (int i = 0; i < 4; i++) {
    light[0] = 0;
  }
}

int findAnyCorner(Light *lights) {
  for (int i = 0; i < NUM_LIGHTS; i++) {
    if (isBlank(lights[i])) {
      continue;
    }
    if (neighborCount(lights[i]) == 2) {
      LOG_DEBUG("%d is a corner\n", i);
      return i;
    }
  }
  return -1;
}

bool seen[NUM_LIGHTS];

int findEdge(Light *lights, int neighborId, bool *seen) {
  int *neighbor = lights[neighborId];
  for (int i = 0; i < 4; i++) {
    if (neighbor[i] == 0) {
      break;
    }
    int candidateEdge = neighbor[i];
    LOG_DEBUG("Checking if %d is an edge\n", candidateEdge);
    if (seen[candidateEdge]) {
      // Already in grid
      LOG_DEBUG("Already seen\n");
      continue;
    }
    if (neighborCount(lights[candidateEdge]) < 4) {
      return candidateEdge;
    }
  }
  return -1;
}

int translate(int x) { return x + 20; }

int reflect(int y) { return y + (2 * (33 - y)); }

void part2() {
  int coords[GRID_SIZE][GRID_SIZE];
  // Already placed
  // dis = Chebyshev distance.
  // Follow edge from top-left corner out, populating ids
  printLights(lights);
  LOG_DEBUG("HELP %d\n", neighborCount(lights[4]));
  int x1, y1, x2, y2, x3, y3, x2026, y2026 = 0;
  for (int dis = 0; dis < 2 * GRID_SIZE; dis++) {
    int x = dis;
    int y = 0;

    while (x >= 0) {
      if (x >= GRID_SIZE || y >= GRID_SIZE) {
        x--;
        y++;
        continue;
      }

      int neighAId;
      int neighBId;
      if (x == 0) {
        neighAId = 0;
      } else {
        neighAId = coords[x - 1][y];
      }
      if (y == 0) {
        neighBId = 0;
      } else {
        neighBId = coords[x][y - 1];
      }

      LOG_DEBUG("Identifying (%d, %d)\n", x, y);
      int toPlace = 0;
      if (x == 0 && y == 0) {
        // First slot
        toPlace = findAnyCorner(lights);
      } else if (x == 0 || y == 0 || x == 40 || y == 40) {
        // Find an edge piece that hasn't been used yet
        toPlace = findEdge(lights, MAX(neighAId, neighBId), seen);
      } else {
        // Find piece shared by neighA and neighB
        int *neighA = lights[neighAId];
        int *neighB = lights[neighBId];
        for (int i = 0; i < 4; i++) {
          int candidate = neighA[i];
          if (!seen[candidate] && neighbors(neighB, candidate)) {
            toPlace = candidate;
            break;
          }
          toPlace = -1;
        }
      }

      if (toPlace == -1) {
        printf("BAD PLACEMENT OF (%d, %d)\n", x, y);
        printGrid(coords);
        break;
      } else {
        LOG_DEBUG("Placing %d at (%d, %d)\n", toPlace, x, y);
      }
      coords[x][y] = toPlace;
      seen[toPlace] = true;
      if (toPlace == 1) {
        x1 = x;
        y1 = y;
      }
      if (toPlace == 2) {
        x2 = x;
        y2 = y;
      }
      if (toPlace == 3) {
        x3 = x;
        y3 = y;
      }
      if (toPlace == 2026) {
        x2026 = x;
        y2026 = y;
      }
      x--;
      y++;
    }
  }
  printGrid(coords);

  // Determine offset
  LOG_DEBUG("1: (%d, %d) 2: (%d, %d) 3: (%d, %d)\n", translate(x1), reflect(y1),
            translate(x2), reflect(y2), translate(x3), reflect(y3));
  printf("2026: (%d, %d)\n", translate(x2026), reflect(y2026));
}

int main(void) {

  parseLights();
  printLights(lights);

  printf("Part 1: %" PRId64 "\n", part1());
  part2();

  return 0;
}

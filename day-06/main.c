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

bool isBlank(int *light) { return light[0] == UNASSIGNED; }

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

int main(void) {
  int64_t part2 = 0;

  parseLights();
  printLights(lights);

  printf("===Parsed lights===\n");
  printf("Part 1: %" PRId64 "\n", part1());
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

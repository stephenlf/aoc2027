#include "../aoc.h"
#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdbit.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define LEN(a) (sizeof(a) / sizeof((a)[0]))

char seed[9];
uint start;
uint length;

void clearLine() {
  while (getchar() != '\n') {
  }
}

void parseInput() {
  scanf("Seed: %8[^\n]", seed);
  clearLine();
  scanf("Password start: %d[^\n]", &start);
  clearLine();
  scanf("Password length: %d[^\n]", &length);
}

typedef struct String {
  char *buf;
  uint length;
  int cap;
} String;

String s;

typedef struct Slice {
  char *start;
  uint length;
} Slice;

String initString(int len) {
  int cap = len * sizeof(char);
  char *buf = malloc(cap);
  String s = {buf, strlen(seed), cap};
  strcpy(buf, seed);
  return s;
}

Slice newSlice(char *start, int length) {
  Slice slice = {start, length};
  return slice;
}

void drop(String *s) { free(s->buf); }

Slice getSlice(String *s, int start, int len) {
  return newSlice(&s->buf[start], len);
}

void printString(String *s) {
  LOG_DEBUG("String {length: %d, buf: %s, cap: %d}\n", s->length, s->buf,
            s->cap);
}

void printSlice(Slice s) {
  LOG_DEBUG("Slice {length: %d, buf: ", s.length);
  for (uint i = 0; i < s.length; i++) {
    LOG_DEBUG("%c", s.start[i]);
  }
  LOG_DEBUG("}\n");
}

/** Copy slice onto the end of s */
void push(String *string, Slice slice) {
  printString(string);
  printSlice(slice);
  char tmp[next_pow2(slice.length + 1)] = {};
  memcpy(tmp, slice.start, slice.length);
  memcpy(&string->buf[string->length], tmp, slice.length);
  string->length += slice.length;
  string->buf[string->length] = '\0';
}

void reverseSliceInPlace(Slice slice) {
  int start = 0;
  int end = slice.length - 1;
  LOG_DEBUG("Reversing ");
  printSlice(slice);
  while (start < end) {
    char tmp = slice.start[start];
    slice.start[start] = slice.start[end];
    slice.start[end] = tmp;
    start++;
    end--;
  }
}

char *part1() {
  s = initString(next_pow2((length + start) * 2));
  printString(&s);

  int sliceLen = 1;
  while (s.length <= start + length) {
    Slice slice = getSlice(&s, sliceLen - 1, sliceLen);
    int oldLen = s.length;
    push(&s, slice);
    printString(&s);
    Slice toReverse = getSlice(&s, oldLen, sliceLen);
    printSlice(toReverse);
    reverseSliceInPlace(toReverse);
    printString(&s);
    sliceLen++;
  }

  printString(&s);

  Slice password = getSlice(&s, start - 1, length);
  password.start[length] = '\0';

  return password.start;
}

int main(void) {
  int64_t part2 = 0;

  parseInput();

  LOG_DEBUG("%s %d %d\n", seed, start, length);

  printf("Part 1: %s\n", part1());
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

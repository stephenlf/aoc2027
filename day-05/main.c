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

#define SEEN_LEN 65535

typedef struct CommandEnv {
  int a;
  int b;
} CommandEnv;

typedef struct Closure {
  void (*call)(int64_t *time, const CommandEnv *ctx);
  CommandEnv ctx;
} Closure;

Closure commands[9];

void splitLine(char *line) {
  for (char *p = line; *p != '\0'; p++) {
    if (*p == ' ') {
      *p = '\0';
    }
  }
}

void append(int64_t *time, const CommandEnv *ctx) {
  char display[16];
  snprintf(display, sizeof(display), "%ld%d", *time, ctx->a);
  sscanf(display, "%ld", time);
}

void multiply(int64_t *time, const CommandEnv *ctx) { *time *= ctx->a; }

void divide(int64_t *time, const CommandEnv *ctx) { *time /= ctx->a; }

void replace(int64_t *time, const CommandEnv *ctx) {
  char display[16];
  snprintf(display, sizeof(display), "%ld", *time);
  for (int i = 0; display[i] != '\0'; i++) {
    if (display[i] == (char)ctx->a) {
      display[i] = (char)ctx->b;
    }
  }
  sscanf(display, "%ld", time);
}

void parseCommands(char *line) {
  char *cmd = line;
  int i = 0;
  while (strlen(cmd) > 0) {
    printf("%d: %s    \t", i, cmd);

    CommandEnv ctx = {0, 0};
    int n = 0;
    if (sscanf(cmd, "[%d]%n", &ctx.a, &n) == 1 && cmd[n] == '\0') {
      printf("append {a: %d}\n", ctx.a);
      Closure command = {.call = append, .ctx = ctx};
      commands[i] = command;
    } else if (sscanf(cmd, "[*%d]%n", &ctx.a, &n) == 1 && cmd[n] == '\0') {
      printf("multiply {a: %d}\n", ctx.a);

    } else if (sscanf(cmd, "[/%d]%n", &ctx.a, &n) == 1 && cmd[n] == '\0') {
      printf("divide {a: %d}\n", ctx.a);
    } else if (sscanf(cmd, "[%c->%c]%n", (char *)&ctx.a, (char *)&ctx.b, &n) ==
                   2 &&
               cmd[n] == '\0') {
      printf("replace {a: %c, b: %c}\n", (char)ctx.a, (char)ctx.b);
    } else if (!strcmp(cmd, "[oct]")) {
      printf("octal\n");
    } else if (!strcmp(cmd, "[bksp]")) {
      printf("backspace\n");
    } else {
      printf("\n");
    }

    // Increment to next instruction
    cmd = &(cmd[strlen(cmd) + sizeof(char)]);
    i++;
  }
}

int main(void) {
  char line[8192];
  fgets(line, sizeof(line), stdin);
  line[strcspn(line, "\r\n")] = '\0';
  splitLine(line);
  parseCommands(line);

  int64_t part1 = 0;
  int64_t part2 = 0;

  // bool seen[SEEN_LEN] = {};

  while (fgets(line, sizeof(line), stdin)) {

    // Solve puzzle
  }

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", part2);

  return 0;
}

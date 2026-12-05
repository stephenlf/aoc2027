#include "../aoc.h"
#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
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
  int64_t (*call)(int64_t time, const CommandEnv *ctx);
  CommandEnv ctx;
} Closure;

Closure commands[10];
char labels[10][16];
int numCommands = 0;

void splitLine(char *line) {
  for (char *p = line; *p != '\0'; p++) {
    if (*p == ' ' || *p == EOF || *p == '\n') {
      *p = '\0';
    }
  }
}

int64_t append(int64_t time, const CommandEnv *ctx) {
  time *= 10;
  time += ctx->a;
  return time;
}

int64_t multiply(int64_t time, const CommandEnv *ctx) { return time * ctx->a; }

int64_t divide(int64_t time, const CommandEnv *ctx) { return time / ctx->a; }

int64_t replace(int64_t time, const CommandEnv *ctx) {
  char display[16];
  snprintf(display, sizeof(display), "%ld", time);
  for (int i = 0; display[i] != '\0'; i++) {
    if (display[i] == (char)ctx->a) {
      display[i] = (char)ctx->b;
    }
  }
  sscanf(display, "%ld", &time);
  return time;
}

int64_t backspace(int64_t time, const CommandEnv *ctx) {
  (void)ctx;
  return time / 10;
}

int64_t octal(int64_t time, const CommandEnv *ctx) {
  (void)ctx;
  char display[16];
  snprintf(display, sizeof(display), "%lo", time);
  sscanf(display, "%ld", &time);
  return time;
}

void parseCommands(char *line) {
  char *cmd = line;
  int i = 0;
  while (strlen(cmd) > 0) {
    LOG_DEBUG("%d: %s    \t", i, cmd);

    CommandEnv *ctx = &(commands[i].ctx);
    int n = 0;
    if (sscanf(cmd, "[%d]%n", &(ctx->a), &n) == 1 && cmd[n] == '\0') {
      commands[i].call = append;
      snprintf(labels[i], sizeof(labels[i]), "append %d     ", ctx->a);
    } else if (sscanf(cmd, "[*%d]%n", &(ctx->a), &n) == 1 && cmd[n] == '\0') {
      commands[i].call = multiply;
      snprintf(labels[i], sizeof(labels[i]), "multiply %d    ", ctx->a);
    } else if (sscanf(cmd, "[/%d]%n", &(ctx->a), &n) == 1 && cmd[n] == '\0') {
      commands[i].call = divide;
      snprintf(labels[i], sizeof(labels[i]), "divide %d   ", ctx->a);
    } else if (sscanf(cmd, "[%c->%c]%n", (char *)&(ctx->a), (char *)&(ctx->b),
                      &n) == 2 &&
               cmd[n] == '\0') {
      commands[i].call = replace;
      snprintf(labels[i], sizeof(labels[i]), "replace %c->%c", (char)ctx->a,
               (char)ctx->b);
    } else if (!strcmp(cmd, "[oct]")) {
      commands[i].call = octal;
      snprintf(labels[i], sizeof(labels[i]), "octal         ");
    } else if (!strcmp(cmd, "[bksp]")) {
      commands[i].call = backspace;
      snprintf(labels[i], sizeof(labels[i]), "backspace     ");
    } else {
      printf("UNKOWN COMMAND %s\n", cmd);
    }

    // Increment to next instruction
    cmd = &(cmd[strlen(cmd) + sizeof(char)]);
    i++;
  }
  LOG_DEBUG("\n");
  numCommands = i;
}

typedef struct Stack {
  int items[9999];
  int top;
} Stack;

void init(Stack *s) { s->top = -1; }

bool isEmpty(Stack *s) { return s->top == -1; }

void push(Stack *s, int value) {
  LOG_DEBUG("push %d\n", value);
  s->items[++(s->top)] = value;
}

int pop(Stack *s) {
  if (isEmpty(s)) {
    return -1;
  }
  return s->items[(s->top)--];
}

int peek(Stack *s) {
  if (isEmpty(s)) {
    return -1;
  }
  return s->items[s->top];
}

int64_t solve2() {
  Stack s;
  Stack *stack = &s;
  init(stack);
  push(stack, 0);
  bool seen[10000];
  while (!isEmpty(stack)) {
    int val = pop(stack);
    for (int i = 0; i < numCommands; i++) {
      int newVal = commands[i].call(val, &commands[i].ctx);
      if (newVal > 9999 || seen[newVal]) {
        continue;
      }
      seen[newVal] = true;
      push(stack, newVal);
    }
  }

  int64_t part2 = 0;
  for (size_t i = 0; i < sizeof(seen); i++) {
    if (seen[i]) {
      part2 += i;
    }
  }
  return part2;
}

int main(void) {
  char line[8192];
  fgets(line, sizeof(line), stdin);
  line[strcspn(line, "\r\n")] = '\0';
  splitLine(line);
  parseCommands(line);

  int64_t part1 = 0;

  bool seen[65535];
  for (int i = 0; i < numCommands; i++) {
    int64_t step1 = commands[i].call(0, &commands[i].ctx);
    LOG_DEBUG(labels[i]);
    LOG_DEBUG("\t(i: %d) %ld\n", i, step1);
    // Failed attempt at memoization. Not sure what the right way is.
    //    if (seen[step1]) {
    //      continue;
    //    }
    seen[step1] = true;
    for (int j = 0; j < numCommands; j++) {
      int64_t step2 = commands[j].call(step1, &commands[j].ctx);
      LOG_DEBUG(labels[j]);
      LOG_DEBUG("\t(i: %d, j: %d) %ld\n", i, j, step2);
      // Failed attempt at memoization. Not sure what the right way is.
      //      if (seen[step2]) {
      //        continue;
      //      }
      seen[step2] = true;
      for (int k = 0; k < numCommands; k++) {
        int64_t step3 = commands[k].call(step2, &commands[k].ctx);
        LOG_DEBUG(labels[k]);
        LOG_DEBUG("\t(i: %d, j: %d, k: %d) %ld\n", i, j, k, step3);
        seen[step3] = true;
      }
    }
  }

  for (size_t i = 0; i < sizeof(seen); i++) {
    if (seen[i]) {
      part1 += i;
    }
  }

  printf("Part 1: %" PRId64 "\n", part1);
  printf("Part 2: %" PRId64 "\n", solve2());

  return 0;
}

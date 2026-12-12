#include "../aoc.h"
#include <assert.h>
#include <ctype.h>
#include <float.h>
#include <inttypes.h>
#include <signal.h>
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
  double x;
  double y;
} Coord;

Coord newCoord(double x, double y) {
  Coord coord = {.x = x, .y = y};
  return coord;
}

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

void handle_sigterm(int sig) { _Exit(EXIT_SUCCESS); }

typedef struct Label {
  char data[7];
} Label;

Label newLabel(char *txt) {
  Label l = {};
  strcpy(l.data, txt);
  return l;
}

bool labelEq(Label left, Label right) {
  return strcmp(left.data, right.data) == 0;
}

typedef enum InstructionType {
  /** No information is known. Just a label. */
  NONE,
  /** Exact position known at `pos` */
  EXACT,
  /** Position known relative to `a`: `pos + a` */
  RELATIVE,
  /** Position halfway between `pos` and `a` */
  BETWEEN1,
  /** Position halfway between `a` and `b` */
  BETWEEN2,
} InstructionType;

typedef struct Instruction {
  Label label;
  Label a;
  Label b;
  Coord pos;
  InstructionType type;
} Instruction;

typedef struct Fmt {
  char data[127];
} Fmt;

Fmt fmtInstruction(Instruction instruction) {
  Fmt fmt = {};
  switch (instruction.type) {
  case NONE:
    snprintf(fmt.data, sizeof(fmt.data), "Instruction(type=NONE, label='%s')",
             instruction.label.data);
    break;
  case EXACT:
    snprintf(fmt.data, sizeof(fmt.data),
             "Instruction(type=EXACT, label='%s', pos=(%.1f,%.1f))",
             instruction.label.data, instruction.pos.x, instruction.pos.y);
    break;
  case RELATIVE:
    snprintf(fmt.data, sizeof(fmt.data),
             "Instruction(type=RELATIVE, label='%s', relativeTo='%s', "
             "offset=(%.1f,%.1f))",
             instruction.label.data, instruction.a.data, instruction.pos.x,
             instruction.pos.y);
    break;
  case BETWEEN1:
    snprintf(fmt.data, sizeof(fmt.data),
             "Instruction(type=BETWEEN1, label='%s', a='%s', b=(%.2f, %.2f))",
             instruction.label.data, instruction.a.data, instruction.pos.x,
             instruction.pos.y);
    break;
  case BETWEEN2:
    snprintf(fmt.data, sizeof(fmt.data),
             "Instruction(type=BETWEEN2, label='%s', a='%s', b='%s')",
             instruction.label.data, instruction.a.data, instruction.b.data);
    break;
  }
  // Ensure null-terminated
  fmt.data[sizeof(fmt.data) - 1] = '\0';
  return fmt;
}

Instruction newNone(Label label) {
  Instruction none = {.label = label, .type = NONE};
  return none;
}

Instruction newExact(Label label, Coord pos) {
  Instruction exact = {.label = label, .pos = pos, .type = EXACT};
  return exact;
}

Instruction newRelative(Label label, Label relativeTo, Coord offset) {
  Instruction relative = {
      .label = label, .a = relativeTo, .pos = offset, .type = RELATIVE};
  return relative;
}

Instruction newBetween2(Label label, Label a, Label b) {
  Instruction between2 = {.label = label, .a = a, .b = b, .type = BETWEEN2};
  return between2;
}

/**
 * Convert BETWEEN2 to BETWEEN1 in-place by passing in EXACT which matches a
 * or b. Returns `true` if conversion was successful.
 */
bool narrowBetween(Instruction *between2, const Instruction *exact) {
  if (exact->type != EXACT) {
    return false;
  }
  if (labelEq(exact->label, between2->a)) {
    // Swap a and b to prepare for next check
    strcpy(between2->a.data, between2->b.data);
    strcpy(between2->b.data, exact->label.data);
  }
  if (labelEq(exact->label, between2->b)) {
    // Clear b, update pos, and convert to BETWEEN1
    memset(between2->b.data, 0, sizeof(between2->b.data));
    between2->pos = exact->pos;
    between2->type = BETWEEN1;
    return true;
  }
  return false;
}

/** Convert BETWEEN1 to EXACT in-place. Return true if successfully resolved. */
bool resolveBetween1(Instruction *between1, const Instruction *exact) {
  if (exact->type != EXACT || !labelEq(between1->a, exact->label)) {
    return false;
  }
  // Clear out a, set pos, and update type.
  memset(between1->a.data, 0, sizeof(between1->a.data));
  between1->pos.x = (between1->pos.x + exact->pos.x) / 2;
  between1->pos.y = (between1->pos.y + exact->pos.y) / 2;
  between1->type = EXACT;
  return true;
}

/** Convert RELATIVE to EXACT in-place. Return true if successfully resolve. */
bool resolveRelative(Instruction *relative, const Instruction *exact) {
  if (relative->type != RELATIVE || exact->type != EXACT ||
      !labelEq(relative->a, exact->label)) {
    return false;
  }
  memset(relative->a.data, 0, sizeof(relative->a.data));
  relative->pos.x += exact->pos.x;
  relative->pos.y += exact->pos.y;
  relative->type = EXACT;
  return true;
}

bool resolve(Instruction *toResolve, const Instruction *evidence) {
  LOG_DEBUG("Resolving\n");
  LOG_DEBUG("  : %s\n", fmtInstruction(*toResolve).data);
  LOG_DEBUG("  : %s\n", fmtInstruction(*evidence).data);
  bool success = false;
  switch (toResolve->type) {
  case NONE:
    LOG_DEBUG("No data\n");
    return false;
  case EXACT:
    LOG_DEBUG("Already resolved\n");
    return false;
  case RELATIVE:
    success = resolveRelative(toResolve, evidence);
    break;
  case BETWEEN1:
    success = resolveBetween1(toResolve, evidence);
    break;
  case BETWEEN2:
    success = narrowBetween(toResolve, evidence);
    break;
  }
  if (success) {
    LOG_DEBUG("Success :)\n");
    LOG_DEBUG("  > %s\n", fmtInstruction(*toResolve).data);

  } else {
    LOG_DEBUG("Nothin'\n");
  }
  return false;
}

/** All parsed instructions, grouped by label. */
Instruction all[1024][3];

int main() {
  Instruction exact = newExact(newLabel("A"), newCoord(10, 20));
  Instruction relative =
      newRelative(newLabel("B"), exact.label, newCoord(-5, 5));
  Instruction between = newBetween2(newLabel("C"), exact.label, relative.label);

  Instruction instructions[3] = {exact, relative, between};
  bool again = true;
  while (again) {
    again = false;
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 3; j++) {
        if (i == j) {
          continue;
        }
        again = again || resolve(&instructions[i], &instructions[j]);
      }
    }
  }

  LOG_DEBUG("\n");
  for (int i = 0; i < 3; i++) {
    LOG_DEBUG("+ %s\n", fmtInstruction(instructions[i]).data);
  }

  return 0;
}

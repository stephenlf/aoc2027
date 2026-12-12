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

Instruction newNone() {
  Instruction none = {.type = NONE};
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
  // LOG_DEBUG("  : %s\n", fmtInstruction(*toResolve).data);
  // LOG_DEBUG("  : %s\n", fmtInstruction(*evidence).data);
  bool success = false;
  switch (toResolve->type) {
  case NONE:
    return false;
  case EXACT:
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
  // if (success) {
  //   LOG_DEBUG("  > %s\n", fmtInstruction(*toResolve).data);
  // } else {
  //   LOG_DEBUG("  ?\n");
  // }
  return success;
}

void voidInstruction(Instruction *toVoid) {
  LOG_DEBUG("Voiding %s\n", fmtInstruction(*toVoid).data);
  memset(toVoid, 0, sizeof(*toVoid));
}

/** List of instructions, grouped by label. */
#define LIST_SIZE 1024
#define SUBLIST_SIZE 3
typedef struct List {
  Instruction data[LIST_SIZE][SUBLIST_SIZE];
} List;

List *newList() {
  List *list = calloc(1, sizeof(List));
  return list;
}

void add(List *list, Instruction new) {
  int i = 0;
  while (true) {
    Instruction *instructions = list->data[i];
    if (instructions[0].type == NONE) {
      instructions[0] = new;
      return;
    }
    if (labelEq(instructions[0].label, new.label)) {
      for (int j = 1; j < 3; j++) {
        if (instructions[j].type == NONE) {
          instructions[j] = new;
          return;
        }
      }
      printf("!SUBLIST BUFFER SIZE TOO SMALL TO FIT %s\n",
             fmtInstruction(new).data);
    }
    i++;
  }
}

void printLabel(Instruction labels[3]);

void printList(List *list) {
  if (!getenv("DEBUG")) {
    return;
  }
  for (int i = 0; i < 1024; i++) {
    if (list->data[i][0].type == NONE) {
      return;
    }
    printf("%d - ", i);
    printLabel(list->data[i]);
  }
}

void printLabels(Instruction *labels, int numLabels);
void printLabel(Instruction labels[3]) {
  if (labels == NULL) {
    return;
  }
  if (labels[0].type == NONE) {
    return;
  }
  printf("%s: \n", labels[0].label.data);
  printLabels(labels, 3);
}

void printLabels(Instruction *labels, int numLabels) {
  if (numLabels == 0) {
    return;
  }
  for (int j = 0; j < numLabels; j++) {
    if (labels[j].type == NONE) {
      continue;
    }
    printf("  %s,\n", fmtInstruction(labels[j]).data);
  }
}

/** Find up to three instructions with a given label */
Instruction *find(List *list, Label label) {
  for (int i = 0; i < LIST_SIZE; i++) {
    if (list->data[i][0].type == NONE) {
      break;
    }
    if (labelEq(list->data[i][0].label, label)) {
      return list->data[i];
    }
  }
  return NULL;
}

/** Find everything that points at label, dependents included */
void search(List *list, Label label) {
  Instruction found[48];
  int numFound = 0;
  if (labelEq(newLabel(""), label)) {
    printf("CANNOT SEARCH FOR AN EMPTY LABEL\n");
  }
  for (int i = 0; i < LIST_SIZE; i++) {
    Instruction *labelledInstructions = list->data[i];
    if (labelledInstructions[0].type == NONE) {
      break;
    }
    for (int j = 0; j < SUBLIST_SIZE; j++) {
      Instruction instruction = labelledInstructions[j];
      if (instruction.type == NONE) {
        break;
      }
      if (labelEq(instruction.label, label) || labelEq(instruction.a, label) ||
          labelEq(instruction.b, label)) {
        found[numFound++] = instruction;
      }
    }
  }
  printLabels(found, numFound);
}

int countExact(List *list) {
  int acc = 0;
  for (int i = 0; i < LIST_SIZE; i++) {
    if (list->data[i][0].type == NONE) {
      break;
    }
    for (int j = 0; j < SUBLIST_SIZE; j++) {
      if (list->data[i][j].type == NONE) {
        break;
      }
      if (list->data[i][j].type == EXACT) {
        acc++;
      }
    }
  }
  return acc;
}

/** Find index of nth instance of c in s */
char *nthChar(char *s, char c, int n) {
  for (int i = 0; i < n; i++) {
    s = strchr(s, c) + 1;
    if (s == NULL) {
      return NULL;
    }
  }
  return s;
}

List *parseInstruction() {
  char line[1024];
  List *instructions = newList();
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    char *secondSpace = nthChar(line, ' ', 2);
    if (secondSpace == NULL) {
      continue;
    }

    Label label;
    Label a;
    Label b;
    Coord pos;
    Instruction instruction;
    switch (secondSpace[0]) {
    // ... is at ...
    case 'a':
      sscanf(line, "%s is at %lf,%lf", label.data, &pos.x, &pos.y);
      add(instructions, newExact(label, pos));
      break;

    // ... is between ...
    case 'b':
      sscanf(line, "%s is between %s and %s", label.data, a.data, b.data);
      add(instructions, newBetween2(label, a, b));
      break;

    // ... is +/- from ...
    case '+':
    case '-':
      sscanf(line, "%s is %lf,%lf from %s", label.data, &pos.x, &pos.y, a.data);
      add(instructions, newRelative(label, a, pos));
      add(instructions, newRelative(a, label, coMult(pos, -1)));
      break;
    default:
      printf("Cannot parse line! %s\n", line);
    }
    add(instructions, instruction);
  }
  return instructions;
}

int main() {
  List *all = parseInstruction();
  printList(all);
  LOG_DEBUG("Num solved: %d", countExact(all));

  bool again = true;
  int loopCount = 0;
  while (again) {
    LOG_DEBUG("scan %d\n", loopCount);
    again = false;
    for (int i = 0; i < LIST_SIZE; i++) {
      if (all->data[i][0].type == NONE) {
        break;
      }
      for (int j = 0; j < SUBLIST_SIZE; j++) {
        if (all->data[i][j].type == NONE) {
          break;
        }
        for (int m = 0; m < LIST_SIZE; m++) {
          if (i == m) {
            continue;
          }
          if (all->data[m][0].type == NONE) {
            break;
          }
          for (int n = 0; n < SUBLIST_SIZE; n++) {
            if (all->data[m][n].type == NONE) {
              break;
            }
            again = again || resolve(&all->data[i][j], &all->data[m][n]);
          }
        }
      }
    }
    loopCount++;
  }
  printList(all);
  LOG_DEBUG("Num solved: %d\n", countExact(all));
  printLabel(find(all, newLabel("SHOVEL")));
  search(all, newLabel("X"));

  free(all);

  return 0;
}

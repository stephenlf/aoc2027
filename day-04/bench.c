#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/cdefs.h>
#include <time.h>

/**
 * Build with:
 *
 * ```
gcc -O3 -g day-04/bench.c -o build/day-04-bench &&
  cat data/4.solve |
  build/day-04-bench
 * ```
 */

// Prevents the compiler from optimizing away the result
static inline void do_not_optimize(void *p) {
  __asm__ volatile("" : : "r,m"(p) : "memory");
}

static inline uint64_t now_ns(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

#define NUM_LINES 3983
#define LINE_WIDTH 8
char input[NUM_LINES][LINE_WIDTH] = {};

void loadInput() {
  for (int i = 0; i < NUM_LINES; i++) {
    char *line = input[i];
    fgets(line, LINE_WIDTH + 2, stdin);
    line[strcspn(line, "\r\n")] = '\0';
  }
}

void benchmark(int64_t (*p)(char input[NUM_LINES][LINE_WIDTH])) {
  const int intervals = 10;
  const int interval_size = 1000;
  int64_t sink = 0;

  // 1. Warmup loop (populates instruction/data caches)
  fprintf(stderr, "Warmup\n");
  for (int i = 0; i < 10000; i++) {
    sink = p(input);
    assert(sink == 7909); // Hardcoded solution unique to my input
    do_not_optimize(&sink);
  }

  // 2. Timed loop
  uint64_t lapTimes[intervals + 1] = {};
  fprintf(stderr, "Running\n");
  for (int i = 0; i < intervals; i++) {
    lapTimes[i] = now_ns();
    for (int j = 0; j < interval_size; j++) {
      sink = p(input);
      do_not_optimize(&sink);
    }
  }
  lapTimes[intervals] = now_ns();
  for (int i = 0; i < intervals; i++) {
    printf("%ld ", lapTimes[i + 1] - lapTimes[i]);
  }
  printf("\n");
}

/** Get minimum instruction count for a single line */
static inline __attribute__((always_inline)) int
solveLineNaive(char line[LINE_WIDTH]) {
  for (int mod = 1; mod <= LINE_WIDTH; mod++) {
    bool ok = true;
    for (int offset = 0; offset < mod; offset++) {
      char candidate = '\0';
      int curr = offset;
      for (int curr = offset; curr < LINE_WIDTH; curr += mod) {
        char currChar = line[curr];
        if (currChar == '\0') {
          break;
        }
        if (currChar == '?') {
          continue;
        }
        if (candidate == '\0') {
          candidate = currChar;
          continue;
        }
        if (candidate == currChar) {
          continue;
        }
        ok = false;
        break;
      }
      if (!ok) {
        break;
      }
    }
    if (ok) {
      return mod;
    }
  }
  __builtin_unreachable();
}

/**
 * Naive solution: Start with an instruction length (mod) of 1. Check that
 * all offsets modulo instruction length are either "?" or at most one other
 * character. If this is true, "mod" is the minimum instruction length.
 */
int64_t solveNaive(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  for (int lineId = 0; lineId < NUM_LINES; lineId++) {
    soln += solveLineNaive(input[lineId]);
  }
  return soln;
}

/** Hash input line and write to output line. */
static inline __attribute__((always_inline)) void
writeHashed(char inputLine[LINE_WIDTH], uint8_t hashedLine[LINE_WIDTH]) {
  for (int i = 0; i < LINE_WIDTH; i++) {
    char c = inputLine[i];
    if (c == '\0' || c == '?') {
      hashedLine[i] = 0xFF;
    } else {
      hashedLine[i] = 1u << (((c >> 2) ^ (c >> 3)) & 0b111);
    }
  }
}

/** Solve hashed line */
static inline __attribute__((always_inline)) int
solveHashedLine(uint8_t hashedLine[LINE_WIDTH]) {
  for (int mod = 1; mod < LINE_WIDTH; mod++) {
    bool ok = true;
    for (int offset = 0; offset < mod; offset++) {
      int acc = 0xFF;
      for (int i = offset; i < LINE_WIDTH; i += mod) {
        acc &= hashedLine[i];
      }
      if (acc == 0) {
        ok = false;
        break;
      }
    }
    if (ok) {
      return mod;
    }
  }
  __builtin_unreachable();
}

/**
 * Improvement 1: Instead of using many "if" blocks, instead use a perfect
 * hash and bitwise operations to run comparisons. In theory, we get better
 * branch predictability and simpler assembly. However, we pay the overhead
 * of hashing every input character. It may not be worth it.
 *
 */
int64_t solveSerialHash(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  uint8_t hashedLine[LINE_WIDTH];
  for (int lineId = 0; lineId < NUM_LINES; lineId++) {
    writeHashed(input[lineId], hashedLine);
    soln += solveHashedLine(hashedLine);
  }
  return soln;
}

uint8_t precompHash[NUM_LINES][LINE_WIDTH] = {};

void loadPrecompHash() {
  for (int line = 0; line < NUM_LINES; line++) {
    writeHashed(input[line], precompHash[line]);
  }
}

/**
 * Solving with the hash was slower. What if we prehash the input and operate
 * on that? Will my intuition about bit comparisons be correct?
 */
int64_t solvePrecompHash(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  for (int lineId = 0; lineId < NUM_LINES; lineId++) {
    soln += solveHashedLine(precompHash[lineId]);
  }
  return soln;
}

static inline __attribute__((always_inline)) int
solveJumpTableLine(char line[LINE_WIDTH]) {
  for (int mod = 1; mod < LINE_WIDTH; mod++) {
    bool ok = true;
    for (int offset = 0; offset < mod; offset++) {
      uint16_t curr = 0;
      for (int i = offset; i < LINE_WIDTH; i += mod) {
        switch (curr | line[i]) {
        // No new information. Continue.
        case 0x7272: // r r
        case 0x6f6f: // o o
        case 0x7979: // y y
        case 0x6767: // g g
        case 0x6262: // b b
        case 0x7676: // v v
        case 0x3f3f: // ? ?
        case 0x0000: // 0 0
        case 0x003f: // 0 ?
        case 0x3f00: // ? 0
        case 0x723f: // r ?
        case 0x7200: // r 0
        case 0x6f3f: // o ?
        case 0x6f00: // o 0
        case 0x793f: // y ?
        case 0x7900: // y 0
        case 0x673f: // g ?
        case 0x6700: // g 0
        case 0x623f: // b ?
        case 0x6200: // b 0
        case 0x763f: // v ?
        case 0x7600: // v 0
          break;
        // We can now assign a candidate instruction
        case 0x3f72: // ? r
        case 0x3f6f: // ? o
        case 0x3f79: // ? y
        case 0x3f67: // ? g
        case 0x3f62: // ? b
        case 0x3f76: // ? v
        case 0x0072: // 0 r
        case 0x006f: // 0 o
        case 0x0079: // 0 y
        case 0x0067: // 0 g
        case 0x0062: // 0 b
        case 0x0076: // 0 v
          curr = line[i] << 8;
          break;
        // Required instruction != candidate instruction. Fail
        case 0x726f: // r o
        case 0x7279: // r y
        case 0x7267: // r g
        case 0x7262: // r b
        case 0x7276: // r v
        case 0x6f72: // o r
        case 0x6f79: // o y
        case 0x6f67: // o g
        case 0x6f62: // o b
        case 0x6f76: // o v
        case 0x7972: // y r
        case 0x796f: // y o
        case 0x7967: // y g
        case 0x7962: // y b
        case 0x7976: // y v
        case 0x6772: // g r
        case 0x676f: // g o
        case 0x6779: // g y
        case 0x6762: // g b
        case 0x6776: // g v
        case 0x6272: // b r
        case 0x626f: // b o
        case 0x6279: // b y
        case 0x6267: // b g
        case 0x6276: // b v
        case 0x7672: // v r
        case 0x766f: // v o
        case 0x7679: // v y
        case 0x7667: // v g
        case 0x7662: // v b
          ok = false;
          break;
        }
        if (!ok) {
          break;
        }
      }
      if (!ok) {
        break;
      }
    }
    if (ok) {
      return mod;
    }
  }
  __builtin_unreachable();
}

/**
 * The precomputed hash was MUCH faster. But what about a jump table? That
 * doesn't need a precomputation step! It's just a state machine.
 */
int64_t solveJumpTable(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  for (int lineId = 0; lineId < NUM_LINES; lineId++) {
    soln += solveJumpTableLine(input[lineId]);
  }
  return soln;
}

/**
 * Treat each line as a single, 64-bit number and operate accordingly.
 *
 * New hash turns "?" and "\0" into 0x0. Must check for EXACTLY ONE bit set.
 *
 * Hash results:
 *   r: 00000010
 *   o: 00100000
 *   y: 00000001
 *   g: 00010000
 *   b: 00001000
 *   v: 00000100
 *   ?: 00000000
 *  \0: 00000000
 * Notice that the top two bits are 0.
 *
 * TODO: Benchmark hash against SIMD intrinsic __mm256_shuffle_epi8.
 */
static inline __attribute__((always_inline)) uint64_t hashSWAR(uint64_t line) {
  const uint64_t ones = 0x0101010101010101ULL;
  uint64_t h = ((line >> 2) ^ (line >> 3)) & 0x0707070707070707ULL;
  uint64_t x = ones;
  // Bitmask of bytes with first bit (rightmost) set
  uint64_t m1 = (h & ones) * 0xFF;
  // Bitmask of bytes with 2nd bit set
  uint64_t m2 = ((h >> 1) & ones) * 0xFF;
  // Bitmask of bytes with 3rd bit set
  uint64_t m4 = ((h >> 2) & ones) * 0xFF;
  // Bump flag left 1 if m1 mask set
  x = (x & ~m1) | ((x & m1) << 1);
  // Bump flag left 2 if m2 mask set
  x = (x & ~m2) | ((x & m2) << 2);
  // Bump flag left 4 if m4 mask set
  x = (x & ~m4) | ((x & m4) << 4);
  return (x >> 1) & 0x7F7F7F7F7F7F7F7F;
}

static inline __attribute__((always_inline)) bool hasConflict(uint64_t line) {
  const uint64_t HIGH = 0x8080808080808080ULL;
  const uint64_t ONE = 0x0101010101010101ULL;
  return (line & ((line | HIGH) - ONE)) != 0;
}

static inline __attribute__((always_inline)) int solveSWARLine(uint64_t line) {
  uint64_t hashed = hashSWAR(line);
  uint64_t r;

  // mod 1
  r = hashed | (hashed >> 32);
  r |= r >> 16;
  r |= r >> 8;
  if (!hasConflict(r & 0xFF))
    return 1;

  // mod 2
  r = hashed | (hashed >> 32);
  r |= r >> 16;
  if (!hasConflict(r & 0xFFFF))
    return 2;

  // mod 3
  r = hashed | (hashed >> 24) | (hashed >> 48);
  if (!hasConflict(r & 0xFFFFFF))
    return 3;
  for (unsigned n = 4; n < 8; n++) {
    r = hashed | (hashed >> (8 * n));
    if (!hasConflict(r))
      return n;
  }
  return 8;
}

int64_t solveSWAR(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  // Cast to array of 64-bit numbers
  uint64_t *data = (uint64_t *)input;
  for (int i = 0; i < NUM_LINES; i++) {
    uint64_t line = data[i];
    int count = solveSWARLine(line);
    soln += count;
  }
  return soln;
}

static inline __attribute__((always_inline)) int
solveAutoVectorLine(const uint64_t line) {
  uint64_t hashed = hashSWAR(line);
  uint64_t r;

  // mod 1
  r = hashed | (hashed >> 32);
  r |= r >> 16;
  r |= r >> 8;
  bool f1 = hasConflict(r & 0xFF);

  // mod 2
  r = hashed | (hashed >> 32);
  r |= r >> 16;
  bool f2 = hasConflict(r & 0xFFFF);

  // mod 3
  r = hashed | (hashed >> 24) | (hashed >> 48);
  bool f3 = hasConflict(r & 0xFFFFFF);

  r = hashed | (hashed >> (8 * 4));
  bool f4 = hasConflict(r);

  r = hashed | (hashed >> (8 * 5));
  bool f5 = hasConflict(r);
  r = hashed | (hashed >> (8 * 6));
  bool f6 = hasConflict(r);
  r = hashed | (hashed >> (8 * 7));
  bool f7 = hasConflict(r);

  return 1 + (f1) + (f1 & f2) + (f1 & f2 & f3) + (f1 & f2 & f3 & f4) +
         (f1 & f2 & f3 & f4 & f5) + (f1 & f2 & f3 & f4 & f5 & f6) +
         (f1 & f2 & f3 & f4 & f5 & f6 & f7);
}

int64_t solveAutoVector(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  // Cast to array of 64-bit numbers
  uint64_t *data = (uint64_t *)input;
  for (int i = 0; i < NUM_LINES; i++) {
    uint64_t line = data[i];
    int count = solveAutoVectorLine(line);
    soln += count;
  }
  return soln;
}

int64_t solveAutoVectorSimd4(char input[NUM_LINES][LINE_WIDTH]) {
  int64_t soln = 0;
  // Cast to array of 64-bit numbers
  uint64_t *data = (uint64_t *)input;
  for (int i = 0; i < NUM_LINES; i++) {
    uint64_t line;
    memcpy(&line, &data[i], sizeof(line));
    int count = solveAutoVectorLine(line);
    soln += count;
  }
  return soln;
}

int main(void) {
  loadInput();

  printf("solveNaive\n");
  fprintf(stderr, "solveNaive\n");
  benchmark(solveNaive);

  printf("solveSerialHash\n");
  fprintf(stderr, "solveSerialHash\n");
  benchmark(solveSerialHash);

  printf("solvePrecompHash\n");
  fprintf(stderr, "solvePrecompHash\n");
  loadPrecompHash();
  benchmark(solvePrecompHash);

  printf("solveJumpTable\n");
  fprintf(stderr, "solveJumpTable\n");
  benchmark(solveJumpTable);

  printf("solveSWAR\n");
  fprintf(stderr, "solveSWAR\n");
  benchmark(solveSWAR);

  printf("solveAutoVector\n");
  fprintf(stderr, "solveAutoVector\n");
  benchmark(solveAutoVector);

  // Weird quirk. Simply including this function (which is
  // identical to solveAutoVetcor) causes solveSWAR to speed
  // up to be even faster than solveAutoVector!
  // printf("solveAutoVectorSimd4\n");
  // fprintf(stderr, "solveAutoVectorSimd4\n");
  // benchmark(solveAutoVectorSimd4);

  return 0;
}

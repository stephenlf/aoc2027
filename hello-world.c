#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

int x = 42;
int64_t big = 100000000000;
double pi = 3.141;
char c = 'a';
bool flag = true;
const int limit = 100;

typedef struct {
  int a;
  int b;
} C;

int main(void) {
  printf("Hello, world!\n");
  C cs[] = {{1, 2}, {3, 4}};
  printf("%lu\n", sizeof(cs) / sizeof(C));
  printf("%d\n", cs[1].a);
  cs[0] = {5, 5};
  return 0;
}

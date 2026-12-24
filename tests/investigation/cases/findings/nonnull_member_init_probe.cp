#include <stdio.h>
#include <stddef.h>

typedef struct Node Node;
struct Node {
  int value;
  Node *next;
};

int main(void) {
  Node tail = { 2, NULL };
  Node head = { 1, &tail };
  printf("%d\n", head.value + head.next->value);
  return 0;
}

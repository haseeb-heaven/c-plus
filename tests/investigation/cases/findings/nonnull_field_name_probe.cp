#include <stdio.h>
#include <stdlib.h>
#include <cplus/cplus.h>

typedef struct Node Node;
struct Node {
  int value;
  CPLUS_NULLABLE Node *next;
};

int main(void) {
  int next = 41;
  Node *node = (Node *)malloc(sizeof(Node));
  if (node == NULL) {
    return 1;
  }
  node->value = next;
  node->next = NULL;
  printf("%d\n", node->value);
  free(node);
  return 0;
}

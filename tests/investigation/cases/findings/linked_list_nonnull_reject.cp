#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

typedef struct Node Node;
struct Node {
  int value;
  Node *next;
};

static void consume(Node *p) { (void)p; }

static Node *pick(Node *p) {
  if (p == NULL) {
    return NULL;
  }
  return p;
}

int main(void) {
  Node *head = NULL;
  consume(NULL);
  Node *p = pick(head);
  (void)p;
  return 0;
}

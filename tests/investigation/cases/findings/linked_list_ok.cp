#include <stdio.h>
#include <stdlib.h>
#include <cplus/cplus.h>

typedef struct Node Node;
struct Node {
  int value;
  CPLUS_NULLABLE Node *next;
};

static CPLUS_NULLABLE Node *node_new(int value) {
  Node *n = (Node *)malloc(sizeof(Node));
  if (n == NULL) {
    return NULL;
  }
  n->value = value;
  n->next = NULL;
  return n;
}

static CPLUS_NULLABLE Node *list_push(CPLUS_NULLABLE Node *head, int value) {
  CPLUS_NULLABLE Node *node = node_new(value);
  if (node == NULL) {
    return head;
  }
  node->next = head;
  return node;
}

static void list_free(CPLUS_NULLABLE Node *head) {
  while (head != NULL) {
    CPLUS_NULLABLE Node *next = head->next;
    free(head);
    head = next;
  }
}

int main(void) {
  CPLUS_NULLABLE Node *head = NULL;
  for (int i = 1; i <= 3; i++) {
    head = list_push(head, i);
  }
  printf("list:");
  for (CPLUS_NULLABLE Node *cur = head; cur != NULL; cur = cur->next) {
    printf(" %d", cur->value);
  }
  printf("\n");
  list_free(head);
  return 0;
}

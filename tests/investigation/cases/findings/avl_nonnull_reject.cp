#include <stddef.h>

typedef struct AvlNode AvlNode;
struct AvlNode {
  int key;
  AvlNode *left;
  AvlNode *right;
};

static AvlNode *empty_tree(void) {
  return NULL;
}

int main(void) {
  AvlNode *root = NULL;
  (void)root;
  root = empty_tree();
  return root == NULL;
}

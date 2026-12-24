#include <stdio.h>
#include <stdlib.h>

typedef struct TreeNode TreeNode;
struct TreeNode {
  int key;
  TreeNode *left;
  TreeNode *right;
};

static TreeNode *tree_new(int key) {
  TreeNode *n = (TreeNode *)malloc(sizeof(TreeNode));
  n->key = key;
  n->left = NULL;
  n->right = NULL;
  return n;
}

int main(void) {
  TreeNode *root = NULL;
  root = tree_new(5);
  (void)root;
  return 0;
}

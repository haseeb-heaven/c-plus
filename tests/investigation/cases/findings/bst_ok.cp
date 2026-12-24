#include <stdio.h>
#include <stdlib.h>
#include <cplus/cplus.h>

typedef struct TreeNode TreeNode;
struct TreeNode {
  int key;
  CPLUS_NULLABLE TreeNode *left;
  CPLUS_NULLABLE TreeNode *right;
};

static CPLUS_NULLABLE TreeNode *tree_new(int key) {
  TreeNode *n = (TreeNode *)malloc(sizeof(TreeNode));
  if (n == NULL) {
    return NULL;
  }
  n->key = key;
  n->left = NULL;
  n->right = NULL;
  return n;
}

static CPLUS_NULLABLE TreeNode *bst_insert(CPLUS_NULLABLE TreeNode *root, int key) {
  if (root == NULL) {
    return tree_new(key);
  }
  if (key < root->key) {
    root->left = bst_insert(root->left, key);
  } else if (key > root->key) {
    root->right = bst_insert(root->right, key);
  }
  return root;
}

static int bst_contains(CPLUS_NULLABLE TreeNode *root, int key) {
  if (root == NULL) {
    return 0;
  }
  if (key == root->key) {
    return 1;
  }
  if (key < root->key) {
    return bst_contains(root->left, key);
  }
  return bst_contains(root->right, key);
}

static void bst_print(CPLUS_NULLABLE TreeNode *root) {
  if (root == NULL) {
    return;
  }
  bst_print(root->left);
  printf(" %d", root->key);
  bst_print(root->right);
}

static void bst_free(CPLUS_NULLABLE TreeNode *root) {
  if (root == NULL) {
    return;
  }
  bst_free(root->left);
  bst_free(root->right);
  free(root);
}

int main(void) {
  CPLUS_NULLABLE TreeNode *root = NULL;
  int values[5] = {3, 1, 5, 2, 4};
  for (int i = 0; i < 5; i++) {
    root = bst_insert(root, values[i]);
  }
  printf("inorder:");
  bst_print(root);
  printf("\nfound 3=%d\n", bst_contains(root, 3));
  printf("missing 9=%d\n", bst_contains(root, 9));
  bst_free(root);
  return 0;
}

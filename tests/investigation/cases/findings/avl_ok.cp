#include <stdio.h>
#include <stdlib.h>
#include <cplus/cplus.h>

typedef struct AvlNode AvlNode;
struct AvlNode {
  int key;
  int height;
  CPLUS_NULLABLE AvlNode *left;
  CPLUS_NULLABLE AvlNode *right;
};

static int node_height(CPLUS_NULLABLE AvlNode *n) {
  return n == NULL ? 0 : n->height;
}

static int int_max(int a, int b) {
  return a > b ? a : b;
}

static void update_height(AvlNode *n) {
  n->height = 1 + int_max(node_height(n->left), node_height(n->right));
}

static int balance_factor(CPLUS_NULLABLE AvlNode *n) {
  if (n == NULL) {
    return 0;
  }
  return node_height(n->left) - node_height(n->right);
}

static CPLUS_NULLABLE AvlNode *avl_new(int key) {
  AvlNode *n = (AvlNode *)malloc(sizeof(AvlNode));
  if (n == NULL) {
    return NULL;
  }
  n->key = key;
  n->height = 1;
  n->left = NULL;
  n->right = NULL;
  return n;
}

static CPLUS_NULLABLE AvlNode *rotate_right(CPLUS_NULLABLE AvlNode *y) {
  if (y == NULL || y->left == NULL) {
    return y;
  }
  AvlNode *x = y->left;
  CPLUS_NULLABLE AvlNode *t = x->right;
  x->right = y;
  y->left = t;
  update_height(y);
  update_height(x);
  return x;
}

static CPLUS_NULLABLE AvlNode *rotate_left(CPLUS_NULLABLE AvlNode *x) {
  if (x == NULL || x->right == NULL) {
    return x;
  }
  AvlNode *y = x->right;
  CPLUS_NULLABLE AvlNode *t = y->left;
  y->left = x;
  x->right = t;
  update_height(x);
  update_height(y);
  return y;
}

static CPLUS_NULLABLE AvlNode *avl_insert(CPLUS_NULLABLE AvlNode *node, int key) {
  if (node == NULL) {
    return avl_new(key);
  }
  if (key < node->key) {
    node->left = avl_insert(node->left, key);
  } else if (key > node->key) {
    node->right = avl_insert(node->right, key);
  } else {
    return node;
  }
  update_height(node);
  int bf = balance_factor(node);
  if (bf > 1 && node->left != NULL) {
    if (key > node->left->key) {
      node->left = rotate_left(node->left);
    }
    return rotate_right(node);
  }
  if (bf < -1 && node->right != NULL) {
    if (key < node->right->key) {
      node->right = rotate_right(node->right);
    }
    return rotate_left(node);
  }
  return node;
}

static void avl_print(CPLUS_NULLABLE AvlNode *node) {
  if (node == NULL) {
    return;
  }
  avl_print(node->left);
  printf(" %d", node->key);
  avl_print(node->right);
}

static void avl_free(CPLUS_NULLABLE AvlNode *node) {
  if (node == NULL) {
    return;
  }
  avl_free(node->left);
  avl_free(node->right);
  free(node);
}

int main(void) {
  CPLUS_NULLABLE AvlNode *root = NULL;
  int values[7] = {4, 2, 6, 1, 3, 5, 7};
  for (int i = 0; i < 7; i++) {
    root = avl_insert(root, values[i]);
  }
  printf("height=%d\n", node_height(root));
  printf("inorder:");
  avl_print(root);
  printf("\n");
  avl_free(root);
  return 0;
}

#ifndef AVL_TREE_H
#define AVL_TREE_H

#include "event.h"

// AVL tree node
typedef struct AVLNode {
    Event event;
    int height;
    struct AVLNode* left;
    struct AVLNode* right;
} AVLNode;

// AVL tree structure
typedef struct {
    AVLNode* root;
    int size;
} AVLTree;

// Core operations
AVLTree* avl_tree_create();
void avl_tree_insert(AVLTree* tree, const Event* event);
void avl_tree_delete(AVLTree* tree, int event_id);
AVLNode* avl_tree_search(AVLTree* tree, int event_id);

// Retrieval operations
Event* avl_tree_get_all_sorted(AVLTree* tree, int* count);
Event* avl_tree_get_range(AVLTree* tree, time_t start, time_t end, int* count);
void avl_tree_free(AVLTree* tree);

#endif // AVL_TREE_H
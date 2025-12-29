#include "avl_tree.h"
#include <stdlib.h>
#include <string.h>

// Helper functions
static int max(int a, int b) { return (a > b) ? a : b; }

static int height(AVLNode* node) {
    return node ? node->height : 0;
}

static int balance_factor(AVLNode* node) {
    return node ? height(node->left) - height(node->right) : 0;
}

static void update_height(AVLNode* node) {
    node->height = 1 + max(height(node->left), height(node->right));
}

// Create AVL tree
AVLTree* avl_tree_create() {
    AVLTree* tree = (AVLTree*)malloc(sizeof(AVLTree));
    tree->root = NULL;
    tree->size = 0;
    return tree;
}

// Create new AVL node
static AVLNode* create_avl_node(const Event* event) {
    AVLNode* node = (AVLNode*)malloc(sizeof(AVLNode));
    event_copy(&node->event, event);
    node->height = 1;
    node->left = node->right = NULL;
    return node;
}

// Rotation operations for balancing
static AVLNode* rotate_right(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    
    x->right = y;
    y->left = T2;
    
    update_height(y);
    update_height(x);
    return x;
}

static AVLNode* rotate_left(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;
    
    y->left = x;
    x->right = T2;
    
    update_height(x);
    update_height(y);
    return y;
}

// Balance node after insertion/deletion
static AVLNode* balance_node(AVLNode* node) {
    update_height(node);
    int balance = balance_factor(node);
    
    // Left-Left case
    if (balance > 1 && balance_factor(node->left) >= 0)
        return rotate_right(node);
    
    // Left-Right case
    if (balance > 1 && balance_factor(node->left) < 0) {
        node->left = rotate_left(node->left);
        return rotate_right(node);
    }
    
    // Right-Right case
    if (balance < -1 && balance_factor(node->right) <= 0)
        return rotate_left(node);
    
    // Right-Left case
    if (balance < -1 && balance_factor(node->right) > 0) {
        node->right = rotate_right(node->right);
        return rotate_left(node);
    }
    
    return node;
}

// Insert helper - recursive with balancing
static AVLNode* insert_helper(AVLNode* node, const Event* event) {
    if (!node) return create_avl_node(event);
    
    if (event->start_time < node->event.start_time)
        node->left = insert_helper(node->left, event);
    else
        node->right = insert_helper(node->right, event);
    
    return balance_node(node);
}

void avl_tree_insert(AVLTree* tree, const Event* event) {
    tree->root = insert_helper(tree->root, event);
    tree->size++;
}

// Search by ID
static AVLNode* search_helper(AVLNode* node, int event_id) {
    if (!node) return NULL;
    if (node->event.id == event_id) return node;
    
    AVLNode* left_result = search_helper(node->left, event_id);
    if (left_result) return left_result;
    return search_helper(node->right, event_id);
}

AVLNode* avl_tree_search(AVLTree* tree, int event_id) {
    return search_helper(tree->root, event_id);
}

// Find minimum node
static AVLNode* find_min_avl(AVLNode* node) {
    while (node->left) node = node->left;
    return node;
}

// Delete helper with balancing
static AVLNode* delete_helper(AVLNode* node, int event_id, int* found) {
    if (!node) return NULL;
    
    if (node->event.id == event_id) {
        *found = 1;
        // Node with only one child or no child
        if (!node->left || !node->right) {
            AVLNode* temp = node->left ? node->left : node->right;
            free(node);
            return temp;
        }
        
        // Node with two children
        AVLNode* successor = find_min_avl(node->right);
        event_copy(&node->event, &successor->event);
        node->right = delete_helper(node->right, successor->event.id, found);
    } else {
        node->left = delete_helper(node->left, event_id, found);
        node->right = delete_helper(node->right, event_id, found);
    }
    
    return node ? balance_node(node) : NULL;
}

void avl_tree_delete(AVLTree* tree, int event_id) {
    int found = 0;
    tree->root = delete_helper(tree->root, event_id, &found);
    if (found) tree->size--;
}

// In-order traversal to get sorted events
static void inorder_helper(AVLNode* node, Event** results, int* index) {
    if (!node) return;
    inorder_helper(node->left, results, index);
    event_copy(&(*results)[*index], &node->event);
    (*index)++;
    inorder_helper(node->right, results, index);
}

Event* avl_tree_get_all_sorted(AVLTree* tree, int* count) {
    *count = tree->size;
    if (*count == 0) return NULL;
    
    Event* results = (Event*)malloc((*count) * sizeof(Event));
    int index = 0;
    inorder_helper(tree->root, &results, &index);
    return results;
}

// Get events in time range
static void range_helper(AVLNode* node, time_t start, time_t end, Event** results, int* count, int* capacity) {
    if (!node) return;
    
    // Check left subtree
    if (node->event.start_time > start)
        range_helper(node->left, start, end, results, count, capacity);
    
    // Check current node
    if (node->event.start_time >= start && node->event.start_time <= end) {
        if (*count >= *capacity) {
            *capacity *= 2;
            *results = (Event*)realloc(*results, (*capacity) * sizeof(Event));
        }
        event_copy(&(*results)[*count], &node->event);
        (*count)++;
    }
    
    // Check right subtree
    if (node->event.start_time < end)
        range_helper(node->right, start, end, results, count, capacity);
}

Event* avl_tree_get_range(AVLTree* tree, time_t start, time_t end, int* count) {
    *count = 0;
    int capacity = 10;
    Event* results = (Event*)malloc(capacity * sizeof(Event));
    
    range_helper(tree->root, start, end, &results, count, &capacity);
    return results;
}

// Free tree
static void free_avl_nodes(AVLNode* node) {
    if (!node) return;
    free_avl_nodes(node->left);
    free_avl_nodes(node->right);
    free(node);
}

void avl_tree_free(AVLTree* tree) {
    free_avl_nodes(tree->root);
    free(tree);
}
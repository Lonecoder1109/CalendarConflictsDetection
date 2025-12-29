#include "interval_tree.h"
#include <stdlib.h>
#include <string.h>

// Helper: Create new interval node
static IntervalNode* create_node(const Event* event) {
    IntervalNode* node = (IntervalNode*)malloc(sizeof(IntervalNode));
    event_copy(&node->event, event);
    node->max_end = event->end_time;
    node->left = node->right = NULL;
    return node;
}

// Helper: Update max_end for a node
static void update_max_end(IntervalNode* node) {
    node->max_end = node->event.end_time;
    if (node->left && node->left->max_end > node->max_end)
        node->max_end = node->left->max_end;
    if (node->right && node->right->max_end > node->max_end)
        node->max_end = node->right->max_end;
}

// Create interval tree
IntervalTree* interval_tree_create() {
    IntervalTree* tree = (IntervalTree*)malloc(sizeof(IntervalTree));
    tree->root = NULL;
    tree->size = 0;
    return tree;
}

// Insert helper - recursive BST insertion by start time
static IntervalNode* insert_helper(IntervalNode* node, const Event* event) {
    if (!node) return create_node(event);
    
    if (event->start_time < node->event.start_time)
        node->left = insert_helper(node->left, event);
    else
        node->right = insert_helper(node->right, event);
    
    update_max_end(node);
    return node;
}

void interval_tree_insert(IntervalTree* tree, const Event* event) {
    tree->root = insert_helper(tree->root, event);
    tree->size++;
}

// Search helper - find node by event ID
static IntervalNode* search_helper(IntervalNode* node, int event_id) {
    if (!node) return NULL;
    if (node->event.id == event_id) return node;
    
    IntervalNode* left_result = search_helper(node->left, event_id);
    if (left_result) return left_result;
    return search_helper(node->right, event_id);
}

IntervalNode* interval_tree_search(IntervalTree* tree, int event_id) {
    return search_helper(tree->root, event_id);
}

// Delete helper - standard BST deletion
static IntervalNode* find_min(IntervalNode* node) {
    while (node->left) node = node->left;
    return node;
}

static IntervalNode* delete_helper(IntervalNode* node, int event_id, int* found) {
    if (!node) return NULL;
    
    if (node->event.id == event_id) {
        *found = 1;
        // Case 1: Leaf node
        if (!node->left && !node->right) {
            free(node);
            return NULL;
        }
        // Case 2: One child
        if (!node->left) {
            IntervalNode* temp = node->right;
            free(node);
            return temp;
        }
        if (!node->right) {
            IntervalNode* temp = node->left;
            free(node);
            return temp;
        }
        // Case 3: Two children
        IntervalNode* successor = find_min(node->right);
        event_copy(&node->event, &successor->event);
        node->right = delete_helper(node->right, successor->event.id, found);
    } else {
        node->left = delete_helper(node->left, event_id, found);
        node->right = delete_helper(node->right, event_id, found);
    }
    
    if (node) update_max_end(node);
    return node;
}

void interval_tree_delete(IntervalTree* tree, int event_id) {
    int found = 0;
    tree->root = delete_helper(tree->root, event_id, &found);
    if (found) tree->size--;
}

// Find conflicts - O(log n + k) algorithm
static void find_conflicts_helper(IntervalNode* node, const Event* event, Event** results, int* count, int* capacity) {
    if (!node) return;
    
    // Pruning: if max_end in subtree < event start, no conflicts possible
    if (node->max_end < event->start_time) return;
    
    // Check left subtree
    find_conflicts_helper(node->left, event, results, count, capacity);
    
    // Check current node
    if (events_overlap(&node->event, event) && node->event.id != event->id) {
        // Expand array if needed
        if (*count >= *capacity) {
            *capacity *= 2;
            *results = (Event*)realloc(*results, (*capacity) * sizeof(Event));
        }
        event_copy(&(*results)[*count], &node->event);
        (*count)++;
    }
    
    // Check right subtree only if current node starts before event ends
    if (node->event.start_time < event->end_time)
        find_conflicts_helper(node->right, event, results, count, capacity);
}

Event* interval_tree_find_conflicts(IntervalTree* tree, const Event* event, int* count) {
    *count = 0;
    int capacity = 10;
    Event* results = (Event*)malloc(capacity * sizeof(Event));
    
    find_conflicts_helper(tree->root, event, &results, count, &capacity);
    return results;
}

// Free tree - post-order traversal
static void free_nodes(IntervalNode* node) {
    if (!node) return;
    free_nodes(node->left);
    free_nodes(node->right);
    free(node);
}

void interval_tree_free(IntervalTree* tree) {
    free_nodes(tree->root);
    free(tree);
}
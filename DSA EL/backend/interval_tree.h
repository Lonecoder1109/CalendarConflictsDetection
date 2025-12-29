#ifndef INTERVAL_TREE_H
#define INTERVAL_TREE_H

#include "event.h"

// Interval tree node storing event intervals
typedef struct IntervalNode {
    Event event;                      // Event data
    time_t max_end;                   // Max end time in subtree (for pruning)
    struct IntervalNode* left;
    struct IntervalNode* right;
} IntervalNode;

// Interval tree structure
typedef struct {
    IntervalNode* root;
    int size;
} IntervalTree;

// Core operations
IntervalTree* interval_tree_create();
void interval_tree_insert(IntervalTree* tree, const Event* event);
void interval_tree_delete(IntervalTree* tree, int event_id);
IntervalNode* interval_tree_search(IntervalTree* tree, int event_id);

// Conflict detection - returns array of conflicting events
Event* interval_tree_find_conflicts(IntervalTree* tree, const Event* event, int* count);
void interval_tree_free(IntervalTree* tree);

#endif // INTERVAL_TREE_H
#ifndef CALENDAR_H
#define CALENDAR_H

#include "event.h"
#include "interval_tree.h"
#include "avl_tree.h"
#include "min_heap.h"
#include "stack.h"
#include "hashmap.h"

// Calendar system integrating all data structures
typedef struct {
    IntervalTree* interval_tree;   // Conflict detection
    AVLTree* avl_tree;             // Chronological order
    MinHeap* min_heap;             // Next event tracking
    Stack* undo_stack;             // Undo operations
    HashMap* hashmap;              // Fast lookup
    int next_event_id;             // Auto-increment ID
} Calendar;

// Calendar operations
Calendar* calendar_create();
// Add event - O(log n) total
int calendar_add_event(Calendar* cal, const char* title, const char* desc, 
                       time_t start, time_t end, int priority, int type, const char* subtype);
int calendar_delete_event(Calendar* cal, int event_id);
// Modify event - O(log n)
int calendar_modify_event(Calendar* cal, int event_id, const char* title, 
                          const char* desc, time_t start, time_t end, int priority, int type, const char* subtype);
Event* calendar_search_event(Calendar* cal, int event_id);
Event* calendar_get_all_events(Calendar* cal, int* count);
Event* calendar_get_conflicts(Calendar* cal, int event_id, int* count);
Event* calendar_get_next_event(Calendar* cal);
int calendar_undo(Calendar* cal);
Event* calendar_suggest_slots(Calendar* cal, time_t start, time_t end, 
                               int duration_minutes, int* count);
void calendar_free(Calendar* cal);

#endif // CALENDAR_H
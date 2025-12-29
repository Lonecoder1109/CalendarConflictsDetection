#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include "event.h"

// Min-heap structure for tracking next upcoming event
typedef struct {
    Event* events;     // Dynamic array of events
    int size;          // Current number of events
    int capacity;      // Maximum capacity
} MinHeap;

// Core operations
MinHeap* min_heap_create(int capacity);
void min_heap_insert(MinHeap* heap, const Event* event);
void min_heap_delete(MinHeap* heap, int event_id);
Event* min_heap_peek(MinHeap* heap);  // Get next upcoming event
Event min_heap_extract_min(MinHeap* heap);
void min_heap_rebuild(MinHeap* heap, Event* events, int count);
void min_heap_free(MinHeap* heap);

#endif // MIN_HEAP_H
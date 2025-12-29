#include "min_heap.h"
#include <stdlib.h>
#include <string.h>

// Helper functions
static int parent(int i) { return (i - 1) / 2; }
static int left_child(int i) { return 2 * i + 1; }
static int right_child(int i) { return 2 * i + 2; }

static void swap(Event* a, Event* b) {
    Event temp = *a;
    *a = *b;
    *b = temp;
}

// Create min-heap
MinHeap* min_heap_create(int capacity) {
    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->events = (Event*)malloc(capacity * sizeof(Event));
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

// Heapify up after insertion
static void heapify_up(MinHeap* heap, int index) {
    while (index > 0) {
        int par = parent(index);
        if (heap->events[index].start_time >= heap->events[par].start_time)
            break;
        swap(&heap->events[index], &heap->events[par]);
        index = par;
    }
}

// Insert event - O(log n)
void min_heap_insert(MinHeap* heap, const Event* event) {
    // Expand if needed
    if (heap->size >= heap->capacity) {
        heap->capacity *= 2;
        heap->events = (Event*)realloc(heap->events, heap->capacity * sizeof(Event));
    }
    
    event_copy(&heap->events[heap->size], event);
    heapify_up(heap, heap->size);
    heap->size++;
}

// Heapify down after deletion
static void heapify_down(MinHeap* heap, int index) {
    while (1) {
        int smallest = index;
        int left = left_child(index);
        int right = right_child(index);
        
        if (left < heap->size && heap->events[left].start_time < heap->events[smallest].start_time)
            smallest = left;
        if (right < heap->size && heap->events[right].start_time < heap->events[smallest].start_time)
            smallest = right;
        
        if (smallest == index) break;
        
        swap(&heap->events[index], &heap->events[smallest]);
        index = smallest;
    }
}

// Delete event by ID - O(n) to find, O(log n) to delete
void min_heap_delete(MinHeap* heap, int event_id) {
    // Find event
    int index = -1;
    for (int i = 0; i < heap->size; i++) {
        if (heap->events[i].id == event_id) {
            index = i;
            break;
        }
    }
    
    if (index == -1) return;
    
    // Replace with last element
    heap->events[index] = heap->events[heap->size - 1];
    heap->size--;
    
    // Restore heap property
    if (index < heap->size) {
        heapify_up(heap, index);
        heapify_down(heap, index);
    }
}

// Peek at minimum (next upcoming event) - O(1)
Event* min_heap_peek(MinHeap* heap) {
    if (heap->size == 0) return NULL;
    return &heap->events[0];
}

// Extract minimum - O(log n)
Event min_heap_extract_min(MinHeap* heap) {
    Event min_event = heap->events[0];
    heap->events[0] = heap->events[heap->size - 1];
    heap->size--;
    heapify_down(heap, 0);
    return min_event;
}

// Rebuild heap from array - O(n)
void min_heap_rebuild(MinHeap* heap, Event* events, int count) {
    heap->size = 0;
    
    // Ensure capacity
    if (count > heap->capacity) {
        heap->capacity = count * 2;
        heap->events = (Event*)realloc(heap->events, heap->capacity * sizeof(Event));
    }
    
    // Copy events
    for (int i = 0; i < count; i++) {
        event_copy(&heap->events[i], &events[i]);
    }
    heap->size = count;
    
    // Build heap from bottom up
    for (int i = (heap->size / 2) - 1; i >= 0; i--) {
        heapify_down(heap, i);
    }
}

// Free heap
void min_heap_free(MinHeap* heap) {
    free(heap->events);
    free(heap);
}
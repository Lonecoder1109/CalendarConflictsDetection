#ifndef HASHMAP_H
#define HASHMAP_H

#include "event.h"

// Hash map entry with chaining
typedef struct HashEntry {
    int key;                    // Event ID
    Event event;                // Event data
    struct HashEntry* next;     // Chain for collision
} HashEntry;

// Hash map structure
typedef struct {
    HashEntry** buckets;        // Array of bucket chains
    int size;                   // Number of elements
    int capacity;               // Number of buckets
} HashMap;

// Core operations
HashMap* hashmap_create(int capacity);
void hashmap_insert(HashMap* map, const Event* event);
Event* hashmap_get(HashMap* map, int event_id);
void hashmap_delete(HashMap* map, int event_id);
int hashmap_contains(HashMap* map, int event_id);
void hashmap_free(HashMap* map);

#endif // HASHMAP_H
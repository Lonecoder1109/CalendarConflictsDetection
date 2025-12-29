#include "hashmap.h"
#include <stdlib.h>
#include <string.h>

// Hash function
static unsigned int hash(int key, int capacity) {
    return (unsigned int)key % capacity;
}

// Create hash map
HashMap* hashmap_create(int capacity) {
    HashMap* map = (HashMap*)malloc(sizeof(HashMap));
    map->buckets = (HashEntry**)calloc(capacity, sizeof(HashEntry*));
    map->size = 0;
    map->capacity = capacity;
    return map;
}

// Insert or update event - O(1) average
void hashmap_insert(HashMap* map, const Event* event) {
    unsigned int index = hash(event->id, map->capacity);
    HashEntry* entry = map->buckets[index];
    
    // Check if key exists (update)
    while (entry) {
        if (entry->key == event->id) {
            event_copy(&entry->event, event);
            return;
        }
        entry = entry->next;
    }
    
    // Insert new entry at head
    HashEntry* new_entry = (HashEntry*)malloc(sizeof(HashEntry));
    new_entry->key = event->id;
    event_copy(&new_entry->event, event);
    new_entry->next = map->buckets[index];
    map->buckets[index] = new_entry;
    map->size++;
    
    // Resize if load factor > 0.75
    if ((float)map->size / map->capacity > 0.75) {
        int old_capacity = map->capacity;
        HashEntry** old_buckets = map->buckets;
        
        map->capacity *= 2;
        map->buckets = (HashEntry**)calloc(map->capacity, sizeof(HashEntry*));
        map->size = 0;
        
        // Rehash all entries
        for (int i = 0; i < old_capacity; i++) {
            HashEntry* entry = old_buckets[i];
            while (entry) {
                HashEntry* next = entry->next;
                hashmap_insert(map, &entry->event);
                free(entry);
                entry = next;
            }
        }
        free(old_buckets);
    }
}

// Get event by ID - O(1) average
Event* hashmap_get(HashMap* map, int event_id) {
    unsigned int index = hash(event_id, map->capacity);
    HashEntry* entry = map->buckets[index];
    
    while (entry) {
        if (entry->key == event_id)
            return &entry->event;
        entry = entry->next;
    }
    
    return NULL;
}

// Delete event - O(1) average
void hashmap_delete(HashMap* map, int event_id) {
    unsigned int index = hash(event_id, map->capacity);
    HashEntry* entry = map->buckets[index];
    HashEntry* prev = NULL;
    
    while (entry) {
        if (entry->key == event_id) {
            if (prev)
                prev->next = entry->next;
            else
                map->buckets[index] = entry->next;
            
            free(entry);
            map->size--;
            return;
        }
        prev = entry;
        entry = entry->next;
    }
}

// Check if event exists
int hashmap_contains(HashMap* map, int event_id) {
    return hashmap_get(map, event_id) != NULL;
}

// Free hash map
void hashmap_free(HashMap* map) {
    for (int i = 0; i < map->capacity; i++) {
        HashEntry* entry = map->buckets[i];
        while (entry) {
            HashEntry* next = entry->next;
            free(entry);
            entry = next;
        }
    }
    free(map->buckets);
    free(map);
}
#include "calendar.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Create calendar system
Calendar* calendar_create() {
    Calendar* cal = (Calendar*)malloc(sizeof(Calendar));
    cal->interval_tree = interval_tree_create();
    cal->avl_tree = avl_tree_create();
    cal->min_heap = min_heap_create(100);
    cal->undo_stack = stack_create(100);
    cal->hashmap = hashmap_create(100);
    cal->next_event_id = 1;
    return cal;
}

// Add event - O(log n) total
int calendar_add_event(Calendar* cal, const char* title, const char* desc,
                       time_t start, time_t end, int priority, int type, const char* subtype) {
    if (start >= end) return -1;
    
    // Check daily limit (7 events)
    struct tm tm_copy;
    struct tm *tm_info = localtime(&start);
    if (tm_info) tm_copy = *tm_info;
    else return -1;

    tm_copy.tm_hour = 0; tm_copy.tm_min = 0; tm_copy.tm_sec = 0;
    time_t day_start = mktime(&tm_copy);
    
    tm_copy.tm_hour = 23; tm_copy.tm_min = 59; tm_copy.tm_sec = 59;
    time_t day_end = mktime(&tm_copy);

    int count = 0;
    Event* day_events = avl_tree_get_range(cal->avl_tree, day_start, day_end, &count);
    if (day_events) free(day_events);

    if (count >= 7) return -2; // Daily limit reached

    // Create event
    Event event;
    event.id = cal->next_event_id++;
    strncpy(event.title, title, sizeof(event.title) - 1);
    event.title[sizeof(event.title) - 1] = '\0';
    strncpy(event.description, desc, sizeof(event.description) - 1);
    event.description[sizeof(event.description) - 1] = '\0';
    event.start_time = start;
    event.end_time = end;
    event.priority = priority;
    event.type = type;
    strncpy(event.subtype, subtype, sizeof(event.subtype) - 1);
    event.subtype[sizeof(event.subtype) - 1] = '\0';
    
    // Add to all data structures
    interval_tree_insert(cal->interval_tree, &event);
    avl_tree_insert(cal->avl_tree, &event);
    min_heap_insert(cal->min_heap, &event);
    hashmap_insert(cal->hashmap, &event);
    
    // Record operation for undo
    Operation op;
    op.type = OP_ADD;
    event_copy(&op.event, &event);
    stack_push(cal->undo_stack, &op);
    
    return event.id;
}

// Delete event - O(log n) total
int calendar_delete_event(Calendar* cal, int event_id) {
    Event* event = hashmap_get(cal->hashmap, event_id);
    if (!event) return 0;
    
    // Save for undo
    Operation op;
    op.type = OP_DELETE;
    event_copy(&op.event, event);
    stack_push(cal->undo_stack, &op);
    
    // Remove from all structures
    interval_tree_delete(cal->interval_tree, event_id);
    avl_tree_delete(cal->avl_tree, event_id);
    min_heap_delete(cal->min_heap, event_id);
    hashmap_delete(cal->hashmap, event_id);
    
    return 1;
}

// Modify event - O(log n)
int calendar_modify_event(Calendar* cal, int event_id, const char* title,
                          const char* desc, time_t start, time_t end, int priority, int type, const char* subtype) {
    Event* old_event = hashmap_get(cal->hashmap, event_id);
    if (!old_event) return 0;
    if (start >= end) return 0;

    // Check daily limit for the NEW date
    struct tm tm_copy;
    struct tm *tm_info = localtime(&start);
    if (tm_info) tm_copy = *tm_info;
    else return 0;

    tm_copy.tm_hour = 0; tm_copy.tm_min = 0; tm_copy.tm_sec = 0;
    time_t day_start = mktime(&tm_copy);
    
    tm_copy.tm_hour = 23; tm_copy.tm_min = 59; tm_copy.tm_sec = 59;
    time_t day_end = mktime(&tm_copy);

    int count = 0;
    Event* day_events = avl_tree_get_range(cal->avl_tree, day_start, day_end, &count);
    
    int self_in_day = 0;
    for (int i = 0; i < count; i++) {
        if (day_events[i].id == event_id) {
            self_in_day = 1;
            break;
        }
    }
    if (day_events) free(day_events);

    // If moving to a day that has 7 events, and successfuly moving in (not already there), block it.
    // If we are already there, count includes us, so 7 is ok (we stay).
    // If not there, count is others. If count >= 7, we can't add another.
    if (!self_in_day && count >= 7) return -2;

    
    // Save old state for undo
    Operation op;
    op.type = OP_MODIFY;
    event_copy(&op.old_event, old_event);
    
    // Create new event
    Event new_event;
    event_copy(&new_event, old_event);
    strncpy(new_event.title, title, sizeof(new_event.title) - 1);
    new_event.title[sizeof(new_event.title) - 1] = '\0';
    strncpy(new_event.description, desc, sizeof(new_event.description) - 1);
    new_event.description[sizeof(new_event.description) - 1] = '\0';
    new_event.start_time = start;
    new_event.end_time = end;
    new_event.priority = priority;
    new_event.type = type;
    strncpy(new_event.subtype, subtype, sizeof(new_event.subtype) - 1);
    new_event.subtype[sizeof(new_event.subtype) - 1] = '\0';
    
    event_copy(&op.event, &new_event);
    stack_push(cal->undo_stack, &op);
    
    // Delete old and insert new (simpler than in-place update)
    interval_tree_delete(cal->interval_tree, event_id);
    avl_tree_delete(cal->avl_tree, event_id);
    min_heap_delete(cal->min_heap, event_id);
    
    interval_tree_insert(cal->interval_tree, &new_event);
    avl_tree_insert(cal->avl_tree, &new_event);
    min_heap_insert(cal->min_heap, &new_event);
    hashmap_insert(cal->hashmap, &new_event);
    
    return 1;
}

// Search event - O(1) via hashmap
Event* calendar_search_event(Calendar* cal, int event_id) {
    return hashmap_get(cal->hashmap, event_id);
}

// Get all events sorted - O(n)
Event* calendar_get_all_events(Calendar* cal, int* count) {
    return avl_tree_get_all_sorted(cal->avl_tree, count);
}

// Get conflicts for event - O(log n + k)
Event* calendar_get_conflicts(Calendar* cal, int event_id, int* count) {
    Event* event = hashmap_get(cal->hashmap, event_id);
    if (!event) {
        *count = 0;
        return NULL;
    }
    return interval_tree_find_conflicts(cal->interval_tree, event, count);
}

// Get next upcoming event - O(1)
Event* calendar_get_next_event(Calendar* cal) {
    // Filter out past events
    time_t now = time(NULL);
    while (cal->min_heap->size > 0) {
        Event* next = min_heap_peek(cal->min_heap);
        if (next->start_time >= now)
            return next;
        min_heap_extract_min(cal->min_heap);
    }
    return NULL;
}

// Undo last operation - O(log n)
int calendar_undo(Calendar* cal) {
    Operation* op = stack_pop(cal->undo_stack);
    if (!op) return 0;
    
    switch (op->type) {
        case OP_ADD:
            // Undo add by deleting
            interval_tree_delete(cal->interval_tree, op->event.id);
            avl_tree_delete(cal->avl_tree, op->event.id);
            min_heap_delete(cal->min_heap, op->event.id);
            hashmap_delete(cal->hashmap, op->event.id);
            break;
            
        case OP_DELETE:
            // Undo delete by adding back
            interval_tree_insert(cal->interval_tree, &op->event);
            avl_tree_insert(cal->avl_tree, &op->event);
            min_heap_insert(cal->min_heap, &op->event);
            hashmap_insert(cal->hashmap, &op->event);
            break;
            
        case OP_MODIFY:
            // Undo modify by restoring old state
            interval_tree_delete(cal->interval_tree, op->event.id);
            avl_tree_delete(cal->avl_tree, op->event.id);
            min_heap_delete(cal->min_heap, op->event.id);
            
            interval_tree_insert(cal->interval_tree, &op->old_event);
            avl_tree_insert(cal->avl_tree, &op->old_event);
            min_heap_insert(cal->min_heap, &op->old_event);
            hashmap_insert(cal->hashmap, &op->old_event);
            break;
    }
    
    free(op);
    return 1;
}

// Suggest free time slots - O(n)
Event* calendar_suggest_slots(Calendar* cal, time_t range_start, time_t range_end,
                               int duration_minutes, int* count) {
    *count = 0;
    int duration_sec = duration_minutes * 60;
    
    // Get all events in range
    int event_count;
    Event* events = avl_tree_get_range(cal->avl_tree, range_start, range_end, &event_count);
    
    // Allocate result array
    int capacity = 20;
    Event* slots = (Event*)malloc(capacity * sizeof(Event));
    
    // Check slot before first event
    time_t slot_start = range_start;
    if (event_count > 0) {
        time_t first_event_start = events[0].start_time;
        if (first_event_start - slot_start >= duration_sec) {
            Event slot;
            slot.id = 0;
            strcpy(slot.title, "Free Slot");
            strcpy(slot.description, "Available");
            slot.start_time = slot_start;
            slot.end_time = first_event_start;
            slot.priority = 0;
            slots[(*count)++] = slot;
        }
    } else {
        // No events, entire range is free
        Event slot;
        slot.id = 0;
        strcpy(slot.title, "Free Slot");
        strcpy(slot.description, "Available");
        slot.start_time = range_start;
        slot.end_time = range_end;
        slot.priority = 0;
        slots[(*count)++] = slot;
        free(events);
        return slots;
    }
    
    // Check gaps between events
    for (int i = 0; i < event_count - 1; i++) {
        slot_start = events[i].end_time;
        time_t slot_end = events[i + 1].start_time;
        
        if (slot_end - slot_start >= duration_sec) {
            if (*count >= capacity) {
                capacity *= 2;
                slots = (Event*)realloc(slots, capacity * sizeof(Event));
            }
            
            Event slot;
            slot.id = 0;
            strcpy(slot.title, "Free Slot");
            strcpy(slot.description, "Available");
            slot.start_time = slot_start;
            slot.end_time = slot_end;
            slot.priority = 0;
            slots[(*count)++] = slot;
        }
    }
    
    // Check slot after last event
    if (event_count > 0) {
        slot_start = events[event_count - 1].end_time;
        if (range_end - slot_start >= duration_sec) {
            if (*count >= capacity) {
                capacity *= 2;
                slots = (Event*)realloc(slots, capacity * sizeof(Event));
            }
            
            Event slot;
            slot.id = 0;
            strcpy(slot.title, "Free Slot");
            strcpy(slot.description, "Available");
            slot.start_time = slot_start;
            slot.end_time = range_end;
            slot.priority = 0;
            slots[(*count)++] = slot;
        }
    }
    
    free(events);
    return slots;
}

// Free calendar
void calendar_free(Calendar* cal) {
    interval_tree_free(cal->interval_tree);
    avl_tree_free(cal->avl_tree);
    min_heap_free(cal->min_heap);
    stack_free(cal->undo_stack);
    hashmap_free(cal->hashmap);
    free(cal);
}
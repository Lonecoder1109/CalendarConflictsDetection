#ifndef EVENT_H
#define EVENT_H

#include <time.h>

// Event structure representing a calendar event
typedef struct Event {
    int id;                    // Unique identifier
    char title[256];           // Event title
    char description[512];     // Event description
    time_t start_time;         // Start timestamp (Unix epoch)
    time_t end_time;           // End timestamp (Unix epoch)
    int priority;              // Priority level (1-5)
    int type;                  // 0=Patient, 1=Break, 2=Meeting
    char subtype[32];          // For Break: Breakfast, Lunch, Dinner; or Patient Name
} Event;
} Event;

// Operation types for undo functionality
typedef enum {
    OP_ADD,
    OP_DELETE,
    OP_MODIFY
} OperationType;

// Operation record for undo stack
typedef struct Operation {
    OperationType type;
    Event event;               // Event involved in operation
    Event old_event;           // Previous state (for modify)
} Operation;

// Helper functions
void event_copy(Event* dest, const Event* src);
int event_compare_start(const Event* e1, const Event* e2);
int events_overlap(const Event* e1, const Event* e2);
void event_print(const Event* e);

#endif // EVENT_H
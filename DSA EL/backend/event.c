#include "event.h"
#include <string.h>
#include <stdio.h>

void event_copy(Event* dest, const Event* src) {
    if (!dest || !src) return;
    memcpy(dest, src, sizeof(Event));
}

int event_compare_start(const Event* e1, const Event* e2) {
    if (!e1 || !e2) return 0;
    if (e1->start_time < e2->start_time) return -1;
    if (e1->start_time > e2->start_time) return 1;
    return 0;
}

int events_overlap(const Event* e1, const Event* e2) {
    if (!e1 || !e2) return 0;
    return (e1->start_time < e2->end_time) && (e1->end_time > e2->start_time);
}

void event_print(const Event* e) {
    if (!e) return;
    char start_str[64], end_str[64];
    struct tm tm_info_start, tm_info_end;

#ifdef _WIN32
    // MinGW safe alternative
    tm_info_start = *localtime(&e->start_time);
    tm_info_end   = *localtime(&e->end_time);
#else
    localtime_r(&e->start_time, &tm_info_start);
    localtime_r(&e->end_time, &tm_info_end);
#endif

    strftime(start_str, sizeof(start_str), "%Y-%m-%d %H:%M:%S", &tm_info_start);
    strftime(end_str, sizeof(end_str), "%Y-%m-%d %H:%M:%S", &tm_info_end);

    printf("Event %d: %s (%s - %s)\n",
           e->id, e->title, start_str, end_str);
}


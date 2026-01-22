#include <stdio.h>

#include <stdlib.h>

#include <string.h>

#include <time.h>



#ifdef _WIN32

    #include <winsock2.h>

    #pragma comment(lib, "ws2_32.lib")

    typedef int socklen_t;

#else

    #include <sys/socket.h>

    #include <netinet/in.h>

    #include <unistd.h>

    #define SOCKET int

    #define INVALID_SOCKET -1

    #define SOCKET_ERROR -1

    #define closesocket close

#endif



#include "calendar.h"



// ---------- Cross platform datetime parser ----------

time_t parse_datetime(const char* s) {

    struct tm tm_time = {0};



#ifdef _WIN32

    // Windows has no strptime → use sscanf

    int year, month, day, hour, min, sec;

    if (sscanf(s, "%d-%d-%d %d:%d:%d",

               &year, &month, &day,

               &hour, &min, &sec) != 6) {

        return (time_t)-1;

    }



    tm_time.tm_year = year - 1900;

    tm_time.tm_mon = month - 1;

    tm_time.tm_mday = day;

    tm_time.tm_hour = hour;

    tm_time.tm_min = min;

    tm_time.tm_sec = sec;



    return mktime(&tm_time);

#else

    // Linux / Mac

    strptime(s, "%Y-%m-%d %H:%M:%S", &tm_time);

    return mktime(&tm_time);

#endif

}





#define PORT 8888

#define BUFFER_SIZE 4096



// JSON response helpers

void send_response(SOCKET client, const char* status, const char* message, const char* data) {

    char response[BUFFER_SIZE];

    snprintf(response, sizeof(response),

             "{\"status\":\"%s\",\"message\":\"%s\",\"data\":%s}\n",

             status, message, data ? data : "null");

    send(client, response, strlen(response), 0);

}



void format_event_json(char* buffer, size_t size, const Event* e) {
    char start_str[64], end_str[64];
    struct tm* tm_info;
   
    tm_info = localtime(&e->start_time);
    strftime(start_str, sizeof(start_str), "%Y-%m-%d %H:%M:%S", tm_info);
   
    tm_info = localtime(&e->end_time);
    strftime(end_str, sizeof(end_str), "%Y-%m-%d %H:%M:%S", tm_info);
   
    snprintf(buffer, size,
             "{\"id\":%d,\"title\":\"%s\",\"description\":\"%s\","
             "\"start\":\"%s\",\"end\":\"%s\",\"priority\":%d,"
             "\"type\":%d,\"subtype\":\"%s\"}",
             e->id, e->title, e->description, start_str, end_str, e->priority,
             e->type, e->subtype);
}



void handle_client(SOCKET client, Calendar* cal1, Calendar* cal2) {
    char buffer[BUFFER_SIZE];
    int bytes_received;
    Calendar* current_cal = NULL;
    time_t last_activity = time(NULL);
    const int SESSION_TIMEOUT = 300; // 5 minutes

    while ((bytes_received = recv(client, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        
        // Check session timeout
        if (current_cal && (time(NULL) - last_activity > SESSION_TIMEOUT)) {
             send_response(client, "error", "Session expired", NULL);
             current_cal = NULL; // Force re-login
             continue;
        }
        last_activity = time(NULL);

        char cmd[64], title[256], desc[512], start_str[64], end_str[64], subtype[32];
        int event_id, priority, duration, type;

        // LOGIN command
        if (strncmp(buffer, "LOGIN|", 6) == 0) {
            char passkey[64];
            if (sscanf(buffer, "LOGIN|%63s", passkey) == 1) {
                if (strcmp(passkey, "doc1") == 0) {
                    current_cal = cal1;
                    send_response(client, "success", "Logged in as Doctor 1", NULL);
                } else if (strcmp(passkey, "doc2") == 0) {
                    current_cal = cal2;
                    send_response(client, "success", "Logged in as Doctor 2", NULL);
                } else {
                    send_response(client, "error", "Invalid passkey", NULL);
                }
            } else {
                send_response(client, "error", "Invalid login format", NULL);
            }
            continue;
        }

        if (!current_cal) {
            send_response(client, "error", "Authentication required", NULL);
            continue;
        }

        // ADD command
        if (sscanf(buffer, "ADD|%255[^|]|%511[^|]|%63[^|]|%63[^|]|%d|%d|%31[^|]",
                   title, desc, start_str, end_str, &priority, &type, subtype) == 7) {
           
            time_t start = parse_datetime(start_str);
            time_t end   = parse_datetime(end_str);

            int id = calendar_add_event(current_cal, title, desc, start, end, priority, type, subtype);
           
            if (id == -1) {
                send_response(client, "error", "Invalid time range", NULL);
            } else if (id == -2) {
                send_response(client, "error", "Daily limit of 7 events reached", NULL);
            } else {
                char data[128];
                snprintf(data, sizeof(data), "{\"event_id\":%d}", id);
                send_response(client, "success", "Event added", data);
            }
        }
        // DELETE command
        else if (sscanf(buffer, "DELETE|%d", &event_id) == 1) {
            int success = calendar_delete_event(current_cal, event_id);
            if (success)
                send_response(client, "success", "Event deleted", NULL);
            else
                send_response(client, "error", "Event not found", NULL);
        }
        // MODIFY command
        else if (sscanf(buffer, "MODIFY|%d|%255[^|]|%511[^|]|%63[^|]|%63[^|]|%d|%d|%31[^|]",
                        &event_id, title, desc, start_str, end_str, &priority, &type, subtype) == 8) {
           
            time_t start = parse_datetime(start_str);
            time_t end   = parse_datetime(end_str);
           
            int success = calendar_modify_event(current_cal, event_id, title, desc, start, end, priority, type, subtype);
            if (success == 1)
                send_response(client, "success", "Event modified", NULL);
            else if (success == -2)
                send_response(client, "error", "Daily limit of 7 events reached", NULL);
            else
                send_response(client, "error", "Event not found or invalid time", NULL);
        }
        // SEARCH command
        else if (sscanf(buffer, "SEARCH|%d", &event_id) == 1) {
            Event* event = calendar_search_event(current_cal, event_id);
            if (event) {
                char event_json[512];
                format_event_json(event_json, sizeof(event_json), event);
                send_response(client, "success", "Event found", event_json);
            } else {
                send_response(client, "error", "Event not found", NULL);
            }
        }
        // GETALL command
        else if (strcmp(buffer, "GETALL") == 0) {
            int count;
            Event* events = calendar_get_all_events(current_cal, &count);
           
            char* json = (char*)malloc(BUFFER_SIZE * 10);
            if (json) {
                strcpy(json, "[");
                for (int i = 0; i < count; i++) {
                    char event_json[512];
                    format_event_json(event_json, sizeof(event_json), &events[i]);
                    strcat(json, event_json);
                    if (i < count - 1) strcat(json, ",");
                }
                strcat(json, "]");
                send_response(client, "success", "Events retrieved", json);
                free(json);
            } else {
               send_response(client, "error", "Memory allocation failed", NULL); 
            }
            free(events);
        }
        // CONFLICTS command
        else if (sscanf(buffer, "CONFLICTS|%d", &event_id) == 1) {
            int count;
            Event* conflicts = calendar_get_conflicts(current_cal, event_id, &count);
           
            char* json = (char*)malloc(BUFFER_SIZE * 5);
            if(json) {
                strcpy(json, "[");
                for (int i = 0; i < count; i++) {
                    char event_json[512];
                    format_event_json(event_json, sizeof(event_json), &conflicts[i]);
                    strcat(json, event_json);
                    if (i < count - 1) strcat(json, ",");
                }
                strcat(json, "]");
                send_response(client, "success", "Conflicts found", json);
                free(json);
            }
            free(conflicts);
        }
        // NEXT command
        else if (strcmp(buffer, "NEXT") == 0) {
            Event* next = calendar_get_next_event(current_cal);
            if (next) {
                char event_json[512];
                format_event_json(event_json, sizeof(event_json), next);
                send_response(client, "success", "Next event", event_json);
            } else {
                send_response(client, "success", "No upcoming events", NULL);
            }
        }
        // UNDO command
        else if (strcmp(buffer, "UNDO") == 0) {
            int success = calendar_undo(current_cal);
            if (success)
                send_response(client, "success", "Operation undone", NULL);
            else
                send_response(client, "error", "Nothing to undo", NULL);
        }
        // SUGGEST command
        else if (sscanf(buffer, "SUGGEST|%63[^|]|%63[^|]|%d",
                        start_str, end_str, &duration) == 3) {
           
            time_t start = parse_datetime(start_str);
            time_t end   = parse_datetime(end_str);
           
            int count;
            Event* slots = calendar_suggest_slots(current_cal, start, end, duration, &count);
           
            char* json = (char*)malloc(BUFFER_SIZE * 5);
            if(json) {
                strcpy(json, "[");
                for (int i = 0; i < count; i++) {
                    char event_json[512];
                    format_event_json(event_json, sizeof(event_json), &slots[i]);
                    strcat(json, event_json);
                    if (i < count - 1) strcat(json, ",");
                }
                strcat(json, "]");
                send_response(client, "success", "Free slots found", json);
                free(json);
            }
            free(slots);
        }
        else {
            send_response(client, "error", "Unknown command", NULL);
        }
    }
}



int main() {

    #ifdef _WIN32

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {

        printf("Failed to initialize Winsock\n");

        return 1;

    }

    #endif

   

    // Create calendars
    Calendar* cal1 = calendar_create();
    Calendar* cal2 = calendar_create();
   
    // Create socket
    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Socket creation failed\n");
        return 1;
    }
   
    // Setup address
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
   
    // Bind socket
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed\n");
        closesocket(server_socket);
        return 1;
    }
   
    // Listen
    if (listen(server_socket, 5) == SOCKET_ERROR) {
        printf("Listen failed\n");
        closesocket(server_socket);
        return 1;
    }
   
    printf("Calendar Server running on port %d...\n", PORT);
   
    // Accept connections
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
       
        if (client_socket != INVALID_SOCKET) {
            printf("Client connected\n");
            handle_client(client_socket, cal1, cal2);
            closesocket(client_socket);
            printf("Client disconnected\n");
        }
    }
   
    closesocket(server_socket);
    calendar_free(cal1);
    calendar_free(cal2);

   

    #ifdef _WIN32

    WSACleanup();

    #endif

   

    return 0;

}
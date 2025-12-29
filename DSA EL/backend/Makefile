CC = gcc
CFLAGS = -Wall -Wextra -O2 -g
TARGET = calendar_server

# Source files
SRCS = main.c event.c interval_tree.c avl_tree.c min_heap.c stack.c hashmap.c calendar.c

# Object files
OBJS = $(SRCS:.c=.o)

# Windows-specific settings
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lws2_32
    RM = del /Q
    TARGET := $(TARGET).exe
else
    LDFLAGS = 
    RM = rm -f
endif

# Build target
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	$(RM) $(OBJS) $(TARGET)

# Phony targets
.PHONY: clean all

all: $(TARGET)
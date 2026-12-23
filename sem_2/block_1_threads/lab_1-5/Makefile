SRCS   ?= task_a.c
TARGET ?= $(basename $(SRCS))

CC = gcc
RM = rm
CFLAGS  = -g -Wall -Wextra -DDEBUG -pthread
INCLUDE_DIR = $(CURDIR)

all: $(TARGET)

$(TARGET): $(SRCS) debugger.h
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) $(SRCS) -o $(TARGET)

clean:
	$(RM) -f *.o $(TARGET)

.PHONY: all clean

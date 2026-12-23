SRCS   ?= thread.c
TARGET ?= $(basename $(SRCS))

CC = gcc
RM = rm
CFLAGS  = -g -Wall
LIBS    = -lpthread
INCLUDE_DIR = $(CURDIR)

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) $(SRCS) $(LIBS) -o $(TARGET)

clean:
	$(RM) -f *.o $(TARGET)

.PHONY: all clean

CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinclude -O2
LDFLAGS =

TARGET = http-proxy

SRC = src/main.c src/server.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

src/main.o: src/main.c include/server.h
	$(CC) $(CFLAGS) -c src/main.c -o $@

src/server.o: src/server.c include/server.h
	$(CC) $(CFLAGS) -c src/server.c -o $@

clean:
	rm -f $(OBJ) $(TARGET)

rebuild: clean all

.PHONY: all clean rebuild

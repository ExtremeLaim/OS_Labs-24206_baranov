CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinclude -O2 -pthread
LDFLAGS =

TARGET = http-proxy

SRC = src/main.c src/server.c src/worker.c src/accept_error.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

src/main.o: src/main.c include/server.h include/worker.h include/accept_error.h
	$(CC) $(CFLAGS) -c src/main.c -o $@

src/server.o: src/server.c include/server.h
	$(CC) $(CFLAGS) -c src/server.c -o $@

src/worker.o: src/worker.c include/worker.h
	$(CC) $(CFLAGS) -c src/worker.c -o $@

src/accept_error.o: src/accept_error.c include/accept_error.h
	$(CC) $(CFLAGS) -c src/accept_error.c -o $@

clean:
	rm -f $(OBJ) $(TARGET)

rebuild: clean all

.PHONY: all clean rebuild

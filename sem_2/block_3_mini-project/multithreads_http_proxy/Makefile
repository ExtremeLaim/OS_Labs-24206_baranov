CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -D_DEFAULT_SOURCE -Iinclude -O2 -pthread -DDEBUG -D_GNU_SOURCE # -fsanitize=thread -g -fno-omit-frame-pointer
LDFLAGS = # -fsanitize=thread
LDLIBS = -pthread

TARGET = http-proxy

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
DEP = $(OBJ:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $(TARGET) $(LDLIBS)
	@rm -f $(OBJ) $(DEP)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEP)

clean:
	rm -f $(OBJ) $(DEP) $(TARGET)

rebuild: clean all

.PHONY: all clean rebuild
.DEFAULT_GOAL := all

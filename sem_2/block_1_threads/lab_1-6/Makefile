CC      := gcc
AR      := ar
CFLAGS  := -std=c11 -O2 -Wall -Wextra -D_GNU_SOURCE
ARFLAGS := rcs

STATIC  := libmythread.a
SHARED  := libmythread.so
SONAME  := libmythread.so.1

.PHONY: all static shared clean

all: static shared

static: $(STATIC)
shared: $(SHARED)

$(STATIC): mythread.o
	$(AR) $(ARFLAGS) $@ $^

$(SHARED): mythread.pic.o
	$(CC) -shared -Wl,-soname,$(SONAME) -o $@ $^
	ln -sf $(SHARED) $(SONAME)

%.o: %.c mythread.h
	$(CC) $(CFLAGS) -c $< -o $@

%.pic.o: %.c mythread.h
	$(CC) $(CFLAGS) -fPIC -c $< -o $@

clean:
	rm -f *.o *.pic.o $(STATIC) $(SHARED) $(SONAME)
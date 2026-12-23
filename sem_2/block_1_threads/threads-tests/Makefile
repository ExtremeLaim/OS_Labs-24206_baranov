CC      := gcc
RM      := rm -f

CFLAGS  := -g -O0 -Wall -Wextra

LIB_DIR     ?= ../lab_1-6
INCLUDE_DIR ?= $(LIB_DIR)

LIB_NAME    := mythread

SRCS    ?= th_lim_chk.c
TARGET  ?= $(basename $(SRCS))

LINK_TYPE ?= static

ifeq ($(LINK_TYPE),static)
    LIB_DEP := $(LIB_DIR)/lib$(LIB_NAME).a
    LDLIBS  := $(LIB_DEP)
else ifeq ($(LINK_TYPE),shared)
    LDFLAGS := -L$(LIB_DIR) -Wl,-rpath,$(abspath $(LIB_DIR))
    LDLIBS  := -l$(LIB_NAME)
    LIB_DEP := $(LIB_DIR)/lib$(LIB_NAME).so
else
    $(error Unsupported LINK_TYPE: $(LINK_TYPE). Use 'static' or 'shared')
endif

.PHONY: all static shared clean

all: $(TARGET)

static:
	@$(MAKE) --no-print-directory LINK_TYPE=static $(TARGET)

shared:
	@$(MAKE) --no-print-directory LINK_TYPE=shared $(TARGET)

$(TARGET): $(SRCS) debugger.h $(LIB_DIR)/mythread.h $(LIB_DEP)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) $(LDFLAGS) $(SRCS) $(LDLIBS) -o $@

clean:
	$(RM) *.o $(TARGET)

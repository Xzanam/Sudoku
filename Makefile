CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2 -MMD -MP
CPPFLAGS ?= -Iinclude
LDFLAGS ?=
LDLIBS  ?= -lncursesw

SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)
DEP     := $(OBJ:.o=.d)
TARGET  := sudoku

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)

-include $(DEP)

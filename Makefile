CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Iinclude
LDFLAGS ?= -lncurses

TARGET := bin/game_of_life
TEST_BIN := bin/test_engine

CORE_SRCS := src/engine.c
APP_SRCS := src/main.c src/ui.c $(CORE_SRCS)

CORE_OBJS := obj/engine.o
APP_OBJS := obj/main.o obj/ui.o $(CORE_OBJS)

.PHONY: all test run clean

all: $(TARGET)

$(TARGET): $(APP_OBJS) | bin
	$(CC) $(APP_OBJS) -o $@ $(LDFLAGS)

$(TEST_BIN): tests/test_engine.c $(CORE_OBJS) | bin
	$(CC) $(CFLAGS) tests/test_engine.c $(CORE_OBJS) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

run: all
	./$(TARGET)

obj/%.o: src/%.c include/game_of_life.h | obj
	$(CC) $(CFLAGS) -c $< -o $@

bin obj:
	mkdir -p $@

clean:
	rm -rf bin obj

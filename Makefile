CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Iinclude
LDFLAGS ?= -lncurses
ASAN_FLAGS := -std=c11 -Wall -Wextra -Werror -pedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

TARGET := bin/game_of_life
TEST_BIN := bin/test_engine
TEST_ASAN := bin/test_engine_asan

CORE_SRCS := src/engine.c
APP_SRCS := src/main.c src/ui.c $(CORE_SRCS)

CORE_OBJS := obj/engine.o
APP_OBJS := obj/main.o obj/ui.o $(CORE_OBJS)

.PHONY: all test asan lint run clean

all: $(TARGET)

$(TARGET): $(APP_OBJS) | bin
	$(CC) $(APP_OBJS) -o $@ $(LDFLAGS)

$(TEST_BIN): tests/test_engine.c $(CORE_OBJS) | bin
	$(CC) $(CFLAGS) tests/test_engine.c $(CORE_OBJS) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

asan: | bin
	$(CC) $(ASAN_FLAGS) tests/test_engine.c $(CORE_SRCS) -o $(TEST_ASAN)
	./$(TEST_ASAN)

lint:
	cppcheck --enable=warning,performance,portability --std=c11 --error-exitcode=1 -I include src tests

run: all
	./$(TARGET)

obj/%.o: src/%.c include/game_of_life.h | obj
	$(CC) $(CFLAGS) -c $< -o $@

bin obj:
	mkdir -p $@

clean:
	rm -rf bin obj

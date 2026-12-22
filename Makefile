CC      ?= cc
CFLAGS  ?= -O2 -g
WARN    := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion -Werror
DEFINES := -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -DNCURSES_WIDECHAR=1
SANITIZE := -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
PREFIX  ?= /usr/local

ENGINE  := src/world.c src/pattern.c
SOURCES := $(ENGINE) src/ui.c src/main.c
HEADERS := $(wildcard src/*.h)

.PHONY: all test unit terminal lint install run clean

all: bin/life

bin/life: $(SOURCES) $(HEADERS) | bin
	$(CC) $(WARN) $(DEFINES) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) -lncursesw

bin/life-asan: $(SOURCES) $(HEADERS) | bin
	$(CC) $(WARN) $(DEFINES) $(CFLAGS) $(SANITIZE) $(SOURCES) -o $@ -lncursesw

bin/test_life: tests/test_life.c $(ENGINE) $(HEADERS) | bin
	$(CC) $(WARN) $(DEFINES) $(CFLAGS) $(SANITIZE) tests/test_life.c $(ENGINE) -o $@

# Tout est testé sous AddressSanitizer et UndefinedBehaviorSanitizer.
test: unit terminal

unit: bin/test_life
	./bin/test_life

terminal: bin/life-asan
	python3 tests/test_terminal.py ./bin/life-asan

lint:
	cppcheck --enable=warning,performance,portability,style --std=c11 --error-exitcode=1 --inline-suppr \
		--suppress=missingIncludeSystem --suppress=normalCheckLevelMaxBranches --quiet -j4 $(DEFINES) src tests

install: bin/life
	install -Dm755 bin/life $(DESTDIR)$(PREFIX)/bin/life
	install -Dm644 -t $(DESTDIR)$(PREFIX)/share/life/patterns patterns/*

run: bin/life
	./bin/life

bin:
	mkdir -p $@

clean:
	rm -rf bin

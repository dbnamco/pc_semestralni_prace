# Makefile pro Linux (gcc). Spusteni: make
CC      = gcc
CFLAGS  = -std=c89 -pedantic -Wall -Wextra -O2
SOURCES = src/main.c src/board.c src/rules.c src/minimax.c \
          src/str.c src/parse.c src/history.c src/gamefile.c
OBJECTS = $(SOURCES:.c=.o)
HEADERS = src/common.h src/board.h src/rules.h src/minimax.h \
          src/str.h src/parse.h src/history.h src/gamefile.h

dama.exe: $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJECTS) dama.exe

.PHONY: clean
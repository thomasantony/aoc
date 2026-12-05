CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -g -O0 -gdwarf-4 

.PHONY: all run clean

all: day3

# Rebuild when the source or the shared header changes
day3: day3.c aoc.h
	$(CC) $(CFLAGS) -o $@ $<

run: day3
	./day3

clean:
	rm -rf day3 day3.dSYM

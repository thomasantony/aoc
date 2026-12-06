CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -g -O0 -gdwarf-4

SRCS := $(wildcard day[0-9]*.c)
BINS := $(SRCS:.c=)

# Default day for a bare `make run`. Override with `make run DAY=day5`
# or from the environment: `DAY=day5 make run`.
DAY ?= day4

.PHONY: all run clean
all: $(BINS)

# One rule for every dayN: rebuild when its source or the shared header changes
day%: day%.c aoc.h
	$(CC) $(CFLAGS) -o $@ $<

# make run-day4   (or run-day3, ...)
run-%: %
	./$<

run: run-$(DAY)

clean:
	rm -rf $(BINS) $(addsuffix .dSYM,$(BINS))

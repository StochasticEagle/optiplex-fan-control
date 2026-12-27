#!/usr/bin/make -f

CC = gcc
CFLAGS ?= -Os -Wall -Wextra -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables
LDFLAGS ?= -Wl,--gc-sections -Wl,--build-id=none  -s
LDLIBS += -lm

all: optiplex-fan-daemon

optiplex-fan-daemon: optiplex-fan-daemon.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)
	strip --strip-all $@

clean:
	rm -f optiplex-fan-daemon

.PHONY: all clean

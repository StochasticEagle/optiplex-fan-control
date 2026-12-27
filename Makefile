#!/usr/bin/make -f

CC ?= gcc
CFLAGS ?= -Os -Wall -Wextra
LDFLAGS ?=

all: dell-bios-fan-control optiplex-fan-daemon

dell-bios-fan-control: dell-bios-fan-control.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

optiplex-fan-daemon: optiplex-fan-daemon.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

strip:
	strip --strip-all dell-bios-fan-control optiplex-fan-daemon

clean:
	rm -f dell-bios-fan-control optiplex-fan-daemon

.PHONY: all clean strip

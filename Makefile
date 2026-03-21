#!/usr/bin/make -f

all: dell-bios-fan-control optiplex-fan-daemon

dell-bios-fan-control: dell-bios-fan-control.c
	$(CC) -o $@ $^

optiplex-fan-daemon: optiplex-fan-daemon.c
	$(CC) -o $@ $^

clean:
	rm -f dell-fan-control optiplex-fan-daemon

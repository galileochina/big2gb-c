# Makefile for the big5gb C converter.
# SPDX-License-Identifier: GPL-2.0-or-later

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra -Wpedantic -std=c11
LDFLAGS ?=
PREFIX  ?= /usr/local
BINDIR  ?= $(PREFIX)/bin
SHAREDIR ?= $(PREFIX)/share/big5gb-converter

TARGET = convert
SRCS   = src/main.c src/cli.c src/tables.c src/codec.c src/fsops.c
OBJS   = $(SRCS:.c=.o)
DEPS   = src/convert.h

.PHONY: all clean test install uninstall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c $(DEPS)
	$(CC) $(CFLAGS) -c -o $@ $<

test: $(TARGET)
	./tests/run_tests.sh

install: $(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -d $(DESTDIR)$(SHAREDIR)/etc
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/big5gb-convert
	install -m 644 etc/b2g_table etc/g2b_table $(DESTDIR)$(SHAREDIR)/etc/

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/big5gb-convert
	rm -rf $(DESTDIR)$(SHAREDIR)

clean:
	rm -f $(TARGET) $(OBJS)
	rm -f convert.log

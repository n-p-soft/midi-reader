# SPDX-License-Identifier: BSD-2-Clause
# minidump Makefile
# (c) 2025 Nicolas Provost <dev@nicolas-provost.fr>

CC=cc
CFLAGS=-Wall -fstack-protector-all -O2
PREFIX?=/usr/local
DESTDIR?=${PREFIX}
MANDIR?=${DESTDIR}/share/man/man8

mididump: mididump.c midi_reader.c midi_reader.h
	${CC} ${CFLAGS} -o mididump midi_reader.c mididump.c

all: mididump

clean:
	rm -f *.o mididump

install: mididump
	mkdir -p ${DESTDIR}/bin
	cp -f mididump ${DESTDIR}/bin
	mkdir -p ${MANDIR}
	cp -f mididump.8 ${MANDIR}
	


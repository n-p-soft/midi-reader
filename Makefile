# SPDX-License-Identifier: BSD-2-Clause
# midireader Makefile
# (c) 2025 Nicolas Provost <dev@nicolas-provost.fr>

CC=cc
CFLAGS=-Wall -fstack-protector-all -O2
PREFIX?=/usr/local
DESTDIR?=${PREFIX}
MANDIR?=${DESTDIR}/share/man/man8
PROG=midireader

${PROG}: ${PROG}.c midi_reader.c midi_reader.h
	${CC} ${CFLAGS} -o ${PROG} midi_reader.c ${PROG}.c

all: ${PROG}

clean:
	rm -f *.o ${PROG}
	${MAKE} -C tests clean

install: ${PROG}
	mkdir -p ${DESTDIR}/bin
	cp -f ${PROG} ${DESTDIR}/bin
	mkdir -p ${MANDIR}
	cp -f ${PROG}.8 ${MANDIR}
	
check:
	${MAKE} -C tests

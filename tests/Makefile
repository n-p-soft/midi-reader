# SPDX-License-Identifier: BSD-2-Clause
# midi_reader library tests
# (c) 2025 Nicolas Provost <dev@nicolas-provost.fr>

CC=cc
CXX=c++
CFLAGS=-Wall -fstack-protector-all -O2 -I..

all: check

cxxcheck: cxxcheck.cpp
	${CXX} ${CFLAGS} -o ./cxxcheck cxxcheck.cpp ../MidiReader.cpp

check: cxxcheck
	./cxxcheck $$(pwd)

clean:
	rm -f *.o cxxcheck



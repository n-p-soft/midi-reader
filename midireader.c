/*-
 * Copyright (c) 2025 Nicolas Provost <dev@nicolas-provost.fr>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <poll.h>
#include <err.h>
#include <errno.h>
#include <sysexits.h>
#include <sys/errno.h>
#include "midi_reader.h"

static midi_reader_t reader;

static void
usage (const char *msg)
{
	dprintf (2,
	"midireader v%i - read, process and dump MIDI frames\n"
	"    -d </dev/xxx> set MIDI device\n"
	"    -D </dev/xxx,channel> use MIDI device with channel translation\n"
	"    -g show trames (debug mode)\n"
	"    -x expand running status MIDI frames\n"
	"    -f <n> filter-out frames with status byte <n>\n"
	"    -m <file> dump frames to <file> (descriptor or path)\n"
	"    -M <file> dump frames to <file> (descriptor or path), hex mode\n"
	"    -h (show help)\n",
	MIDI_READER_VERSION);
	if (msg)
		dprintf (2, "\n%s\n", msg);
	exit (msg ? 1 : 0);
}

static int
get_fd (const char* file, int mode)
{
	int fd;
	long l;
	char *endptr;

	if (file[0] >= '0' && file[0] <= '9') {
		l = strtol (file, &endptr, 0);
		if (l < 0 || l > 255 || (endptr && *endptr))
			errx (EX_USAGE, "bad file '%s'", file);
		else
			fd = (int) l;
	}
	else {
		fd = open (file, mode, 0600);
		if (fd < 0)
			errx (EX_OSERR, "unable to open file '%s'", file);
	}
	return (fd);
}

int
main(int argc, char **argv)
{
	int c;
	int expand = 0;
	midi_reader_flags_t flags = 0;
	unsigned char to_skip[256];
	int skipped = 0;
	char *endptr;
	long l;
	char *dump_file = NULL;
	int dump_hex = 0;
	int debug_mode = 0;
	int nsrc = 0;
	int dcmds = 0;

	to_skip[0] = 0;
	while ((c = getopt (argc, argv, "d:D:hgxf:m:M:")) != -1) {
		switch (c) {
		case 'D':
		case 'd':
			/* below */
			nsrc++;
			break;
		case 'g':
			debug_mode = 1;
			break;
		case 'x':
			expand = 1;
			break;
		case 'f':
			if (skipped == 254) {
				errx (EX_USAGE,
					"too many skipped status bytes.");
			}
			l = strtol (optarg, &endptr, 0);
			if (l < 0 || l > 255 || (endptr && *endptr)) {
				errx (EX_USAGE, "bad argument for -f (%s)",
					optarg);
			}
			to_skip[skipped++] = (unsigned char) l;
			break;
		case 'M':
			if (dcmds)
				errx (EX_USAGE, "Too many dump commands.\n");
			dcmds++;
			dump_hex = 1;
			dump_file = strdup (optarg);
			break;
		case 'm':
			if (dcmds)
				errx (EX_USAGE, "Too many dump commands.\n");
			dcmds++;
			dump_file = strdup (optarg);
			break;
		case 'h':
			usage (NULL);
			break;
		default:
			usage ("Unknown option.");
		}
	}
	if (nsrc == 0)
		usage ("Missing MIDI-in device.\n");
	if (dcmds == 0 && debug_mode == 0)
		usage ("No command given.\n");

	/* MIDI reader setup */
	if (debug_mode)
		flags += MIDIR_DEBUG;
	if (expand)
		flags += MIDIR_EXPAND;
	if (dump_hex)
		flags += MIDIR_DUMPHEX;
	midi_reader_init (&reader, flags, skipped ? to_skip : NULL);
	if (dump_file) {
		int fd = get_fd (dump_file, O_CREAT | O_TRUNC | O_WRONLY);

		if ( ! midi_reader_set_dump_fd (&reader, fd))
			errx (EX_UNAVAILABLE, "Unable to create dump file.\n");
		free (dump_file);
	}

	/* second pass for input devices */
	optind = 1;
	while ((c = getopt (argc, argv, "d:hgxf:m:M:")) != -1) {
		if (c == 'd') {
			if ( ! midi_reader_add_source_path (&reader,
								optarg, 0)) {
				errx (EX_UNAVAILABLE, "Unable to add source "
					"device '%s'.\n", optarg);
			}
		}
		else if (c == 'D') {
			char *p = strchr (optarg, ',');
			int fd;

			if (p == NULL)
				errx (EX_USAGE, "Bad argument to -D");
			*p++ = 0;
			fd = get_fd (optarg, O_RDONLY | O_NONBLOCK);
			l = strtol (p, &endptr, 10);
			if (l < 1 || l > 16 || (endptr && *endptr))
				errx (EX_USAGE, "Bad argument to -D");
			if ( ! midi_reader_add_source (&reader, fd, (int) l)) {
				errx (EX_UNAVAILABLE, "Unable to add source "
					"device '%s'.\n", optarg);
			}
		}
	}

	/* loop */
	while (1) {
		/* read frame */
		midi_reader_update (&reader);

		/* wait a bit */
		usleep (200);
	}

	/* not reached */
	return (0);
}

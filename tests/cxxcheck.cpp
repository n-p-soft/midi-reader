/* midi_reader library C++ compile test */

#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "MidiReader.h"

static char* TestDir = NULL;

static char*
getPath (const char* name)
{
	int len = strlen (TestDir) + 1 + strlen (name) + 1;
	char *p;

	p = (char*) malloc (len);
	snprintf (p, len, "%s/%s", TestDir, name);
	return (p);
}

static MidiFrameState
callback (MidiFrame *mf, void *userData)
{
	int *n = (int*) userData;

	if (mf) {
		if (mf->len == 3 && mf->data[0] == 0x90 &&
			mf->data[1] == 0x50 && mf->data[2] == 0x10)
			*n = 1;
	}
	return (MIDIF_SKIPPED);
}

typedef bool (*test_func_t) (MidiReader*);
typedef struct {
	test_func_t test;
	MidiReaderFlags flags;
	const unsigned char *to_skip;
} test_t;

static bool
test1 (MidiReader* reader)
{
	int n = 0;
	MidiReaderStats stats;

	reader->setCallback (callback, &n);
	reader->inject (3, 0x90, 0x50, 0x10);
	reader->getStats (-1, stats);
	reader->setCallback (NULL, NULL);
	return (n == 1 && stats.read == 1 && stats.errors == 0 &&
		stats.skipped == 1 && stats.missed == 0);
}

static bool
test2 (MidiReader* reader)
{
	MidiReaderStats stats;

	reader->inject (1, 0xfe);
	reader->inject (3, 0x90, 0x56, 0x20, 0xfe);
	reader->inject (1, 0xfe);
	reader->getStats (-1, stats);
	return (stats.read == 3 && stats.errors == 0 &&
		stats.skipped == 2 && stats.missed == 0);
}

static bool
test3 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test3");
	int n;
	MidiFrame *mf;

	reader->addSource (p, 0);
	free (p);
	for (n = 0; n < 100 && reader->poll () > 0; n++)
		reader->update ();
	if (n == 100) {
		dprintf (2, "NOTE: this test may fail on FreeBSD without "
				"MIDI stack fixed in the kernel.\n");
	}
	reader->close ();
	for (n = 0; ; n++) {
		mf = reader->getNext ();
		if (mf == NULL)
			break;
	}
	reader->getStats (-1, stats);
	return (n == 22 && stats.read == 22 && stats.errors == 0 &&
		stats.skipped == 0 && stats.missed == 0);
}

static bool
test4 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test3");
	int n;
	MidiFrame *mf;

	reader->addSource (p, 0);
	free (p);
	for (n = 0; n < 100; n++) {
		if (reader->update ()) {
			mf = reader->getNext ();
			if (mf == NULL)
				break;
		}
	}
	reader->getStats (-1, stats);
	return (stats.read == 22 && stats.errors == 0 &&
		stats.skipped == 0 && stats.missed == 0);
}

static bool
test5 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test3");
	int n;
	MidiFrame *mf;
	int r = 0;

	reader->addSource (p, 2);
	free (p);
	for (n = 0; n < 100; n++) {
		if (reader->update ()) {
			mf = reader->getNext ();
			if (mf == NULL)
				break;
			else if (++r == 8) {
				if (mf->data[0] != 0x91 ||
					mf->data[1] != 0x65 ||
					mf->data[2] != 0x22)
					break;
			}
		}
	}
	reader->getStats (-1, stats);
	return (stats.read == 22 && stats.errors == 0 &&
		stats.skipped == 0 && stats.missed == 0);
}

static bool
test6 (MidiReader* reader)
{
	MidiFrame *mf;
	bool res = true;

	reader->inject (1, 0xfe);
	reader->inject (5, 0x90, 0x50, 0x10, 0x51, 0x20);
	reader->inject (1, 0xfe);
	for (int n = 0; n < 10; n++)
		reader->update ();
	res &= reader->available () == 4;
	mf = reader->getNext ();
	if (mf == NULL || mf->len != 1)
		res = false;
	mf = reader->getNext ();
	if (mf == NULL || mf->len != 3 || mf->data[0] != 0x90 ||
		mf->data[1] != 0x50 || mf->data[2] != 0x10)
		res = false;
	else {
		mf = reader->getNext ();
		if (mf == NULL || mf->len != 3 ||
			mf->data[0] != 0x90 || mf->data[1] != 0x51 ||
			mf->data[2] != 0x20)
			res = false;
	}
	mf = reader->getNext ();
	if (mf == NULL || mf->len != 1)
		res = false;
	res &= reader->getNext () == NULL;
	return (res);
}

static bool
test7 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test3");
	int n;
	MidiFrame *mf;

	reader->addSource (p, 0);
	reader->addSource (p, 0);
	free (p);
	for (n = 0; n < 100; n++) {
		if (reader->update ()) {
			mf = reader->getNext ();
			if (mf == NULL)
				break;
		}
	}
	reader->getStats (-1, stats);
	return (stats.read == 44 && stats.errors == 0 &&
		stats.skipped == 0 && stats.missed == 0);
}

static bool
test8 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test8");
	int n;
	MidiFrame *mf;

	reader->addSource (p, 0);
	free (p);
	for (n = 0; n < 100; n++) {
		if (reader->update ()) {
			mf = reader->getNext ();
			if (mf == NULL)
				break;
		}
	}
	reader->getStats (-1, stats);
	return (stats.read == 8 && stats.errors == 1 &&
		stats.skipped == 0 && stats.missed == 0);
}

static bool
test9 (MidiReader* reader)
{
	MidiReaderStats stats;
	char *p = getPath ("test9");
	int n;
	MidiFrame *mf;

	reader->addSource (p, 0);
	free (p);
	for (n = 0; n < 100; n++) {
		if (reader->update ()) {
			mf = reader->getNext ();
			if (mf == NULL)
				break;
		}
	}
	reader->getStats (-1, stats);
	return (stats.read == 4 && stats.errors == 0 &&
		stats.skipped == 0 && stats.missed == 0);
}

int main (int argc, char** argv)
{
	MidiReader* reader;
	bool res = true;
	bool r;
	const unsigned char to_skip1[] = { 0xfe, 0 };
	const test_t tests[] = {
		/* inject */
		{ test1, MIDIR_NONE, NULL },
		/* inject + filter-out */
		{ test2, MIDIR_NONE, to_skip1 },
		/* poll + update */
		{ test3, MIDIR_NONE, NULL },
		/* update + getNext */
		{ test4, MIDIR_NONE, NULL },
		/* channel translation */
		{ test5, MIDIR_NONE, NULL },
		/* expand */
		{ test6, MIDIR_EXPAND, NULL },
		/* merge */
		{ test7, MIDIR_NONE,  NULL },
		/* incomplete frame */
		{ test8, MIDIR_NONE,  NULL },
		/* sysex frame */
		{ test9, MIDIR_NONE,  NULL },
		/* end */
		{ NULL, MIDIR_NONE, NULL }
	};
	int i;

	TestDir = argv[1];
	for (i = 0; tests[i].test; i++) {
		reader = new MidiReader (tests[i].flags, tests[i].to_skip);
		r = tests[i].test (reader);
		delete (reader);
		res &= r;
		dprintf (2, "test#%i: %s\n", i + 1, r ? "ok" : "FAILED");
	}
	
	return (res ? 0 : 1);
}


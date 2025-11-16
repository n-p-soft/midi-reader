/* midi_reader library C++ compile test */

#include <stdio.h>
#include "MidiReader.h"

static MidiFrameState
callback (MidiFrame *mf, void *userData)
{
	int *n = (int*) userData;

	//MidiReader::dumpFrame (*mf, 2);
	if (mf) {
		if (mf->len == 3 && mf->data[0] == 0x90 &&
			mf->data[1] == 0x50 && mf->data[2] == 0x10)
			*n = 1;
	}
	return (MIDIF_SKIPPED);
}

int main (int argc, char** argv)
{
	MidiReader* reader;
	MidiFrame f;
	MidiReaderStats stats;
	int n = 0;

	reader = new MidiReader (MIDIR_EXPAND, 0);
	reader->setCallback (callback, &n);
	f.len = 3;
	f.data[0] = 0x90;
	f.data[1] = 0x50;
	f.data[2] = 0x10;
	reader->inject (f);
	reader->getStats (-1, stats);
	delete (reader);

	if (n == 1) {
		if (stats.read != 1 || stats.errors != 0 ||
			stats.skipped != 1)
			n = 0;
	}
	if (n != 1) {
		dprintf (2, "test failed\n");
		return (1);
	}
	
	return (0);
}


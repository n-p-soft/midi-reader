/* midi_reader library C++ compile test */

#include "MidiReader.h"

int main (int argc, char** argv)
{
	MidiReader* reader;

	reader = new MidiReader (MIDIR_EXPAND, 0);

	delete (reader);

	return (0);
}


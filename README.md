# midi-reader

midi-reader is a C/C++ unit used to read and parse MIDI frames coming from a file descriptor, which can be tied to a system device such as /dev/midi0 or any file storing raw MIDI bytes.

## Features

- can parse input MIDI data from any file descriptor
- allows up to 64 MIDI-in simultaneous sources (MIDI merger)
- can automatically change the channel for messages 0x8n-0xEn
- can filter-out some frames
- can expand running-status frames
- internal queue storing up to 1024 MIDI frames
- can dump frames that are valid to another file descriptor, either in binary or hexadecimal format
- supports a user callback function, invoked each time a MIDI frame is accepted
- maintains statistics of processed frames
- allows direct injection of MIDI bytes into the incoming stream

## Notes

- Current version is 103 (November, 2025).
- Supported operating systems: BSD, Linux.
- License: BSD 2-clauses.
- This library is not thread-safe for now, that is, one MIDI reader can only be used by one thread at a time.
- When the internal queue is full and there is a new incoming accepted frame, then this frame will not be returned by a call to "midi_reader_get_next" (or MidiReader::getNext), but it is still dump'ed and the user callback is invoked on this frame (if enabled).

## How to use

Simply copy the files midi_reader.c/.h (and if needed MidiReader.cpp/.h when using C++) to your project directory and add either midi_reader.c *or* MidiReader.cpp to your build system. See examples below.

You can run the tests for the library by running `make check`.

## midireader

The library comes with the midireader program which is a demo tool. You can build it by issuing `make`. Using this tool, you can merge MIDI-in sources and produce a dump to a file (hexadecimal or binary format).

In the following example, two MIDI-in sources are merged, the active sensing frames are skipped, and the result is written to /tmp/midi (binary mode):

	midireader -d /dev/midi0 -d /dev/midi1 -f 0xfe -m /tmp/midi

In the following one, a MIDI-in source channel translation is used and the result is sent to file descriptor 3 (for instance one incoming NOTEON message 0x90 0x50 0x60 for channel 1 will be translated to 0x90 0x51 0x60, channel 2):

	midireader -D /dev/midi0,2 -m 3


## C API

Example:

	/* read MIDI frames from /dev/midi0, expand running status ones and
	 * skip "active sensing"; store the result in /tmp/t.
	 */
	#include "midi_reader.h"

	midi_reader_t reader;
	midi_frame_t *mf;
	const unsigned char *to_skip = { 0xfe, 0 };

	midi_reader_init (MIDIR_EXPAND, to_skip);
	midi_reader_add_source_path (&reader, "/dev/midi0", 0);
	midi_reader_set_dump_path (&reader, "/tmp/t", 1);

	while ( ! stop) {
		mf = midi_reader_get_next (&reader);
		if (mf) {
			/* can be nothing, frame is automatically written
			 * to /tmp/t.
			 */
		}
	}
	midi_reader_close (&reader);

Do not forget to add "midi_reader.c" to your project.

### Types

midi_frame_state_t: return code of some functions (state of a MIDI frame):
- MIDIF_IOERROR: could not read data
- MIDIF_NODATA: no byte read
- MIDIF_ERROR: error, frame was reset
- MIDIF_NEXT: waiting for next byte
- MIDIF_COMPLETE: frame is complete
- MIDIF_SKIPPED: frame complete but skipped

midi_frame_t: MIDI frame data and length.

midi_frames_t: an array of midi_frame_t.

midi_reader_flags_t: flags for the MIDI reader,
- MIDIR_DEBUG: output frame content when it is read (to standard error stream)
- MIDIR_EXPAND: expand running-status frames
- MIDIR_DUMPHEX: dump in hex format, not binary

midi_reader_t: the reader type; it stores some flags, an array of already read MIDI frames, the file descriptor to the MIDI device and an optional file descriptor to dump MIDI frames to. It also has some MIDI-in sources.

midi_reader_callback_t: prototype of a user callback function, called every time a valid MIDI frame is available. See "midi_reader_set_callback".

midi_reader_stats_t: a set of counters (reads/errors/skipped).

### midi_reader_get_version

Get the version of the library as a 3-digits number (100, 101,..).

### midi_reader_init

Initialize a MIDI reader with some flags. 'to_skip' may be NULL or a pointer to a ZERO-terminated array of status bytes; frames starting with one of these bytes will be skipped.

User should at least call "midi_reader_add_source" after this, then "midi_reader_get_next" to read MIDI frames.

### midi_reader_add_source

Add the file descriptor as source of MIDI-in frames; commonly tied to some system device like /dev/midi0.0, or another file storing raw MIDI frames (such as a file produced using the "dump" feature of this reader). Returns false on error, for example if there is already too many sources.
This function can be called multiple times.

### midi_reader_add_source_path

Same as "midi_reader_add_source" but a path is used (will be opened). Caller must ensure this function is not called multiple times with the same path. 'path' is commonly a device path (/dev/xxx) but may also be any regular file storing raw MIDI data. Will return false if the file could not be opened.
This function can be called multiple times.

### midi_reader_remove_source

Remove a file descriptor from the list of MIDI-in sources, or return false.

### midi_reader_set_dump_fd	

Passing a positive descriptor to this function will enable dump of all MIDI frames read (but not skipped) to this file. If the flag MIDI_DUMPHEX was passed when calling "midi_reader_init", dump is done in hexadecimal format, else raw binary bytes are written.
Returns false on error.

### midi_reader_set_dump_file

Same as "midi_reader_dump_fd" but using a file path and a boolean to truncate file if it already exists.

### midi_reader_set_callback

Record a user callback function, called every time a valid MIDI frame is received and not skipped (there is an optional user argument).

When it returns MIDIF_COMPLETE, the frame is also stored in the internal queue and so will be returned by a call to "midi_reader_get_next". When it returns MIDIF_SKIPPED or another value, the frame is not stored in the queue nor dump'ed.

The callback occurs just before dumping the frame, so the data may be properly changed.

### midi_reader_close

Close a MIDI reader. Note that "midi_reader_get_next" may be called after this until the frames already read and stored in the internal buffer are exhausted, but no new frame will be read.

### midi_reader_poll

Check if some MIDI-in source has data available for reading ("midi_reader_update" should then be called). Returns 1 if yes, 0 if no, and -1 if some error occurred so that the result is unknown.

### midi_frame_reset

Clear a MIDI frame.

### midi_frame_dump

Output the hexadecimal content of the MIDI frame to given descriptor.

### midi_reader_update

Return true if a new MIDI frame was fully read or one is available in the internal queue. Should be called regularly to read new frames and store them in the internal buffer. When true is returned, the caller can use "midi_reader_get_next" to get a MIDI frame.

### midi_reader_get_next

Return the next valid MIDI frame read by the reader, or NULL if none.

### midi_reader_clear_queue

Remove all frames already read and stored in the internal queue, but not the current being parsed, if any.

### midi_frame_expand_running

Expand a running-status MIDI frame (0x90 a b c d -> 0x90 a b 0x90 c d for example). Does nothing for non running-status ones. May return false on error, for example if there was not enough room available into the frame, but this should not occur very often.

### midi_frame_inject

Inject a MIDI frame that will be processed immediately.
Beware that the frame will appear when calling "midi_reader_get_next" and
thru the user callback, if any.
Return the count of bytes processed. May be less than the length of the
frame in case or error (erroneous frame, internal queue is full, ..).
Only one valid frame may be injected at once.

### midi_frame_inject_bytes

Same as function "midi_frame_inject", with frame given as a sequence of bytes.

### midi_reader_get_stats

Get statistics for one input device (parameter is 0..) or cumulated ones (-1).

### midi_reader_reset_stats

Reset the counters for nth input source (n=0..) or global ones (for -1).

## C++ API

MidiReader.cpp and MidiReader.h files provide a convenient wrapper around C midi_reader_xxx functions, via the MidiReader class:

	/* read MIDI frames from /dev/midi0, expand running status ones and
	 * skip "active sensing"; store the result in /tmp/t.
	 */
	#include "MidiReader.h"

	const unsigned char *to_skip = { 0xfe, 0 };
	MidiReader *mr = new MidiReader (MIDIR_EXPAND, to_skip);
	MidiFrame *mf;

	mr->addSource ("/dev/midi0", 0);
	mr->setDumpFile ("/tmp/t", true);
	while ( ! stop) {
		mf = mr->getNext ();
		if (mf) {
			/* can be nothing, frame is automatically written
			 * to /tmp/t.
			 */
		}
	}
	/* will also close opened files */
	delete (mr);

Do not forget to add MidiReader.cpp to your project.

### Types

MidiReader: class for the midi reader.

MidiFrameState: C type midi_frame_state_t.

MidiReaderFlags: C type midi_reader_flags_t.

MidiReaderFunc: C type midi_reader_callback_t.

MidiFrame: C type midi_frame_t.

MidiReaderStats: C type midi_reader_stats_t.

### Constructor

Create a MIDI reader. 'to_skip' may be NULL or a pointer to a ZERO-
terminated array of status bytes; frames starting with one of these
bytes will be skipped. User should call method "addSurce".

MidiReader (MidiReaderFlags flags, const unsigned char *to_skip)

### Method getVersion (static)

Return the version of the library as a 3-digits number (100, 101,..).

### Method addSource (int fd, int channel)

Add a MIDI-in file descriptor to the reader. Return false on failure.
If 'channel' is a value between 1 and 16, then the channel 'n' for
all channel-type messages (0x8n-0xEn) is changed to this value.
This method can be called multiple times.
			
### Method removeSource (int fd)

Remove a MIDI-in file descriptor from the reader. Return false on failure.

### Method setDumpFile (int fd)

Set the file descriptor where to dump frames.
Returns false on error.

### Method setDumpFile (const char *path, bool trunct)

Set the file where to dump frames. 'path' will be opened and also truncated to zero length if 'trunc' is true.
Returns false on error.

### Method setCallback (MidiReaderFunc cb, void *userData)

Set a user callback function with optional argument. Note that when
using a callback, you should call regularly method "getNext" or
"clearQueue" so that the internal queue get not full.
That is, when a callback is set and a MIDI frame is validated, the
callback is invoked, then  the frame will be stored into the internal
queue and dump'ed if MidiReaderFlags::COMPLETE is returned. Else the
frame is not stored nor dump'ed.
The callback occurs just before dumping the frame, so the data may be
properly changed.

### Method close ()

Close this MIDI reader. Note that method "getNext" may be called
after this one until the frames already read and stored in the
internal queue are exhausted, but no new frame will be read.

### Method poll ()

Returns -1 no MIDI-in source is readable, 0 if there is no byte to
read, else the count of MIDI-in devices having data to read from.

### Method resetFrame (MidiFrame& frame) (static)

Reset a MIDI frame.

### Method dumpFrame (MidiFrame& frame, int fd) (static)

Dump a MIDI frame to a file descriptor (hexadecimal). 

### Method update ()

Return true if there is a MIDI frame that was read. Should be called
regularly to read new frames and store them in the internal queue.i

### Method getNext ()

Return a pointer to next valid MIDI frame read by the reader, or NULL if none.

### Method clearQueue ()

Remove all recorded frames.

### Method expandFrame (MidiFrame& frame) (static)

Expand given MIDI frame if it is a running status one. May return
false on error, for example if there was not enough room available
in the frame (but this should not occur often).

### Method inject (MidiFrame& frame)

Inject a MIDI frame that will be processed immediately.
Beware that the frame will appear when calling "midi_reader_get_next" and
thru the user callback, if any.
Return the count of bytes processed. May be less than the length of the
frame in case or error (erroneous frame, internal queue is full, ..).
Only one valid frame may be injected at once.

### Method inject (int n, ...)

Same as other method "inject", the frame being given as a sequence of 'n'
bytes.

### Method getStats (int n, MidiReaderStats& stats)

Get the statistics for the nth input device (n=0..; or -1 for cumulated stats) into 'stats'.

### Method resetStats (int n)

Reset the counters for nth input source (n=0..) or global ones (for -1).

### Method available ()

Get the count of frames stored in the internal queue.

## Author

(c) Nicolas Provost, 2025.


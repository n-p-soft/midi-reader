# midi-reader

midi-reader is a C/C++ unit used to read and parse MIDI frames comming from a file descriptor, commonly tied to some system device port such as /dev/midi0. Features are:
- parse input MIDI data from any file descriptor
- allow up to 64 MIDI-in simultaneous sources (MIDI merger)
- can automatically change the channel for messages 0x8.-0xE.
- can filter-out some frames
- can expand running-status frames
- internal buffer up to 1024 MIDI frames
- can dump frames that are valid to another file descriptor, either in binary or hexadecimal format
- user can set a callback function, invoked when a MIDI frame is validated
- BSD licensed

Current version is 103 (November, 2025).
Supported operating systems: BSD, Linux.

## How to use

Simply copy the files midi_reader.c/.h (and if needed MidiReader.cpp/.h when using C++) to your project and add them to your build system.

## midireader

The library comes with the midireader program which is a demo tool. You can build it by issuing `make`. Using this tool, you can merge MIDI-in sources and produce a dump to a file (hexadecimal or binary format).

In the following example, two MIDI-in sources are merged, the active sensing frames are skipped, and the result is written to /tmp/midi (binary mode):

	midireader -d /dev/midi0 -d /dev/midi1 -f 0xfe -m /tmp/midi

In the following one, a MIDI-in source channel translation is used and the result is sent to file descriptor 3 (for instance an incoming NOTEON message 0x90 0x50 0x60 for channel 1 will be translated to 0x90 0x51 0x60, channel 2):

	midireader -D /dev/midi0,2 -m 3


## C API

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

### midi_reader_get_version

Get the version of the library as a 3-digits number (100, 101,..).

### midi_reader_init

Initialize a MIDI reader with some flags. 'to_skip' may be NULL or a pointer to a ZERO-terminated array of status bytes; frames starting with one of these bytes will be skipped.

User should at least call "midi_reader_add_source" after this, then "midi_reader_get_next" to read MIDI frames.

### midi_reader_add_source

Add the file descriptor as source of MIDI-in frames; commonly tied to some system device like /dev/midi0.0, or another file storing raw MIDI frames (such as a file produced using the "dump" feature of this reader). Returns false on error, for example if there is already too many sources.

### midi_reader_remove_source

Remove a file descriptor from the list of MIDI-in sources, or return false.

### midi_reader_set_dump_fd	

Passing a positive descriptor to this function will enable dump of all MIDI frames read (but not skipped) to this file. If the flag MIDI_DUMPHEX was passed when calling "midi_reader_init", dump is done in hexadecimal format, else raw binary bytes are written.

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

## Author

(c) Nicolas Provost, 2025.


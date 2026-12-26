// Read-limited memory stream for loader regression tests.
//
// LoadLimited() and GetFileTypeLimited() read an image held in memory through
// a read-only FreeImageIO stream that counts the calls to its read function.
// The test files are small: a loader that is still reading after
// LIMITED_STREAM_MAX_READS reads is looping on a malformed file, and the test
// program aborts at once instead of hanging until the CTest timeout.

#ifndef FREEIMAGE_TEST_LIMITED_STREAM_H
#define FREEIMAGE_TEST_LIMITED_STREAM_H

#include "FreeImage.h"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define LIMITED_STREAM_MAX_READS 1000000

struct LimitedStream {
	const BYTE *data;
	long size;
	long pos;		// may be past the end, as with fseek
	unsigned reads;	// calls to the read function
};

static inline unsigned DLL_CALLCONV
LimitedStream_Read(void *buffer, unsigned size, unsigned count, fi_handle handle) {
	LimitedStream *stream = static_cast<LimitedStream *>(handle);
	if(++stream->reads >= LIMITED_STREAM_MAX_READS) {
		std::fprintf(stderr, "FAILED: %u reads from a %ld byte stream, the loader does not stop\n",
			stream->reads, stream->size);
		std::abort();
	}
	if(size == 0 || stream->pos >= stream->size) {
		return 0;
	}
	unsigned long available = static_cast<unsigned long>(stream->size - stream->pos) / size;
	unsigned n = available < count ? static_cast<unsigned>(available) : count;
	std::memcpy(buffer, stream->data + stream->pos, static_cast<size_t>(n) * size);
	stream->pos += static_cast<long>(n * size);
	return n;
}

static inline unsigned DLL_CALLCONV
LimitedStream_Write(void *, unsigned, unsigned, fi_handle) {
	return 0;
}

static inline int DLL_CALLCONV
LimitedStream_Seek(fi_handle handle, long offset, int origin) {
	LimitedStream *stream = static_cast<LimitedStream *>(handle);
	long base = 0;
	if(origin == SEEK_CUR) {
		base = stream->pos;
	} else if(origin == SEEK_END) {
		base = stream->size;
	} else if(origin != SEEK_SET) {
		return -1;
	}
	if((offset > 0 && base > LONG_MAX - offset) || base + offset < 0) {
		return -1;
	}
	stream->pos = base + offset;
	return 0;
}

static inline long DLL_CALLCONV
LimitedStream_Tell(fi_handle handle) {
	return static_cast<LimitedStream *>(handle)->pos;
}

static inline FreeImageIO
LimitedStream_IO() {
	FreeImageIO io;
	io.read_proc = LimitedStream_Read;
	io.write_proc = LimitedStream_Write;
	io.seek_proc = LimitedStream_Seek;
	io.tell_proc = LimitedStream_Tell;
	return io;
}

// Load the image in data[0 .. size) as format fif
static inline FIBITMAP *
LoadLimited(FREE_IMAGE_FORMAT fif, const BYTE *data, long size, int flags = 0) {
	FreeImageIO io = LimitedStream_IO();
	LimitedStream stream = { data, size, 0, 0 };
	return FreeImage_LoadFromHandle(fif, &io, static_cast<fi_handle>(&stream), flags);
}

// Identify the format of the image in data[0 .. size)
static inline FREE_IMAGE_FORMAT
GetFileTypeLimited(const BYTE *data, long size) {
	FreeImageIO io = LimitedStream_IO();
	LimitedStream stream = { data, size, 0, 0 };
	return FreeImage_GetFileTypeFromHandle(&io, static_cast<fi_handle>(&stream), 0);
}

#endif // FREEIMAGE_TEST_LIMITED_STREAM_H

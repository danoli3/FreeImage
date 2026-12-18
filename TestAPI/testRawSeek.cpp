#include "LimitedStream.h"

#include <cstdio>
#include <cstring>

// TIFF structured RAW file whose only tag is the Leaf metadata tag (34310),
// holding a Leaf PKTS record with a record size of 0xFFFFFFCC. LibRaw skips
// the record by seeking 0xFFFFFFCC bytes past its header, beyond the end of
// the file. Where long is a 32-bit type (Windows, 32-bit systems), this offset
// was truncated to the start of the record, which was then read again forever.

int main() {
	FreeImage_Initialise();

	BYTE raw[96];
	std::memset(raw, 0, sizeof(raw));
	const BYTE header[] = {
		// big endian TIFF header, first IFD at offset 8
		'M', 'M', 0, 42, 0, 0, 0, 8,
		// 1 entry: tag 34310, type UNDEFINED, 60 bytes at offset 26, then no next IFD
		0, 1, 0x86, 0x06, 0, 7, 0, 0, 0, 60, 0, 0, 0, 26, 0, 0, 0, 0,
		// PKTS record header (offset 26): tag, 4 bytes, 40-byte name (empty), record size
		'P', 'K', 'T', 'S'
	};
	std::memcpy(raw, header, sizeof(header));
	raw[74] = 0xFF;
	raw[75] = 0xFF;
	raw[76] = 0xFF;
	raw[77] = 0xCC;

	// FreeImage_GetFileType checks TIFF files with the RAW plugin, which parses them with LibRaw
	bool ok = GetFileTypeLimited(raw, sizeof(raw)) == FIF_TIFF;

	// this is not a valid RAW file
	FIBITMAP *image = LoadLimited(FIF_RAW, raw, sizeof(raw));
	ok = ok && image == NULL;
	if(image) {
		FreeImage_Unload(image);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "RAW seek test failed\n");
		return 1;
	}
	return 0;
}

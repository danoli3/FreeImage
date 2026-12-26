#include "LimitedStream.h"

#include <cstdio>

// MNG file with an embedded PNG stream: a valid IHDR chunk followed by a
// chunk whose length (0xFFFFFFF4) is larger than the file. Where long is a
// 32-bit type (Windows, 32-bit systems), this length converted to long is -12,
// and skipping the chunk moved the stream back to the start of the chunk.

int main() {
	FreeImage_Initialise();

	const BYTE mng[] = {
		// MNG signature
		138, 77, 78, 71, 13, 10, 26, 10,
		// IHDR chunk: 1x1 pixel, 8-bit greyscale, and its CRC
		0, 0, 0, 13, 'I', 'H', 'D', 'R',
		0, 0, 0, 1, 0, 0, 0, 1, 8, 0, 0, 0, 0,
		0x3A, 0x7E, 0x9B, 0x55,
		// chunk header with a length of 0xFFFFFFF4
		0xFF, 0xFF, 0xFF, 0xF4, 'a', 'b', 'c', 'd'
	};

	FIBITMAP *image = LoadLimited(FIF_MNG, mng, sizeof(mng));
	const bool ok = image == NULL;
	if(image) {
		FreeImage_Unload(image);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "MNG chunk length test failed\n");
		return 1;
	}
	return 0;
}

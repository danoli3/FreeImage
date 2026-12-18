#include "LimitedStream.h"

#include <cstdio>

// MNG file without an MEND chunk, ending with an empty unknown chunk named
// "djhp": the CRC of this chunk (0x2D61612D) reads the same in both byte
// orders, so a loader that ignores the end of the file keeps skipping it.

int main() {
	FreeImage_Initialise();

	const BYTE mng[] = {
		// MNG signature
		138, 77, 78, 71, 13, 10, 26, 10,
		// MHDR chunk (28 bytes) and its CRC
		0, 0, 0, 28, 'M', 'H', 'D', 'R',
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0xA8, 0x38, 0xC0, 0x64,
		// empty "djhp" chunk and its CRC
		0, 0, 0, 0, 'd', 'j', 'h', 'p',
		0x2D, 0x61, 0x61, 0x2D
	};

	FIBITMAP *image = LoadLimited(FIF_MNG, mng, sizeof(mng));
	const bool ok = image == NULL;
	if(image) {
		FreeImage_Unload(image);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "MNG truncation test failed\n");
		return 1;
	}
	return 0;
}

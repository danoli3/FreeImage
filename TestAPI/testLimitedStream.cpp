#include "LimitedStream.h"

#include <cstdio>
#include <vector>

// Check the read-limited memory stream with a valid image: a small BMP is
// saved to memory, then identified and loaded back through the stream.

int main() {
	FreeImage_Initialise();

	const unsigned width = 5, height = 3;
	bool ok = false;
	FIBITMAP *source = FreeImage_Allocate(width, height, 24);
	FIMEMORY *memory = FreeImage_OpenMemory();
	if(source && memory) {
		for(unsigned y = 0; y < height; y++) {
			BYTE *line = FreeImage_GetScanLine(source, y);
			for(unsigned x = 0; x < width * 3; x++) {
				line[x] = static_cast<BYTE>(y * 50 + x);
			}
		}
		BYTE *data = NULL;
		DWORD size = 0;
		if(FreeImage_SaveToMemory(FIF_BMP, source, memory, 0) &&
			FreeImage_AcquireMemory(memory, &data, &size)) {
			std::vector<BYTE> file(data, data + size);
			const long length = static_cast<long>(file.size());

			FIBITMAP *image = NULL;
			if(GetFileTypeLimited(file.data(), length) == FIF_BMP) {
				image = LoadLimited(FIF_BMP, file.data(), length);
			}
			ok = image && FreeImage_GetWidth(image) == width &&
				FreeImage_GetHeight(image) == height && FreeImage_GetBPP(image) == 24;
			for(unsigned y = 0; ok && y < height; y++) {
				const BYTE *expected = FreeImage_GetScanLine(source, y);
				const BYTE *line = FreeImage_GetScanLine(image, y);
				for(unsigned x = 0; ok && x < width * 3; x++) {
					ok = line[x] == expected[x];
				}
			}
			if(image) {
				FreeImage_Unload(image);
			}

			// a file cut after its header must fail without reading forever
			image = LoadLimited(FIF_BMP, file.data(), 20);
			ok = ok && image == NULL;
			if(image) {
				FreeImage_Unload(image);
			}
		}
	}
	if(memory) {
		FreeImage_CloseMemory(memory);
	}
	if(source) {
		FreeImage_Unload(source);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "Read-limited stream test failed\n");
		return 1;
	}
	return 0;
}

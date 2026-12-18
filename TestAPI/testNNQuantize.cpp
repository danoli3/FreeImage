#include "FreeImage.h"

#include <cstdio>

// Quantize 24-bit images higher or wider than 65535 pixels with the NeuQuant
// algorithm: the row and column counters of the output loop must not wrap.

static bool quantize(unsigned width, unsigned height) {
	FIBITMAP *image = FreeImage_Allocate(width, height, 24);
	if(!image) {
		return false;
	}
	// fill the image with a color gradient
	for(unsigned y = 0; y < height; y++) {
		BYTE *bits = FreeImage_GetScanLine(image, y);
		for(unsigned x = 0; x < width; x++) {
			bits[FI_RGBA_BLUE] = static_cast<BYTE>(x + y);
			bits[FI_RGBA_GREEN] = static_cast<BYTE>((x + y) >> 8);
			bits[FI_RGBA_RED] = 128;
			bits += 3;
		}
	}

	bool ok = false;
	FIBITMAP *quantized = FreeImage_ColorQuantize(image, FIQ_NNQUANT);
	if(quantized) {
		ok = FreeImage_GetBPP(quantized) == 8 && FreeImage_GetWidth(quantized) == width &&
			FreeImage_GetHeight(quantized) == height;
		FreeImage_Unload(quantized);
	}
	FreeImage_Unload(image);
	return ok;
}

int main() {
	FreeImage_Initialise();

	bool ok = quantize(1, 65537);
	ok = quantize(65537, 1) && ok;

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "NeuQuant size test failed\n");
		return 1;
	}
	return 0;
}

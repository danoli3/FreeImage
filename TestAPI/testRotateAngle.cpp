#include "FreeImage.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// FreeImage_Rotate with angles of one turn or more must give the same image
// as with the angle reduced to one turn, without iterating over each turn,
// and an infinite angle must fail.

static bool same(FIBITMAP *a, FIBITMAP *b) {
	if(!a || !b || FreeImage_GetWidth(a) != FreeImage_GetWidth(b) ||
		FreeImage_GetHeight(a) != FreeImage_GetHeight(b) || FreeImage_GetBPP(a) != FreeImage_GetBPP(b)) {
		return false;
	}
	for(unsigned y = 0; y < FreeImage_GetHeight(a); y++) {
		if(std::memcmp(FreeImage_GetScanLine(a, y), FreeImage_GetScanLine(b, y), FreeImage_GetLine(a)) != 0) {
			return false;
		}
	}
	return true;
}

static bool rotate(FIBITMAP *image, double angle) {
	FIBITMAP *rotated = FreeImage_Rotate(image, angle, NULL);
	FIBITMAP *expected = FreeImage_Rotate(image, std::fmod(angle, 360), NULL);
	const bool ok = same(rotated, expected);
	if(rotated) {
		FreeImage_Unload(rotated);
	}
	if(expected) {
		FreeImage_Unload(expected);
	}
	return ok;
}

int main() {
	FreeImage_Initialise();

	const unsigned width = 64, height = 32;
	FIBITMAP *image = FreeImage_Allocate(width, height, 24);
	bool ok = image != NULL;
	if(image) {
		for(unsigned y = 0; y < height; y++) {
			BYTE *line = FreeImage_GetScanLine(image, y);
			for(unsigned x = 0; x < width * 3; x++) {
				line[x] = static_cast<BYTE>(x * y);
			}
		}

		ok = rotate(image, 450) && ok;
		ok = rotate(image, 393.5) && ok;
		// large angles must be reduced without iterating over each turn
		ok = rotate(image, 1e20) && ok;
		ok = rotate(image, -1e20) && ok;

		// an infinite angle has no meaning
		FIBITMAP *rotated = FreeImage_Rotate(image, HUGE_VAL, NULL);
		ok = ok && rotated == NULL;
		if(rotated) {
			FreeImage_Unload(rotated);
		}
		FreeImage_Unload(image);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "Rotation angle test failed\n");
		return 1;
	}
	return 0;
}

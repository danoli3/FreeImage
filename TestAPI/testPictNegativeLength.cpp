#include "LimitedStream.h"

#include <cstdio>
#include <cstring>

// Version 2 PICT file with two reserved opcodes 0x00D0, each followed by a
// 32-bit length: the first length is 0, the second one is -12, which moves
// the stream back to the first opcode.

int main() {
	FreeImage_Initialise();

	BYTE pict[564];
	std::memset(pict, 0, sizeof(pict));
	// version opcode and version number (offset 522)
	pict[523] = 0x11;
	pict[524] = 0x02;
	pict[525] = 0xFF;
	// version 2 header opcode, followed by 24 bytes of header data
	pict[526] = 0x0C;
	// reserved opcode 0x00D0 (offset 552) with a length of 0
	pict[553] = 0xD0;
	// reserved opcode 0x00D0 (offset 558) with a length of -12
	pict[559] = 0xD0;
	pict[560] = 0xFF;
	pict[561] = 0xFF;
	pict[562] = 0xFF;
	pict[563] = 0xF4;

	FIBITMAP *image = LoadLimited(FIF_PICT, pict, sizeof(pict));
	const bool ok = image == NULL;
	if(image) {
		FreeImage_Unload(image);
	}

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "PICT negative length test failed\n");
		return 1;
	}
	return 0;
}

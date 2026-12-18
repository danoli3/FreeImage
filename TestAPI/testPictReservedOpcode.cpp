#include "FreeImage.h"

#include <cstdio>
#include <cstring>
#include <vector>

typedef std::vector<BYTE> Bytes;

static const int WIDTH = 8;
static const int HEIGHT = 2;

static const BYTE PIXELS[HEIGHT][WIDTH] = {
	{ 0, 1, 2, 3, 3, 2, 1, 0 },
	{ 3, 3, 0, 0, 1, 1, 2, 2 },
};

static const BYTE COLORS[4][3] = {
	{ 0x00, 0x00, 0x00 },
	{ 0xFF, 0x00, 0x00 },
	{ 0x00, 0xFF, 0x00 },
	{ 0x00, 0x00, 0xFF },
};

static void word(Bytes &file, unsigned value) {
	file.push_back(static_cast<BYTE>(value >> 8));
	file.push_back(static_cast<BYTE>(value));
}

static void dword(Bytes &file, unsigned value) {
	word(file, value >> 16);
	word(file, value);
}

static void rect(Bytes &file) {
	word(file, 0);
	word(file, 0);
	word(file, HEIGHT);
	word(file, WIDTH);
}

// PackBitsRect (opcode 0x0098): an 8x2 image with 8-bit pixels and a 4 color table
static Bytes packBitsRect() {
	Bytes op;
	word(op, 0x0098);
	word(op, 0x8000 | WIDTH);	// rowBytes, pixmap flag
	rect(op);					// bounds
	word(op, 0);				// version
	word(op, 0);				// packType
	dword(op, 0);				// packSize
	dword(op, 0x00480000);		// hRes
	dword(op, 0x00480000);		// vRes
	word(op, 0);				// pixelType
	word(op, 8);				// pixelSize
	word(op, 1);				// cmpCount
	word(op, 8);				// cmpSize
	dword(op, 0);				// planeBytes
	dword(op, 0);				// pmTable
	dword(op, 0);				// pmReserved
	dword(op, 0);				// color table seed
	word(op, 0);				// color table flags
	word(op, 3);				// number of colors - 1
	for(unsigned i = 0; i < 4; i++) {
		word(op, i);
		for(int c = 0; c < 3; c++) {
			word(op, COLORS[i][c] * 0x0101);
		}
	}
	rect(op);					// source rectangle
	rect(op);					// destination rectangle
	word(op, 0);				// transfer mode
	for(int y = 0; y < HEIGHT; y++) {
		op.push_back(1 + WIDTH);			// packed line length
		op.push_back(WIDTH - 1);			// PackBits: WIDTH literal bytes
		op.insert(op.end(), PIXELS[y], PIXELS[y] + WIDTH);
	}
	return op;
}

// Version 2 PICT file: header, a reserved opcode with its data, the image and the end opcode.
// For opcodes 0x0100-0x7FFF, the data size is 2 * the high byte of the opcode, with no length field.
// The first 4 data bytes, if read as a 32-bit length, would skip the rest of the data and the
// image, up to the end opcode.
static Bytes makePict(unsigned opcode) {
	const Bytes image = packBitsRect();
	const unsigned dataSize = 2 * (opcode >> 8);

	Bytes file(512, 0);
	word(file, 0);					// version 1 picture size
	rect(file);						// picture frame
	word(file, 0x0011);				// version opcode
	word(file, 0x02FF);				// version 2
	word(file, 0x0C00);				// header opcode, 24 bytes
	word(file, 0xFFFE);
	word(file, 0);
	dword(file, 0x00480000);
	dword(file, 0x00480000);
	rect(file);
	dword(file, 0);
	word(file, opcode);
	if(dataSize >= 4) {
		dword(file, static_cast<unsigned>(dataSize - 4 + image.size()));
		file.insert(file.end(), dataSize - 4, 0xA5);
	} else {
		file.insert(file.end(), dataSize, 0xA5);
	}
	file.insert(file.end(), image.begin(), image.end());
	word(file, 0x00FF);				// end of picture
	return file;
}

static bool loadsImage(unsigned opcode) {
	Bytes file = makePict(opcode);
	FIMEMORY *memory = FreeImage_OpenMemory(file.data(), static_cast<DWORD>(file.size()));
	if(!memory) {
		return false;
	}
	FIBITMAP *image = FreeImage_LoadFromMemory(FIF_PICT, memory, 0);
	FreeImage_CloseMemory(memory);
	if(!image) {
		std::fprintf(stderr, "opcode 0x%04X: the image does not load\n", opcode);
		return false;
	}
	bool ok = FreeImage_GetBPP(image) == 8 && FreeImage_GetWidth(image) == WIDTH &&
		FreeImage_GetHeight(image) == HEIGHT;
	const RGBQUAD *palette = FreeImage_GetPalette(image);
	for(int i = 0; ok && i < 4; i++) {
		ok = palette[i].rgbRed == COLORS[i][0] && palette[i].rgbGreen == COLORS[i][1] &&
			palette[i].rgbBlue == COLORS[i][2];
	}
	for(int y = 0; ok && y < HEIGHT; y++) {
		ok = std::memcmp(FreeImage_GetScanLine(image, HEIGHT - 1 - y), PIXELS[y], WIDTH) == 0;
	}
	FreeImage_Unload(image);
	if(!ok) {
		std::fprintf(stderr, "opcode 0x%04X: wrong image\n", opcode);
	}
	return ok;
}

int main() {
	FreeImage_Initialise();

	// reserved opcodes 0x0100-0x7FFF are followed by 2 * (high byte) bytes of data,
	// at the start of the range (control) and above 0x1FA3 (8100 in decimal)
	bool ok = loadsImage(0x0100);
	ok = loadsImage(0x2000) && ok;
	ok = loadsImage(0x7F00) && ok;

	FreeImage_DeInitialise();
	if(!ok) {
		std::fprintf(stderr, "PICT reserved opcode test failed\n");
		return 1;
	}
	return 0;
}

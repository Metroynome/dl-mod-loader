#include <stdio.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint32_t u32;
#include "../include/card-image.h"

static void putWord(u8* p, u32 value)
{
	for (int i = 0; i < 4; ++i)
		p[i] = value >> (8 * i);
}

int main(int argc, char** argv)
{
	static u8 image[CARD_IMAGE_SIZE];
	FILE* f = argc == 2 ? fopen(argv[1], "r+b") : NULL;
	if (!f || fread(image, 1, sizeof(image), f) != sizeof(image) || fgetc(f) != EOF || ferror(f))
		return 1;
	for (int i = CARD_IMAGE_SIZE - 8; i < CARD_IMAGE_SIZE; ++i)
		if (image[i])
			return 1;
	putWord(image + CARD_IMAGE_SIZE - 8, CARD_IMAGE_TAG);
	putWord(image + CARD_IMAGE_SIZE - 4, cardImageCrc(image));
	return fseek(f, -8, SEEK_END) || fwrite(image + CARD_IMAGE_SIZE - 8, 1, 8, f) != 8 || fclose(f);
}

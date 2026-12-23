#ifndef DL_CARD_IMAGE_H
#define DL_CARD_IMAGE_H

#define CARD_IMAGE_SIZE (65536)
#define CARD_IMAGE_TAG (0x31504c44)
#define CARD_RESET_SERVICE (0x43445253)

/* The final eight padding bytes identify a complete build and detect damage.
 * Only use images obtained from a trusted source. */
static inline u32 cardImageCrc(const u8* data)
{
	u32 crc = 0xffffffff;
	for (int i = 0; i < CARD_IMAGE_SIZE - 4; ++i) {
		crc ^= data[i];
		for (int bit = 0; bit < 8; ++bit)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
	}
	return ~crc;
}
#endif

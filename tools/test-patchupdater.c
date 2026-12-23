/* Run on the host with a built patch.bin. No device or memory card access. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define UPDATER_TEST
#define allocate malloc
#define release free
static int mcOpen(int, int, const char*, int);
static int mcSeek(int, int, int);
static int mcRead(int, void*, int);
static int mcWrite(int, const void*, int);
static int mcClose(int);
static int mcSync(int, int*, int*);
static int atMenu(void) { return 1; }
static int cardReady(void);
#include "../modules/patchupdater/main.c"

static u8 card[CARD_IMAGE_SIZE], saved[CARD_IMAGE_SIZE], file[CARD_IMAGE_SIZE + 1];
static int pos, size, result, fault, writes, reset;
static u8* selected;

static int cardReady(void) { return savePaths("/BASCUS-97465RATCHET/patch.bin"); }
static int queued(int value) { result = value; return 0; }
static int mcSync(int mode, int* cmd, int* value)
{
	assert(!mode && !cmd);
	*value = result;
	return 1;
}
static int mcOpen(int port, int slot, const char* path, int mode)
{
	assert(!port && !slot);
	if (!strcmp(path, "/BASCUS-97465RATCHET/patch.bin")) {
		assert(mode == 1 || mode == 2);
		selected = card;
	} else {
		assert(!strcmp(path, "/BASCUS-97465RATCHET/dlprev.bin"));
		selected = saved;
	}
	pos = 0;
	return queued(1);
}
static int mcSeek(int fd, int offset, int whence)
{
	assert(fd == 1 && !offset);
	pos = whence == 2 ? CARD_IMAGE_SIZE : 0;
	return queued(pos);
}
static int mcRead(int fd, void* buf, int len)
{
	assert(fd == 1 && pos + len <= CARD_IMAGE_SIZE);
	memcpy(buf, selected + pos, len);
	if ((fault == 1 && selected == saved) || (fault == 3 && selected == card && writes && step == INSTALL)) {
		((u8*)buf)[0] ^= 1;
		fault = 0;
	}
	pos += len;
	return queued(len);
}
static int mcWrite(int fd, const void* buf, int len)
{
	assert(fd == 1 && pos + len <= CARD_IMAGE_SIZE);
	if (selected == card) {
		++writes;
		if (fault == 2) {
			fault = 0;
			len /= 2;
		}
	}
	memcpy(selected + pos, buf, len);
	pos += len;
	return queued(len);
}
static int mcClose(int fd) { assert(fd == 1); return queued(0); }
static int sourceOpen(const char* path, int flags, u16 mode)
{
	assert(!strcmp(path, useHost ? "host0:patch.bin" : "mass:/patch.bin") && flags == 1 && !mode);
	pos = 0;
	return 2;
}
static int sourceRead(int fd, void* data, int n)
{
	assert(fd == 2);
	if (n > 2000) n = 2000;
	if (n > size - pos) n = size - pos;
	memcpy(data, file + pos, n);
	pos += n;
	return n;
}
static int sourceClose(int fd) { assert(fd == 2); return 0; }
static void box(float x,float y,float w,float h,u32 c) {}
static void text(float x,float y,u32 c,const char* s) {}
static int detach(void) { ++reset; return 1; }

int main(int argc, char** argv)
{
	moduleApi_t api = {.open = sourceOpen, .read = sourceRead, .close = sourceClose};
	modMenuApi_t ui = {.drawBox = box, .drawText = text};
	loader = &api;
	menu = &ui;
	resetLoader = detach;
	assert(argc == 2);
	FILE* f = fopen(argv[1], "rb");
	assert(f && fread(file, 1, sizeof(file), f) == CARD_IMAGE_SIZE);
	fclose(f);
	assert(validImage(file));
	assert(!savePaths("/************RATCHET/patch.bin"));
	step = CONFIRM;
	assert(!popup(0x1000) && step == IDLE && !writes);
	for (int test = 0; test < 9; ++test) {
		size = CARD_IMAGE_SIZE + (test == 4) - (test == 5);
		fault = test;
		writes = 0;
		useHost = test % 2;
		memset(card, 0x55, sizeof(card));
		if (test == 6) file[12000] ^= 1;
		if (test == 7) memcpy(card, file, sizeof(card));
		step = SOURCE;
		while (step != RESULT) advance();
		assert(!allocation);
		if (test == 6) file[12000] ^= 1;
		if (test == 0 || test >= 7) {
			assert(installed && !memcmp(card, file, sizeof(card)));
			if (test == 7) assert(!writes);
			else for (int i = 0; i < CARD_IMAGE_SIZE; ++i) assert(saved[i] == 0x55);
		} else {
			assert(!installed);
			for (int i = 0; i < CARD_IMAGE_SIZE; ++i) assert(card[i] == 0x55);
			if (test != 2 && test != 3) assert(!writes);
		}
		assert(!popup(0x4000));
	}
	assert(reset == 3);
	puts("Patch updater tests passed");
}

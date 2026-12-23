/* Pack all three EE link variants into one stream. Each byte contains
 * a 1..16 byte advance and a dictionary index. Index zero only advances. */
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
	FILE* inputs[4];
	unsigned char changes[16][3] = {{0}}, stream[65536];
	int used = 1, count = 0, gap = 0;
	if (argc != 6)
		return 1;
	for (int i = 0; i < 4; ++i)
		if (!(inputs[i] = fopen(argv[i + 1], "rb")))
			return 1;
	for (;;) {
		int base = fgetc(inputs[0]);
		unsigned char diff[3];
		for (int i = 0; i < 3; ++i) {
			int v = fgetc(inputs[i + 1]);
			if ((v == EOF) != (base == EOF))
				return 1;
			diff[i] = v - base;
		}
		if (base == EOF)
			break;
		int key = 0;
		while (key < used && memcmp(changes[key], diff, 3))
			++key;
		if (key == 16 || count == sizeof(stream))
			return 1;
		if (key == used)
			memcpy(changes[used++], diff, 3);
		if (++gap == 16 || key) {
			stream[count++] = (gap - 1) * 16 + key;
			gap = 0;
		}
	}
	for (int i = 0; i < 4; ++i)
		if (ferror(inputs[i]) || fclose(inputs[i]))
			return 1;
	FILE* out = fopen(argv[5], "wb");
	if (!out || fwrite(changes, 1, sizeof(changes), out) != sizeof(changes) ||
	    fwrite(stream, 1, count, out) != (size_t)count)
		return 1;
	return fclose(out) != 0;
}

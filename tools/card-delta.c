/* Store only the bytes changed by the second EE link. */
#include <stdio.h>

int main(int argc, char** argv)
{
	if (argc != 4)
		return 1;
	FILE* base = fopen(argv[1], "rb");
	FILE* opl = fopen(argv[2], "rb");
	FILE* delta = fopen(argv[3], "wb");
	if (!base || !opl || !delta)
		return 1;

	int gap = 0;
	for (;;) {
		int a = fgetc(base);
		int b = fgetc(opl);
		if (a == EOF || b == EOF) {
			if (a != b || ferror(base) || ferror(opl))
				return 1;
			break;
		}
		/* Long gaps repeat an unchanged byte to keep the reader simple. */
		if (++gap == 255 || a != b) {
			if (fputc(gap, delta) == EOF || fputc(b, delta) == EOF)
				return 1;
			gap = 0;
		}
	}
	fclose(base);
	fclose(opl);
	return fclose(delta) != 0;
}

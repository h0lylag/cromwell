/* Host test. Optionally pass paths to real bzImages to check their headers. */
#include <assert.h>
#include <stdio.h>
#include "../boot/LinuxImage.h"

int main(int argc, char **argv)
{
	unsigned char header[0x300] = {
		[0x1fe] = 0x55, 0xaa,
		[0x200] = 0xeb, 0x62, 'H', 'd', 'r', 'S',
		[0x206] = 0x0a, 0x02,
		[0x211] = 1,
	};
	int i;

	assert(!linuxHeaderError(header, 0x264));
	assert(linuxHeaderError(header, 0x263));
	assert(linuxHeaderError(header, 0x207));
	header[0x206] = 0x09;
	assert(linuxHeaderError(header, sizeof(header)));
	header[0x206] = 0;
	header[0x207] = 3;
	assert(!linuxHeaderError(header, sizeof(header)));
	header[0x207] = 2;
	header[0x206] = 0x0f;
	assert(!linuxHeaderError(header, sizeof(header)));
	header[0x201] = 0x61;
	assert(linuxHeaderError(header, sizeof(header)));
	header[0x201] = 0xff;
	assert(linuxHeaderError(header, sizeof(header)));
	header[0x201] = 0x6a;
	header[0x211] = 0;
	assert(linuxHeaderError(header, sizeof(header)));
	header[0x211] = 1;
	header[0x202] = 0;
	assert(linuxHeaderError(header, sizeof(header)));
	header[0x202] = 'H';
	header[0x1fe] = 0;
	assert(linuxHeaderError(header, sizeof(header)));

	for (i = 1; i < argc; i++) {
		FILE *file = fopen(argv[i], "rb");
		const char *error;
		size_t size;

		if (!file) {
			perror(argv[i]);
			return 1;
		}
		size = fread(header, 1, sizeof(header), file);
		fclose(file);
		error = linuxHeaderError(header, size);
		if (error) {
			fprintf(stderr, "%s: %s\n", argv[i], error);
			return 1;
		}
		printf("%s protocol %u.%02u\n", argv[i], header[0x207], header[0x206]);
	}
	puts("Linux header checks passed");
	return 0;
}

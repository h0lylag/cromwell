#ifndef CROMWELL_LINUX_IMAGE_H
#define CROMWELL_LINUX_IMAGE_H

/* Linux Documentation/arch/x86/boot.rst. Protocol 2.10 introduced
 * pref_address and init_size. The latter ends at byte 0x264 (exclusive).
 * Read bytes directly since the image need not be aligned. */
static inline const char *linuxHeaderError(const unsigned char *image,
					   unsigned int size)
{
	unsigned int version;

	if (size < 0x208)
		return "Truncated Linux boot header";
	if (image[0x1fe] != 0x55 || image[0x1ff] != 0xaa ||
	    image[0x202] != 'H' || image[0x203] != 'd' ||
	    image[0x204] != 'r' || image[0x205] != 'S')
		return "Invalid Linux boot signature";

	version = image[0x206] | (image[0x207] << 8);
	if (version < 0x020a)
		return "Linux boot protocol 2.10 or newer required";

	/* The setup jump is relative to 0x202 with a signed displacement. */
	if (image[0x200] != 0xeb || image[0x201] > 0x7f ||
	    0x202u + image[0x201] < 0x264 ||
	    0x202u + image[0x201] > size)
		return "Invalid Linux setup header length";
	if (!(image[0x211] & 1))
		return "Linux kernel must be a high-loaded bzImage";
	return 0;
}

#endif

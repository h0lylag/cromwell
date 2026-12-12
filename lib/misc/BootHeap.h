/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef CROMWELL_BOOT_HEAP_H
#define CROMWELL_BOOT_HEAP_H

/* One table entry per 16 KiB block. Block zero holds the entire table.
 * A run starts with its length, followed by HEAP_CONT entries. */
#define HEAP_BLOCK 0x4000u
#define HEAP_CONT  0xffffu
#define HEAP_LIMIT (5u * 1024 * 1024)
#define HEAP_OFFSET 256u

struct BootHeap {
	unsigned short *map;
	unsigned int blocks;
	unsigned int available;
};

static inline void heapInit(struct BootHeap *heap, void *base, unsigned int length)
{
	unsigned int blocks = length / HEAP_BLOCK;

	heap->map = NULL;
	heap->blocks = heap->available = 0;
	if (!base || (unsigned long)base % HEAP_OFFSET || blocks < 2 ||
	    blocks > HEAP_BLOCK / sizeof(*heap->map))
		return;

	heap->map = base;
	heap->blocks = blocks;
	heap->available = blocks - 1;
	memset(base, 0, HEAP_BLOCK);
	heap->map[0] = HEAP_CONT;
}

static inline void *heapAlloc(struct BootHeap *heap, unsigned int size)
{
	unsigned int i, first, count, run = 0;

	/* Keep the original 256-byte offset and 16/64 KiB size classes.
	 * Larger requests use whole contiguous blocks. */
	if (size > HEAP_LIMIT - HEAP_OFFSET)
		return NULL;
	count = (size + HEAP_OFFSET + HEAP_BLOCK - 1) / HEAP_BLOCK;
	if (count > 1 && count < 4)
		count = 4;
	if (count > heap->available)
		return NULL;

	for (i = 1; i < heap->blocks; ++i) {
		if (heap->map[i]) {
			run = 0;
			continue;
		}
		if (++run != count)
			continue;

		first = i + 1 - count;
		heap->map[first] = count;
		memset(&heap->map[first + 1], 0xff, (count - 1) * sizeof(*heap->map));
		heap->available -= count;
		return (unsigned char *)heap->map + first * HEAP_BLOCK + HEAP_OFFSET;
	}
	return NULL;
}

static inline void heapFree(struct BootHeap *heap, void *ptr)
{
	unsigned long offset;
	unsigned int first, count, i;

	if (!ptr || !heap->map)
		return;
	offset = (unsigned long)ptr - (unsigned long)heap->map;
	if (offset >= heap->blocks * HEAP_BLOCK || offset % HEAP_BLOCK != HEAP_OFFSET)
		return;
	first = offset / HEAP_BLOCK;
	count = heap->map[first];
	if (!first || !count || count > heap->blocks - first)
		return;

	/* Validate the whole run before releasing any part of it. */
	for (i = 1; i < count; ++i)
		if (heap->map[first + i] != HEAP_CONT)
			return;
	if (first + count < heap->blocks && heap->map[first + count] == HEAP_CONT)
		return;
	memset(&heap->map[first], 0, count * sizeof(*heap->map));
	heap->available += count;
}

#endif

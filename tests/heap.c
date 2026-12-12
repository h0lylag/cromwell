/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "../include/memory_layout.h"
#include "../lib/misc/BootHeap.h"

#define BLOCKS (MEMORYMANAGERSIZE / HEAP_BLOCK)
static unsigned char region[MEMORYMANAGERSIZE + HEAP_BLOCK]
	__attribute__((aligned(HEAP_BLOCK)));
static struct BootHeap heap;

static void reset(unsigned int blocks)
{
	memset(region + blocks * HEAP_BLOCK, 0xa5, HEAP_BLOCK);
	heapInit(&heap, region, blocks * HEAP_BLOCK);
	assert(heap.available == blocks - 1);
}

static void checkGuard(void)
{
	unsigned int i;
	for (i = 0; i < HEAP_BLOCK; ++i)
		assert(region[heap.blocks * HEAP_BLOCK + i] == 0xa5);
}

static void expectFailure(unsigned int size)
{
	unsigned char table[HEAP_BLOCK];
	unsigned int before = heap.available;

	memcpy(table, region, sizeof(table));
	assert(!heapAlloc(&heap, size));
	assert(!memcmp(table, region, sizeof(table)));
	assert(heap.available == before);
	checkGuard();
}

static void checkSizes(void)
{
	unsigned int n;
	void *ptr;

	reset(BLOCKS);
	assert(heap.available == 639);
	expectFailure(UINT_MAX);
	expectFailure(HEAP_LIMIT - HEAP_OFFSET + 1);
	for (n = 1; n <= HEAP_LIMIT / HEAP_BLOCK; ++n) {
		unsigned int size = n * HEAP_BLOCK - HEAP_OFFSET;
		unsigned int used = n == 2 || n == 3 ? 4 : n;

		ptr = heapAlloc(&heap, size);
		assert(ptr == region + HEAP_BLOCK + HEAP_OFFSET);
		assert(heap.available == BLOCKS - 1 - used);
		memset(ptr, 0xaa, size);
		heapFree(&heap, ptr);
		assert(heap.available == BLOCKS - 1);
	}
	checkGuard();
}

static void checkEnd(void)
{
	void *p[BLOCKS];
	unsigned int i;

	reset(BLOCKS);
	for (i = 1; i < BLOCKS; ++i) {
		p[i] = heapAlloc(&heap, 1);
		assert(p[i] == region + i * HEAP_BLOCK + HEAP_OFFSET);
	}
	expectFailure(1);
	for (i = 1; i < BLOCKS; i += 2)
		heapFree(&heap, p[i]);
	expectFailure(HEAP_BLOCK);
	for (i = 2; i < BLOCKS; i += 2)
		heapFree(&heap, p[i]);
	assert(heap.available == BLOCKS - 1);

	for (i = 1; i <= 6; ++i) {
		unsigned int size = i * HEAP_BLOCK - HEAP_OFFSET;
		if (i == 2 || i == 3)
			continue;
		reset(i + 1);
		expectFailure(size + 1);
		p[0] = heapAlloc(&heap, size);
		assert(p[0] && !heap.available);
		memset(p[0], 0xcc, size);
		checkGuard();
		heapFree(&heap, p[0]);
		assert(heap.available == i);
	}
}

static void checkFree(void)
{
	unsigned char *ptr;
	reset(7);
	ptr = heapAlloc(&heap, 4 * HEAP_BLOCK);
	assert(ptr && heap.available == 1);
	heapFree(&heap, NULL);
	heapFree(&heap, region + HEAP_OFFSET);
	heapFree(&heap, ptr + 1);
	heapFree(&heap, ptr + HEAP_BLOCK);
	heapFree(&heap, region + 7 * HEAP_BLOCK + HEAP_OFFSET);
	assert(heap.available == 1);
	heap.map[4] = 0;
	heapFree(&heap, ptr);
	assert(heap.map[1] == 5 && heap.available == 1);
	heap.map[4] = HEAP_CONT;
	heapFree(&heap, ptr);
	heapFree(&heap, ptr);
	assert(heap.available == 6);
	assert(heapAlloc(&heap, 4 * HEAP_BLOCK) == ptr);
	checkGuard();
}

int main(void)
{
	assert(MEMORYMANAGERSTART + MEMORYMANAGERSIZE == INITRD_START);
	heapInit(&heap, region, HEAP_BLOCK - 1);
	assert(!heapAlloc(&heap, 1));
	heapInit(&heap, region, 3 * HEAP_BLOCK - 1);
	assert(heap.available == 1);
	checkSizes();
	checkEnd();
	checkFree();
	puts("Heap checks passed");
	return 0;
}

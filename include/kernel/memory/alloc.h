#include "stdbool.h"

#define ALIGN(x) ((x) & ~0xFFF)
#define BITMAP_SET_ALLOCATED(pg) (pfa.free[(pg) / 8] |= (1 << ((pg) % 8)))
#define BITMAP_SET_FREE(pg) (pfa.free[(pg) / 8] &= ~(1 << ((pg) % 8)))

#define PAGE_DIR_MASK 0b11111111110000000000000000000000
#define PAGE_TABLE_MASK 0b00000000001111111111000000000000

extern uint32_t pg_dir[1024];

// Physical Frame Allocator using bitmap
struct bitmap
{
    uint8_t free[131072]; // each bit in each byte represents one page
};
/* Initializes the physical frame allocator */
void init_pfa(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
/* Allocates and returns a physical frame number*/
int pfa_alloc();
/*
    Returns 0 when a physical frame is successfully unallocated,
    otherwise 1
*/
int pfa_unalloc(int);

// Kernel Virtual Memory manager
/* Returns a free region of specified size inside the heap, that can be page aligned */
void *kmap(uint32_t size, bool align);
void *munmap();

/* Sets up a heap at the specified start location with specified size */
int heap_setup(uintptr_t heap_start, uint32_t size);
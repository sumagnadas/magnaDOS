#ifndef _KERNEL_MEMORY_H_
#define _KERNEL_MEMORY_H_
#include "kernel/memory/slab.h"
#include "kernel/misc/common.h"

void init_paging(void);
void map_lapic(uint32_t lapic_base, uint32_t ioapic_base);
void memory_setup();

extern cache *node_cache, *pcb_cache;
#endif
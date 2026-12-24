#ifndef KERNEL_MISC_CONFIG_H
#define KERNEL_MISC_CONFIG_H
#include "stdint.h"

#define HEAP_SIZE 0x40000
#define phys_to_virt(a) (a + 0xC0000000)

typedef struct list_node
{
    uint32_t val;
    struct list_node *next;
} list_node;

struct register_t
{
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
};
#endif // KERNEL_MISC_CONFIG_H

extern uintptr_t kheap_start;
#include "stdint.h"
#include "kernel/misc/config.h"

extern uint32_t kernel_end_virt;
uintptr_t kheap_start = (uintptr_t)&kernel_end_virt;
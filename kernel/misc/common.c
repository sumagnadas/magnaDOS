#include "stdint.h"
#include "stddef.h"
#include "kernel/misc/common.h"

extern uint32_t kernel_end_virt;
uintptr_t kheap_start = (uintptr_t)&kernel_end_virt;

list_node *remove_ll(list_node *hd, uintptr_t val)
{
    if (hd->val == val)
    {
        return hd->next;
    }
    list_node *c = hd, *p = (list_node *)0;
    while (c)
    {
        if (c->val == val)
            p->next = c->next;
        p = c;
        c = c->next;
    }
    return hd;
}

size_t strlen(const char *str)
{
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}
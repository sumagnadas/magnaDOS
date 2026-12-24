#include "stdint.h"
#include "kernel/misc/multiboot.h"
#include "kernel/misc/common.h"
#include "kernel/memory/alloc.h"
#include "drivers/video/tty.h"
#include "stdbool.h"

extern uint32_t kernel_start, kernel_end, boot_start, boot_end;
extern uint32_t pg_dir[1024];

struct bitmap pfa;

void init_pfa(uint32_t flags, uint32_t mmap_addr, uint32_t mmap_length, uint32_t mem_upper, uint32_t mem_lower)
{

    for (int i = 0; i < 131072; i++)
        pfa.free[i] = 0xFF;

    // map reserved areas
    if (flags & (1 << 6))
    {
        for (multiboot_memory_map_t *mmap = (multiboot_memory_map_t *)mmap_addr; (unsigned long)mmap < mmap_addr + mmap_length; mmap = (multiboot_memory_map_t *)((unsigned long)mmap + mmap->size + sizeof(mmap->size)))
        {
            if (mmap->type == MULTIBOOT_MEMORY_AVAILABLE)
            {
                // align up/down to page boundary and
                // get page number for start and end region
                uint64_t start_pg = ALIGN(mmap->addr + 0xFFF) / 0x1000;
                uint64_t end_pg = ALIGN(mmap->addr + mmap->len) / 0x1000;

                // set free
                for (uint64_t pg_no = start_pg; pg_no < end_pg; pg_no++)
                    BITMAP_SET_FREE(pg_no);
            }
        }
    }
    else if (flags & (1 << 0))
    {
        /* failsafe for memory map unavailablity */

        // Calculate page counts based on KB values
        uint32_t low_pages = mem_lower / 4;
        uint32_t high_pages = mem_upper / 4;

        // Free conventional low memory (Skip page 0 for safety)
        for (uint32_t pg = 1; pg < low_pages; pg++)
        {
            BITMAP_SET_FREE(pg);
        }

        // Free continuous high memory starting at 1MB (Page 256)
        uint32_t start_page = 0x100000 / 0x1000; // Page 256
        uint32_t end_page = start_page + high_pages;

        for (uint32_t pg = start_page; pg < end_page; pg++)
            if (pg < 131072)
                BITMAP_SET_FREE(pg);
    }
    else
    {
        while (1)
            ;
    }

    // mark kernel area as reserved
    uint32_t kernel_start_pg = (uintptr_t)(&kernel_start) / 0x1000;
    uint32_t kernel_end_pg = (uintptr_t)(&kernel_end) / 0x1000;
    for (uint32_t i = kernel_start_pg; i < kernel_end_pg; i++)
    {
        BITMAP_SET_ALLOCATED(i);
    }

    // mark boot area as reserved
    uint32_t boot_start_pg = (uintptr_t)(&boot_start) / 0x1000;
    uint32_t boot_end_pg = (uintptr_t)(&boot_end) / 0x1000;
    for (uint32_t i = boot_start_pg; i < boot_end_pg; i++)
    {
        BITMAP_SET_ALLOCATED(i);
    }

    // 0-1MB as reserved
    for (uint32_t i = 0; i < 250; i++)
    {
        BITMAP_SET_ALLOCATED(i);
    }
}
/*
    Return physical page number, if available or 0.
*/
int pfa_alloc()
{
    for (int i = 0; i < 131072; i++)
    {
        for (int j = 0; j < 8; i++)
        {
            if ((pfa.free[i] & (1 << j)) == 0)
            {
                // mark physicall page as allocated
                pfa.free[i] |= (1 << j);
                terminal_writestring("well, page!\n");
                return i * 8 + j; // return page number;
            }
        }
    }
    terminal_writestring("well, no page!\n");
    return 0;
}
int pfa_unalloc(int page)
{
    int arr_index = page / 8, bit_ind = page % 8;
    if ((pfa.free[arr_index] & (1 << bit_ind)) == 0)
    {
        return 0;
    }
    pfa.free[arr_index] &= ~(1 << bit_ind);
    return 1;
}
list_node *kheap_free_list;
int heap_setup(uintptr_t heap_start, uint32_t size)
{
    int pg_no = pfa_alloc();
    if (!pg_no)
        return 0;

    // ALWAYS REMEMBER THAT PAGE TABLE CONTAINS PHYSICAL PAGE NUMBERS/ADDRESSES, NOT VIRTUAL ADDRESSS.
    uint32_t *pg_table = (uint32_t *)(((pg_dir)[heap_start >> 22] & (~0xFFF)) + 0xC0000000);
    pg_table[(heap_start & PAGE_TABLE_MASK) >> 12] = (pg_no << 12) | 0x3;

    kheap_free_list = (list_node *)heap_start;
    kheap_free_list->val = size;
    kheap_free_list->next = 0;
    return 1;
}

uintptr_t ceil_page(uintptr_t addr)
{
    uintptr_t pg_addr = (addr & ~0xFFF);
    if (pg_addr == addr)
        return pg_addr;
    else
        return pg_addr + 0x1000;
}

void *kmap(uint32_t size, bool align)
{
    if (align)
    {
        list_node *r = kheap_free_list, *prev = 0, *n = 0, *prev_n = 0;
        while (r != 0)
        {
            uintptr_t pg_addr = ceil_page((uintptr_t)r);
            uint32_t diff = pg_addr - (uintptr_t)r;
            if (pg_addr + size <= ((uintptr_t)r + r->val) && ((diff) == 0 || diff >= sizeof(list_node)))
            {
                prev_n = prev;
                n = r;
            }
            prev = r;
            r = r->next;
        }
        if (!n)
            return 0;
        uintptr_t pg_addr = ceil_page((uintptr_t)n);
        if ((uintptr_t)n == pg_addr)
        {
            if (n->val >= (uintptr_t)size + sizeof(list_node))
            {
                list_node *new_n = (list_node *)((uintptr_t)n + size);
                new_n->val = n->val - size;
                new_n->next = n->next;
                n->next = new_n;
            }
            if (n == kheap_free_list)
                kheap_free_list = n->next;
            else if (n)
                prev_n->next = n->next;
        }
        else
        {
            uint32_t diff = pg_addr - (uintptr_t)n;
            if (n->val - diff >= (uint32_t)size + sizeof(list_node))
            {
                list_node *new_n = (list_node *)((uintptr_t)pg_addr + size);
                new_n->val = n->val - (diff)-size;
                new_n->next = n->next;
                n->next = new_n;
            }
            n->val = diff;
        }
        return (void *)pg_addr;
    }
    else
    {
        list_node *r = kheap_free_list, *prev = 0, *n = 0, *prev_n = 0;
        while (r != 0)
        {
            if (r->val >= size)
            {
                if (!n || n->val > r->val)
                {
                    prev_n = prev;
                    n = r;
                }
            }
            prev = r;
            r = r->next;
        }
        if (!n)
            return 0;
        if (n->val >= (uint32_t)size + sizeof(list_node))
        {
            list_node *new_n = (list_node *)((uintptr_t)n + size);
            new_n->val = n->val - size;
            new_n->next = n->next;
            n->next = new_n;
        }
        if (n == kheap_free_list)
            kheap_free_list = n->next;
        else if (n)
            prev_n->next = n->next;
        return n;
    }
}
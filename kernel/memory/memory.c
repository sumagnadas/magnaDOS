#include "stdint.h"
#include "kernel/memory/memory.h"
#include "kernel/memory/alloc.h"
#include "drivers/video/tty.h"
#include "kernel/process/process.h"
#include "kernel/userspace.h"

#define USER_STACK_SIZE 4096 // one page user stack
#define USER_CODE_PAGE (((uint32_t)(user_code) & ~0xFFF) - 0xC0000000)
#define USER_STACK_PAGE (((uint32_t)(user_stack) & ~0xFFF) - 0xC0000000)

struct gdt_entry
{
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

struct gdt_ptr
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

// functions from assembly for setting up memory stuff
extern void gdt_flush(uint32_t);
extern void set_tss_esp0(uint32_t);
extern void set_paging(uint32_t);

// GDT table definition
struct gdt_entry gdt[6];
struct gdt_ptr gp;
struct tss TSS = {0};
cache *node_cache = (cache *)0, *pcb_cache = (cache *)0;

// user stack definition
__attribute__((aligned(4096))) uint8_t user_stack[USER_STACK_SIZE];

// paging table and directory
uint32_t pg_dir[1024] __attribute__((aligned(4096)));
uint32_t pg_table[256][1024] __attribute__((aligned(4096)));

void gdt_set_gate(int num, uint32_t base, uint32_t limit,
                  uint8_t access, uint8_t gran)
{
    gdt[num].base_low = base & 0xFFFF;
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;

    gdt[num].limit_low = limit & 0xFFFF;
    gdt[num].granularity = (limit >> 16) & 0x0F;

    gdt[num].granularity |= gran & 0xF0;
    gdt[num].access = access;
}

void gdt_install(void)
{
    gp.limit = (sizeof(struct gdt_entry) * 6) - 1;
    gp.base = (uint32_t)&gdt;

    gdt_set_gate(0, 0, 0, 0, 0);             // null descriptor, required
    gdt_set_gate(1, 0, 0xFFFFF, 0x9A, 0xCF); // kernel code
    gdt_set_gate(2, 0, 0xFFFFF, 0x92, 0xCF); // kernel data
    gdt_set_gate(3, 0, 0xFFFFF, 0xFA, 0xCF); // user code
    gdt_set_gate(4, 0, 0xFFFFF, 0xF2, 0xCF); // user data

    // set up tss
    TSS.ss0 = 0x10;
    set_tss_esp0((uint32_t)&TSS);
    gdt_set_gate(5, (uint32_t)&TSS, sizeof(TSS) - 1, 0x89, 0x0);

    gdt_flush((uint32_t)&gp);
}

void init_paging(void)
{
    // default page setup
    for (int i = 0; i < 1024; i++)
    {
        pg_table[0][i] = (i * 0x1000) | 0x3; // identity map 0-4MB: P | R/W | U/S
        pg_dir[i] = 0x2;                     // not present
    }

    // user page setup
    int code_idx = USER_CODE_PAGE / 0x1000;
    int stack_idx = USER_STACK_PAGE / 0x1000;
    pg_table[0][stack_idx] = USER_STACK_PAGE | 0x7;
    pg_table[0][code_idx] = USER_CODE_PAGE | 0x7;
    pg_dir[768 + 0] = (((uint32_t)pg_table[0]) - 0xC0000000) | 0x7;

    // higher half kernel. Map all the shared page tables in 3GB+ virtual space to kernel for future VMM
    for (int i = 1; i < 256; i++)
    {
        for (int j = 0; j < 1024; j++)
            pg_table[i][j] = 0x2; // not present
        pg_dir[768 + i] = (((uint32_t)pg_table[i]) - 0xC0000000) | 0x7;
    }
    set_paging((uint32_t)pg_dir - 0xC0000000);
}

__attribute__((aligned(4096))) uint32_t lapic_page_table[1024];
__attribute__((aligned(4096))) uint32_t ioapic_page_table[1024];

void map_lapic(uint32_t lapic_base, uint32_t ioapic_base)
{
    uint32_t lapic_pd_index = lapic_base >> 22;             // which PDE this address needs
    uint32_t lapic_pt_index = (lapic_base >> 12) & 0x3FF;   // which entry within that PT
    uint32_t ioapic_pd_index = ioapic_base >> 22;           // which PDE this address needs
    uint32_t ioapic_pt_index = (ioapic_base >> 12) & 0x3FF; // which entry within that PT

    for (int i = 0; i < 1024; i++)
        lapic_page_table[i] = 0x2; // not present by default

    lapic_page_table[lapic_pt_index] = lapic_base | 0x3; // present, R/W, kernel-only
    pg_dir[lapic_pd_index] = (((uint32_t)lapic_page_table) - 0xC0000000) | 0x3;
    if (ioapic_pd_index == lapic_pd_index)
    {
        lapic_page_table[ioapic_pt_index] = ioapic_base | 0x3;
    }
    else
    {
        for (int i = 0; i < 1024; i++)
            ioapic_page_table[i] = 0x2;                         // not present by default
        ioapic_page_table[ioapic_pt_index] = ioapic_base | 0x3; // present, R/W, kernel-only
        pg_dir[ioapic_pd_index] = (((uint32_t)ioapic_page_table) - 0xC0000000) | 0x3;
    }
    asm volatile("invlpg [%0]" ::"r"(lapic_base) : "memory");
    asm volatile("invlpg [%0]" ::"r"(ioapic_base) : "memory");
}

// function for setting up memory, allocators, etc
void memory_setup()
{

    // setup kernel heap
    int status = heap_setup(kheap_start, HEAP_SIZE);
    if (!status)
        terminal_writestring("No heap? :(\n");

    // setup slab cache for linked_list_node and pcb_t
    node_cache = cache_init("list_node", sizeof(list_node));
    pcb_cache = cache_init("pcb_t", sizeof(pcb_t));
}
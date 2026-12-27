#include "drivers/video/tty.h"
#include "kernel/memory/alloc.h"
#include "kernel/misc/common.h"
#include "kernel/interrupts/apic.h"

/*
Basic exception handler for any exception
Shows the exception vector and the error code along with it
Then goes in an infinite loop.
MIGHT print extra info for certain vectors.
*/
void exception_handler(uint32_t vector, uint32_t error_code)
{
    uint32_t cr2;
    asm volatile("mov %0, %%cr2" : "=r"(cr2)::"memory");

    // General exception description
    terminal_writestring("EXCEPTION vec=");
    print_hex(vector);
    terminal_writestring(" err=");
    print_hex(error_code);

    // Vector specific info
    switch (vector)
    {
    /* page fault */
    case 14:
    {
        uint8_t present = error_code & 1;
        if (!present)
        {
            // if the memory is actually in a mapped area. (for now, just checks if its inside the heap)
            if (cr2 >= kheap_start && cr2 <= kheap_start + HEAP_SIZE)
            {
                uint32_t pgd = (cr2 & PAGE_DIR_MASK) >> 22, pgt = (cr2 & PAGE_TABLE_MASK) >> 12;
                /* Page table not present, allocate page table */
                if (!(pg_dir[pgd] & 1))
                {
                    uint32_t frame = pfa_alloc();
                    pg_dir[pgd] = frame | 0x3;
                }
                uint32_t *pg_table = (uint32_t *)(pg_dir[pgd] & ~0xFFF);

                /* Page not present, allocate page */
                if (!(pg_table[pgt] & 1))
                {
                    uint32_t frame = pfa_alloc();
                    pg_table[pgt] = frame | 0x3;
                    asm volatile("invlpg [%0]" ::"m"(*(char *)(cr2 & ~0xFFF)) : "memory");
                }
                return;
            }
        }
        terminal_writestring(" cr2=");
        print_hex(cr2);
        ;
        break;
    }

    default:
        break;
    }
    terminal_writestring("\n");

    // infinite loop
    for (;;)
        asm volatile("cli; hlt");
}

// Syscall handler
void syscall_handler(struct register_t *regs)
{
    // arguments order
    // eax -> code
    // arg1...7 -> ebx, ecx, edx, esi, edi, ebp
    uint32_t code = regs->eax, arg1 = regs->ebx;
    switch (code)
    {
    case 1:
        terminal_writestring((char *)arg1);
        break;

    default:
        break;
    }
}

// Timer handler
uint32_t val = 0;
void timer_interrupt(void)
{
    val++;
    // terminal_writestring("Timer int ");
    // print_dec(val);
    terminal_putchar('\n');
    LAPIC_REG(0xB0) = 0; // EOI — any write, not a port_out like the PIC
}

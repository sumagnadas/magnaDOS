#include <stdint.h>
#include "kernel/video/tty.h"
#include "kernel/memory/alloc.h"
#include "kernel/interrupts/interrupts.h"
#include "kernel/misc/config.h"
#include "kernel/memory/slab.h"
#include "kernel/process/process.h"

extern void jump_user_code();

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

extern list_node *process_qf, *process_qe, *curr_process;
extern char stack_top[];
extern void proc_b_code(void);
extern uint32_t pg_dir[1024];

void kernel_main(void)
{

  /* Initialize terminal interface */
  terminal_initialize();
  terminal_setcolor(VGA_COLOR_GREEN);

  /* Terminal test */
  terminal_writestring("Hello, kernel World!\nKernel testing");
  terminal_setcolor(VGA_COLOR_RED);
  terminal_writestring("\nColor Testing");
  terminal_setcolor(vga_entry(VGA_COLOR_BLUE, VGA_COLOR_GREEN));
  terminal_writestring("\nColor mixing");
  terminal_setcolor(VGA_COLOR_LIGHT_GREEN);
  terminal_writestring("\nColor brightening\n");
  terminal_writestring("Hello, This is from kernel before jumping!\n");

  int status = heap_setup(kheap_start, HEAP_SIZE);
  if (!status)
    terminal_writestring("No heap? :(\n");

  // cache test for dynamic allocation
  cache *c = cache_init("string", 6);

  // Initial test
  char *smth = (char *)get_obj(c);
  smth[0] = 'H';
  smth[1] = '2';
  smth[2] = 'B';
  smth[3] = 'c';
  smth[4] = '\n';
  smth[5] = 0;
  terminal_writestring(smth);
  print_hex((uintptr_t)smth);
  terminal_writestring("\n");

  // multiple object test
  char *smthelse = (char *)get_obj(c);
  print_hex((uintptr_t)smthelse);
  terminal_writestring("\n");
  smthelse[0] = 'O';
  smthelse[1] = 'S';
  smthelse[2] = 'f';
  smthelse[3] = '3';
  smthelse[4] = 's';
  smthelse[5] = 0;
  terminal_writestring(smthelse);
  terminal_writestring("\n");

  // free an object test
  print_hex(slab_get_use((uintptr_t)smth));
  terminal_writestring("\n");
  free_obj(c, smthelse);
  print_hex(slab_get_use((uintptr_t)smth));
  terminal_writestring("\n");

  /* Number display testing */
  terminal_writestring("This is a number, ");
  print_dec(189);
  terminal_writestring(" and this is a hex, ");
  print_hex((uintptr_t)proc_b_code);
  terminal_putchar('\n');

  // Jump to userspace after all set up.
  pcb_t *proc_a = (pcb_t *)kmap(sizeof(pcb_t), false);
  pcb_t *proc_b = (pcb_t *)kmap(sizeof(pcb_t), false);

  // node setup
  curr_process = (list_node *)kmap(sizeof(list_node), false);
  curr_process->val = (uintptr_t)proc_a;

  list_node *node_b = (list_node *)kmap(sizeof(list_node), false);
  node_b->val = (uintptr_t)proc_b;

  // queue setup
  process_qf = node_b;
  process_qf->next = curr_process;
  process_qe = curr_process;

  curr_process->next = node_b;
  // pcb a
  proc_a->pid = 1;
  proc_a->kstack = (uintptr_t)stack_top;

  // pcb b
  proc_b->pid = 2;
  proc_b->eip = (uintptr_t)proc_b_code;
  uintptr_t kstack = (uintptr_t)kmap(4096, true), ustack = (uintptr_t)kmap(4096, true);

  proc_b->kstack = kstack + 4096;
  proc_b->saved_regs.esp = ustack + 4096;

  // mark the ustack as user read-write
  uint32_t pde_idx = ustack >> 22;
  uint32_t pte_idx = (ustack >> 12) & 0x3FF;

  uint32_t *table = (uint32_t *)((pg_dir[pde_idx] & ~0xFFF) + 0xC0000000);
  pg_dir[pde_idx] |= 0x7; /* bit 1 = R/W, bit 2 = U/S */
  table[pte_idx] |= 0x7;

  // jump to user code
  jump_user_code();
}
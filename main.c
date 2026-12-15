#include <stdint.h>
#include "kernel/video/tty.h"
#include "kernel/memory/alloc.h"
#include "kernel/interrupts/interrupts.h"
#include "kernel/misc/config.h"
#include "kernel/memory/slab.h"

extern void jump_user_code();

void syscall_handler(int code, uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6)
{
  switch (code)
  {
  case 1:
    terminal_writestring((char *)arg1);
    break;

  default:
    break;
  }
}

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
  print_hex(0x40);
  terminal_putchar('\n');

  // Jump to userspace after all set up.
  jump_user_code();
}
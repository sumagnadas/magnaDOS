#include <stdbool.h>
#include <stdint.h>
#include "kernel/video/tty.h"
#include "kernel/memory/alloc.h"
#include "kernel/interrupts/interrupts.h"
#include "kernel/misc/config.h"
// extern struct bitmap pfa;

/* Check if the compiler thinks you are targeting the wrong operating system. */
// #if defined(__linux__)
// #error \
//     "You are not using a cross-compiler, you will most certainly run into trouble"
// #endif

/* This tutorial will only work for the 32-bit ix86 targets. */
#if !defined(__i386__)
#error "This tutorial needs to be compiled with a ix86-elf compiler"
#endif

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

  // kmap test for dynamic allocation
  char *smth = (char *)kmap(6, false);
  smth[0] = 'H';
  smth[1] = '2';
  smth[2] = 'B';
  smth[3] = 'c';
  smth[4] = '\n';
  smth[5] = 0;
  terminal_writestring(smth);
  terminal_writestring("\n");
  print_hex((uintptr_t)smth);
  terminal_writestring("\n");
  char *smthelse = (char *)kmap(6, true);
  print_hex((uintptr_t)smthelse);
  terminal_writestring("\n");
  smthelse[0] = 'O';
  smthelse[1] = 'S';
  smthelse[2] = 'f';
  smthelse[3] = '3';
  smthelse[4] = 's';
  smthelse[5] = 0;
  terminal_writestring(smthelse);
  // for (int i = 0; i < 100; i += 4)
  // {
  //   uint32_t n = 0;
  //   n |= pfa.free[i] << 24;
  //   n |= pfa.free[i + 1] << 16;
  //   n |= pfa.free[i + 2] << 8;
  //   n |= pfa.free[i + 3];
  //   print_hex(n);
  // }
  terminal_writestring("\n");
  /* Number display testing*/
  terminal_writestring("This is a number, ");
  print_dec(189);
  terminal_writestring(" and this is a hex, ");
  print_hex(0x40);
  terminal_putchar('\n');

  // Jump to userspace after all set up.
  jump_user_code();
}
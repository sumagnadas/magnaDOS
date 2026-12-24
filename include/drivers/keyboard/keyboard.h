#ifndef KERNEL_DRIVERS_KEYB_H
#define KERNEL_DRIVERS_KEYB_H
#include <stdint.h>

/* Defines */
#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

/* Functions */
// External
extern void keyboard_handler();
extern char ioport_in(uint16_t);
extern void ioport_out(uint16_t, uint8_t);

// keyboard input handler
void kb_isr();

extern unsigned char keyboard_map[128];

#endif
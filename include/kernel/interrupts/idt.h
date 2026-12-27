/* Defines */
#define IDT_MAX_DESCRIPTORS 256
#define PIC1_COMMAND_PORT 0X20
#define PIC1_DATA_PORT 0X21
#define PIC2_COMMAND_PORT 0XA0
#define PIC2_DATA_PORT 0XA1
#define IDT_INTERRUPT_GATE_KERNEL 0x8E
#define IDT_INTERRUPT_GATE_USER 0xEE

/* Functions */
// common functions for exception handling
extern void *isr_stub_table[];

// functions defined in assembly
extern void syscall_stub();
extern void timer_handler();

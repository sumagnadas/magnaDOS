.intel_syntax noprefix

.extern exception_handler
.extern user_stack

/* Macros for easier setup of interrupts */
// Macro for vectors giving back error code
.macro isr_err_stub no
isr_stub_\no:
    push \no
    call exception_handler
    iret 
.endm

// Macro for vectors not giving back any error code
.macro isr_no_err_stub no
isr_stub_\no:
    push 0
    push \no
    call exception_handler
    iret 
.endm

// Table entry
.macro dd_stub no
    .long isr_stub_\no
.endm


/* Interrupts setup */
isr_no_err_stub 0
isr_no_err_stub 1
isr_no_err_stub 2
isr_no_err_stub 3
isr_no_err_stub 4
isr_no_err_stub 5
isr_no_err_stub 6
isr_no_err_stub 7
isr_err_stub    8
isr_no_err_stub 9
isr_err_stub    10
isr_err_stub    11
isr_err_stub    12
isr_err_stub    13
isr_err_stub    14
isr_no_err_stub 15
isr_no_err_stub 16
isr_err_stub    17
isr_no_err_stub 18
isr_no_err_stub 19
isr_no_err_stub 20
isr_no_err_stub 21
isr_no_err_stub 22
isr_no_err_stub 23
isr_no_err_stub 24
isr_no_err_stub 25
isr_no_err_stub 26
isr_no_err_stub 27
isr_no_err_stub 28
isr_no_err_stub 29
isr_err_stub    30
isr_no_err_stub 31

// Define the stub table for easy reference in interrupts.c
.altmacro
.global isr_stub_table
isr_stub_table:
    .set i, 0
.rep 32
    dd_stub %i
    .set i, i+1
.endr
.noaltmacro

.extern keyboard_isr
.extern user_code

.global ioport_in
.global ioport_out
.global keyboard_handler
.global jump_user_code
.global timer_handler

// Keyboard handling
ioport_in:
    mov edx, [esp+4] // port to read from
    in al, dx
    ret

ioport_out:
    mov edx, [esp+4] // port to write to 
    mov eax, [esp+8] // 8bit value to write
    out dx, al
    ret

keyboard_handler:
    pushad
    cld
    call kb_isr
    popad
    iret

timer_handler:
    pushad
    cld

    // Save user segments and switch to kernel data segment (0x10)
    // just in case someone mishandles the segment registers.
    push ds
    push es
    push fs
    push gs
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    call timer_interrupt

    // check if we have the proper stack frame setup for context switch
    // i.e. ring 3 to ring 0 transfer during timer interrupt
    xor eax, eax
    mov al, [esp+52]
    and eax, 3
    cmp eax, 3
    jne .end_timer_int
    
    // put the user esp in register_t.esp
    mov eax, [esp + 60]
    mov [esp + 28], eax
    
    // push the arguments
    mov eax, [esp + 48]     // User EIP
    lea ebx, [esp + 16]     // Pointer to struct register_t
    push eax                // 2nd arg: uint32_t eip
    push ebx                // 1st arg: struct register_t *regs

    call context_switch

    add esp, 8              // Clean up both pushed arguments (8 bytes)
.end_timer_int:
    pop gs
    pop fs
    pop es
    pop ds
    popad
    iret

// Jump to ring 3 after setting up necessary registers and stack
jump_user_code:
    mov ax, (4 * 8) | 3 // ring 3 data with bottom 2 bits set for ring 3
    mov ds, ax
    mov es, ax 
    mov fs, ax 
    mov gs, ax // SS is handled by iret

    // set up the stack frame iret expects
    push (4 * 8) | 3 // data selector
    lea eax, [user_stack + 4096] // push the user stack to switch to
    push eax

    // eflags
    pushf
    // sanitize it for NT bit. 
    // Note for self: better to sanitize as it will cause crash
    // as no prev_tss set since no hardware task switching set
    // up. EFLAGS cannot be trusted. NT bit (14) has to be cleared.
    pop eax
    and eax, ~(1 << 14)
    or  eax, (1 << 9)
    push eax

    push (3 * 8) | 3 // code selector (ring 3 code with bottom 2 bits set for ring 3)
    push offset user_code // instruction address to return to
    iret


// setup for syscall handler
.global syscall_stub
.extern syscall_handler
.extern context_switch
syscall_stub:
    pushad
    cld

    // Save user segments and switch to kernel data segment (0x10)
    push ds
    push es
    push fs
    push gs
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    // Push arguments for the syscall
    lea ebx, [esp + 16]     // Pointer to struct register_t
    push ebx                // 1st arg: struct register_t *regs

    call syscall_handler

    add esp, 4              // cleanup *regs from stack

    pop gs
    pop fs
    pop es
    pop ds
    popad
    iret
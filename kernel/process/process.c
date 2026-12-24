#include <stdint.h>
#include "kernel/process/process.h"
#include "drivers/video/tty.h"

// typedef struct process_context_t
// {
//     /* process info */
//     uint16_t pid;
//     uint32_t eip;
//     uintptr_t page_dir;

//     /* register and other data*/
//     uintptr_t kstack;             // process specific kernel stack
//     struct register_t saved_regs; // saved register values
// } __attribute((packed)) pcb_t;

extern struct tss TSS;
extern void ctx_switch(struct register_t regs, uint32_t eip);
list_node *process_qf = 0, *process_qe = 0, *curr_process = 0;

void context_switch(struct register_t *regs, uint32_t eip)
{
    pcb_t *curr_ctx = (pcb_t *)(curr_process->val);
    pcb_t *new_ctx = (pcb_t *)(process_qf->val);

    // save the current position in code.
    curr_ctx->eip = eip;

    // save the regs value.
    curr_ctx->saved_regs.eax = regs->eax;
    curr_ctx->saved_regs.ebx = regs->ebx;
    curr_ctx->saved_regs.ecx = regs->ecx;
    curr_ctx->saved_regs.edx = regs->edx;
    curr_ctx->saved_regs.edi = regs->edi;
    curr_ctx->saved_regs.esi = regs->esi;
    curr_ctx->saved_regs.ebp = regs->ebp;
    curr_ctx->saved_regs.esp = regs->esp;

    // switch the process kernel stack
    TSS.esp0 = new_ctx->kstack;

    // 1. Pop incoming process from front of ready queue
    list_node *next_proc = process_qf;
    process_qf = process_qf->next;
    // 3. Make incoming process the active running process
    // next_proc->next = (uintptr_t)0;
    curr_process = next_proc;

    // actually switch the process
    ctx_switch(new_ctx->saved_regs, new_ctx->eip);
}
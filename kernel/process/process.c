#include <stdint.h>
#include "kernel/process/process.h"
#include "drivers/video/tty.h"

extern struct tss TSS;
extern void ctx_switch(struct register_t regs, uint32_t eip);
pcb_t *sched(void);
pcb_t *curr_process = 0;
list_node *process_qf = 0, *process_qe = 0;

void context_switch(struct register_t *regs, uint32_t eip)
{
    pcb_t *curr_ctx = curr_process;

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

    // get the new process and change global state
    pcb_t *new_ctx = sched();
    curr_process = new_ctx;

    // switch the process kernel stack
    TSS.esp0 = new_ctx->kstack;

    // actually switch the process
    ctx_switch(new_ctx->saved_regs, new_ctx->eip);
}

// Round robin
pcb_t *sched()
{
    // first process is the round robin position
    list_node *next_proc = process_qf;
    process_qf = process_qf->next;

    // add the curr process at the end of the node
    process_qe->next = next_proc;
    process_qe = next_proc;

    return (pcb_t *)(next_proc->val);
}
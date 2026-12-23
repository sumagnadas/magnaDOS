#include "kernel/userspace.h"

void user_code()
{
    char *mesg = "HAHA";
    for (;;)
    {
        asm volatile("int 0x80"
                     :
                     : "a"(1), "b"(mesg) : "memory");
    }
}

void proc_b_code()
{
    char *mesg = "HUHU";
    for (;;)
    {
        asm volatile("int 0x80"
                     :
                     : "a"(1), "b"(mesg) : "memory");
    }
}
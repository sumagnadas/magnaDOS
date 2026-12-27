#include "kernel/userspace.h"

void user_code()
{
    char *mesg = "HAHA";
    long long int v = 0;
    for (;;)
    {
        // curb the amount of printing
        if (!(v++ % 0x1000000))
            asm volatile("int 0x80"
                         :
                         : "a"(1), "b"(mesg) : "memory");
    }
}

void proc_b_code()
{
    char *mesg = "HUHU";
    long long int v = 0;
    for (;;)
    {
        // curb the amount of printing
        if (!(v++ % 0x1000000))
            asm volatile("int 0x80"
                         :
                         : "a"(1), "b"(mesg) : "memory");
    }
}
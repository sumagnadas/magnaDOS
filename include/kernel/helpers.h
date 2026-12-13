#include <stdint.h>
#include <stddef.h>

static inline uint64_t read_msr(uint32_t msr)
{
    uint32_t lo;
    uint32_t hi;

    asm volatile(
        "rdmsr"
        : "=a"(lo), "=d"(hi)
        : "c"(msr));

    return ((uint64_t)hi << 32) | lo;
}

static inline void write_msr(uint32_t msr, uint64_t value)
{
    uint32_t lo = (uint32_t)value;
    uint32_t hi = (uint32_t)(value >> 32);

    asm volatile(
        "wrmsr"
        :
        : "c"(msr), "a"(lo), "d"(hi)
        : "memory");
}

static size_t strlen(const char *str)
{
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}
#pragma once
#include <stdint.h>
#include <machos/abi.h>

namespace machos {
// Native syscall ABI: rax=n, rdi/rsi/rdx/r10/r8=args; rcx/r11 are clobbered.
inline uintptr_t call(uintptr_t n, uintptr_t a = 0, uintptr_t b = 0,
                      uintptr_t c = 0, uintptr_t d = 0, uintptr_t e = 0) {
    register uintptr_t r10 asm("r10") = d;
    register uintptr_t r8 asm("r8") = e;
    asm volatile("syscall" : "+a"(n) : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8)
                 : "rcx", "r11", "memory", "cc");
    return n;
}
inline bool failed(uintptr_t result) { return result >= MC_ERR_MIN; }
}

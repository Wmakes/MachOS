.section .text
.global _start
.type _start, @function
_start:
    # MachOS supplies argc/argv/envp in rdi/rsi/rdx, rather than on the stack.
    xor %ebp, %ebp
    and $-16, %rsp
    call __machos_entry
    ud2
.size _start, .-_start
.section .note.GNU-stack,"",@progbits

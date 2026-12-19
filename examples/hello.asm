default rel
global main
extern printf
section .data
    fmt db "ASM", 0xE7, 0x89, 0x88, ":", 0x20, "%d", 10, 0
section .text
main:
    sub rsp, 40
    mov rcx, fmt
    mov edx, 45
    call printf
    add rsp, 40
    xor eax, eax
    ret
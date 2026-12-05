%include "asm_io.inc"

segment .data
    msg_sum db "The total sum of the array (1-100) is: ", 0


segment .bss
    array resd 100

segment .text
    global asm_main

asm_main:
    enter 0, 0
    pusha
    mov ecx, 0

init_loop:
    mov eax, ecx
    add eax, 1
    mov [array + ecx * 4], eax
    inc ecx
    cmp ecx, 100
    jl init_loop
    mov ebx, 0
    mov ecx, 0

sum_loop:
    add ebx, [array + ecx * 4]
    inc ecx
    cmp ecx, 100
    jl sum_loop
    mov eax, msg_sum
    call print_string
    mov eax, ebx
    call print_int
    call print_nl
    popa
    mov eax, 0
    leave
    ret

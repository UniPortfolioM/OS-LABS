%include "asm_io.inc"

segment .data
    prompt_start db "Enter start index (0-99): ", 0
    prompt_end db "Enter end index (0-99) ", 0
    result_msg db "The sun of the range is, ", 0
    error_msg db "Error: Invalid Range Specified ", 0

segment .bss
    array resd 100
    start_index resd 1
    end_index resd 1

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
    
    mov eax, prompt_start
    call print_string
    call read_int
    mov [start_index], eax

    mov eax, prompt_end
    call print_string
    call read_int
    mov [end_index], eax

    mov eax, [start_index]
    mov ebx, [end_index]

    cmp eax, 0
    jl invalid_range

    cmp eax, 100
    jge invalid_range

    cmp ebx, 0
    jl invalid_range

    cmp ebx, 100
    jge invalid_range

    cmp eax, ebx
    jg invalid_range

    mov ecx, eax
    mov edx, 0

sum_loop:  
    add edx, [array + ecx * 4]
    cmp ecx, ebx
    je result
    inc ecx
    jmp sum_loop

result:
    mov eax, result_msg
    call print_string
    mov eax, edx
    call print_int
    call print_nl
    jmp end_program

invalid_range:
    mov eax, error_msg
    call print_string

end_program:
    popa
    mov eax, 0
    leave
    ret

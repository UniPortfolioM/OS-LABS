%include "asm_io.inc"

segment .data
prompt_name db "Enter your name: ", 0
prompt_count db "Enter a number (51-99): ", 0
hello_msg db "Hello, ", 0
error_msg db "Error: Number must be between 50 and 100 ", 0

segment .bss
name_buf resb 64
count resd 1

segment .text
global asm_main

asm_main:
enter 0, 0 
pusha

mov eax, prompt_name
call print_string
mov edi, name_buf

read_name:
    call read_char
    cmp al, 10
    je end_name
    mov [edi], al
    inc edi
    jmp read_name

end_name:
    mov byte [edi], 0
    mov eax, prompt_count
    call print_string
    call read_int
    mov [count], eax
    cmp eax, 50
    jle invalid_input
    cmp eax, 100
    jge invalid_input
    mov ecx, [count]

print_loop:
    push ecx
    mov eax, hello_msg
    call print_string
    mov eax, name_buf
    call print_string
    call print_nl
    pop ecx
    loop print_loop
    jmp end_program

invalid_input:
    mov eax, error_msg
    call print_string
    call print_nl

end_program:
    popa
    mov eax, 0
    leave
    ret

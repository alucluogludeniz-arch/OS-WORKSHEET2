; loader.asm - the first code that runs when GRUB boots our OS

global loader                   ; the entry symbol for ELF (see link.ld)
extern kmain                    ; kmain is written in C (kmain.c)
extern sum_of_three             ; also in kmain.c

MAGIC_NUMBER      equ 0x1BADB002   ; magic number GRUB looks for
FLAGS             equ 0x0          ; multiboot flags
CHECKSUM          equ -MAGIC_NUMBER ; magic + flags + checksum has to be 0
KERNEL_STACK_SIZE equ 4096         ; 4 KB stack for the C code

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE      ; reserve space for the stack

section .text
align 4
    dd MAGIC_NUMBER             ; the multiboot header
    dd FLAGS
    dd CHECKSUM

loader:
    ; task 1 - put 0xCAFEBABE in eax (check logQ.txt to see it)
    mov eax, 0xCAFEBABE

    ; task 2 - C needs a stack, so point esp at the END of kernel_stack
    ; (the stack grows down towards lower addresses)
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    ; call sum_of_three(1, 2, 3) - arguments are pushed last one first (cdecl)
    push dword 3
    push dword 2
    push dword 1
    call sum_of_three           ; the result comes back in eax (= 6)
    add esp, 12                 ; take the 3 arguments off the stack again

    ; call kmain(result) - pass the answer into C
    push eax
    call kmain
    add esp, 4

.loop:
    jmp .loop                   ; loop forever (there is nothing to return to)

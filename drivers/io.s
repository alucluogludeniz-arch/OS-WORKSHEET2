; io.s - functions to talk to I/O ports (C can't do in/out by itself)

global outb
; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] return address
outb:
    mov al, [esp + 8]
    mov dx, [esp + 4]
    out dx, al
    ret

global outw
; outw - send a word (2 bytes) to an I/O port, used for shutdown
outw:
    mov ax, [esp + 8]
    mov dx, [esp + 4]
    out dx, ax
    ret

global inb
; inb - returns a byte from the given I/O port
; stack: [esp + 4] the address of the I/O port
;        [esp    ] the return address
inb:
    mov dx, [esp + 4]
    in al, dx                   ; the byte ends up in al = the return value
    ret

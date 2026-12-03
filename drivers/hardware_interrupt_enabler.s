global enable_hardware_interrupts
enable_hardware_interrupts:
    sti
    ret

global disable_hardware_interrupts
disable_hardware_interrupts:
    cli
    ret

; wait_for_interrupt - turn interrupts on and sleep until one arrives.
; sti only takes effect after the NEXT instruction, so no interrupt can
; sneak in between sti and hlt (otherwise we could sleep through a key press)
global wait_for_interrupt
wait_for_interrupt:
    sti
    hlt
    ret

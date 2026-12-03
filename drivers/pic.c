#include "pic.h"
#include "io.h"

/* by default the PIC sends IRQ 0-7 as interrupts 0x08-0x0F, which clash with
   the CPU's own exceptions. remapping moves them to offset1.. and offset2.. */
void pic_remap(s32int offset1, s32int offset2)
{
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);  /* start the setup */
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_1_DATA, offset1);                         /* ICW2: new offsets */
    outb(PIC_2_DATA, offset2);
    outb(PIC_1_DATA, 4);                               /* ICW3: slave is on IRQ2 */
    outb(PIC_2_DATA, 2);
    outb(PIC_1_DATA, PIC_ICW4_8086);                   /* ICW4: 8086 mode */
    outb(PIC_2_DATA, PIC_ICW4_8086);

    /* mask (turn off) every IRQ. we only switch on the ones we have handlers
       for, otherwise e.g. the timer fires and there is no IDT entry for it */
    outb(PIC_1_DATA, 0xFF);
    outb(PIC_2_DATA, 0xFF);
}

/* tell the PIC we finished handling the interrupt, or it won't send another one */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;     /* not from the PIC */
    }
    if (interrupt >= PIC_2_OFFSET) {
        outb(PIC_2_COMMAND_PORT, PIC_ACKNOWLEDGE);  /* slave needs it too */
    }
    outb(PIC_1_COMMAND_PORT, PIC_ACKNOWLEDGE);
}

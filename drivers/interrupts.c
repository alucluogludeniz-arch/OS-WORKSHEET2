#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "frame_buffer.h"
#include "keyboard.h"
#include "input.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD 33

/* max characters you can type on one line. same as the terminal's buffer - 1,
   so what you see on screen is always what ends up in readline */
#define MAX_LINE_LENGTH 70

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

/* how many characters have been typed on the current line, so backspace
   can't delete the prompt */
static u32int line_length = 0;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF; // offset bits 16..31
    idt_descriptors[index].offset_low = (address & 0xFFFF);        // offset bits 0..15

    idt_descriptors[index].segment_selector = 0x08; // The second (code) segment selector in GDT: one segment is 64b.
    idt_descriptors[index].reserved = 0x00;         // Reserved.

    /*
       Bit:     | 31              16 | 15 | 14 13 | 12 | 11 10 9 8 | 7 6 5 | 4 3 2 1 0 |
       Content: | offset high        | P  | DPL   | S  | D and  GateType | 0 0 0 | reserved

       P   If the handler is present in memory or not (1 = present, 0 = not present).
       DPL Descriptor Privilige Level, the privilege level the handler can be called from (0, 1, 2, 3).
       S   Storage Segment. Set to 0 for interrupt gates.
       D   Size of gate, (1 = 32 bits, 0 = 16 bits).
    */
    idt_descriptors[index].type_and_attr = (0x01 << 7) |               // P
                                           (0x00 << 6) | (0x00 << 5) | // DPL
                                           0xe;                        // 0b1110=0xE 32-bit interrupt gate
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (u32int) &idt_descriptors;
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1; // size is "last byte", so -1
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    // Unmask keyboard interrupt (IRQ1)
    outb(0x21, inb(0x21) & ~(1 << 1));
}

/* Interrupt handlers ********************************************************/

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu, u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int input;
    u8int ascii;

    switch (interrupt) {
        case INTERRUPTS_KEYBOARD:
            while ((inb(0x64) & 1)) {               // while the keyboard has data for us
                input = keyboard_read_scan_code();

                if (!(input & 0x80) && input <= KEYBOARD_MAX_ASCII) { // Key press, not release
                    ascii = keyboard_scan_code_to_ascii(input);

                    if (ascii == '\b') {
                        // Handle backspace - only if there is something typed on this line
                        if (line_length > 0) {
                            fb_backspace();
                            line_length--;
                            input_buffer_put(ascii);
                        }
                    } else if (ascii == '\n') {
                        // Handle newline
                        fb_newline();
                        line_length = 0;
                        input_buffer_put(ascii);
                    } else if (ascii != 0 && line_length < MAX_LINE_LENGTH) {
                        // Display character and save it for getc()
                        fb_write_char(ascii);
                        line_length++;
                        input_buffer_put(ascii);
                    }
                }
            }
            pic_acknowledge(interrupt);
            break;

        default:
            break;
    }
}

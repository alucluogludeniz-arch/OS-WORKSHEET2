#include "input.h"
#include "hardware_interrupt_enabler.h"

/* circular buffer: the interrupt handler adds at head, getc takes from tail.
   head == tail means it's empty. volatile because the interrupt changes it
   behind the back of the normal code */
static volatile u8int buffer[INPUT_BUFFER_SIZE];
static volatile u32int head = 0;
static volatile u32int tail = 0;

void input_buffer_put(u8int c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return;     /* buffer is full, drop the key instead of overwriting old ones */
    }
    buffer[head] = c;
    head = next;
}

u8int getc(void)
{
    u8int c;

    /* turn interrupts off while we look at head/tail so the keyboard
       handler can't change them in the middle */
    disable_hardware_interrupts();
    while (head == tail) {
        wait_for_interrupt();           /* buffer empty: sleep until a key comes */
        disable_hardware_interrupts();
    }
    c = buffer[tail];
    tail = (tail + 1) % INPUT_BUFFER_SIZE;
    enable_hardware_interrupts();

    return c;
}

u32int readline(char *buf, u32int size)
{
    u32int len = 0;
    u8int c;

    if (size == 0) {
        return 0;
    }

    while (1) {
        c = getc();
        if (c == '\n') {
            break;                      /* enter = done */
        } else if (c == '\b') {
            if (len > 0) {
                len--;                  /* backspace removes the last char */
            }
        } else if (len < size - 1) {    /* keep 1 byte for the 0 at the end */
            buf[len] = c;
            len++;
        }
    }
    buf[len] = '\0';
    return len;
}

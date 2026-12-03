#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "type.h"

#define INPUT_BUFFER_SIZE 256

void input_buffer_put(u8int c);            /* called by the keyboard interrupt */
u8int getc(void);                          /* take one character out (waits if empty) */
u32int readline(char *buf, u32int size);   /* read until Enter, returns the length */

#endif

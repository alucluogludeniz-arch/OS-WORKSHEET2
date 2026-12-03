#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

#include "type.h"

#define FB_WIDTH  80
#define FB_HEIGHT 25

/* my 2D framebuffer API */
void fb_clear(void);                          /* clear the screen, cursor to 0,0 */
void fb_move(u16int x, u16int y);             /* move the cursor to column x, row y */
void fb_set_colour(u8int fg, u8int bg);       /* colour for the text written after this */
void fb_write_char(char c);                   /* write one character at the cursor */
void fb_write_string(const char *s);          /* write a 0-terminated string */
void fb_write_int(s32int n);                  /* write a number in decimal */
void fb_write_hex(u32int n);                  /* write a number in hex, e.g. 0xCAFEBABE */
void fb_newline(void);                        /* go to the start of the next line */
void fb_backspace(void);                      /* delete the character before the cursor */

#endif

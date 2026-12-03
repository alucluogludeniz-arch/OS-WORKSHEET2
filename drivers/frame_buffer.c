#include "frame_buffer.h"
#include "io.h"

/* the framebuffer is memory-mapped at 0xB8000.
   each cell is 2 bytes: [character][colour]  colour = bg in the top 4 bits, fg in the bottom 4 */
#define FB_ADDRESS 0x000B8000

/* the cursor is controlled with I/O ports */
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

static char *fb = (char *) FB_ADDRESS;
static u16int cursor_x = 0;
static u16int cursor_y = 0;
static u8int colour = (BLACK << 4) | LIGHT_GREY;

/* put character c with colour col in cell number i (i = y*80 + x) */
static void fb_write_cell(u32int i, char c, u8int col)
{
    fb[i * 2] = c;
    fb[i * 2 + 1] = col;
}

/* move the blinking hardware cursor to where our cursor is */
static void fb_update_cursor(void)
{
    u16int pos = cursor_y * FB_WIDTH + cursor_x;

    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);       /* top 8 bits */
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0xFF);              /* bottom 8 bits */
}

/* when we go past the last row, move every row up by one and empty the last row */
static void fb_scroll(void)
{
    u32int i;

    for (i = 0; i < (FB_HEIGHT - 1) * FB_WIDTH; i++) {
        fb[i * 2] = fb[(i + FB_WIDTH) * 2];
        fb[i * 2 + 1] = fb[(i + FB_WIDTH) * 2 + 1];
    }
    for (i = (FB_HEIGHT - 1) * FB_WIDTH; i < FB_HEIGHT * FB_WIDTH; i++) {
        fb_write_cell(i, ' ', colour);
    }
    cursor_y = FB_HEIGHT - 1;
}

void fb_clear(void)
{
    u32int i;

    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', colour);
    }
    fb_move(0, 0);
}

void fb_move(u16int x, u16int y)
{
    if (x >= FB_WIDTH) x = FB_WIDTH - 1;     /* don't let the cursor go off the screen */
    if (y >= FB_HEIGHT) y = FB_HEIGHT - 1;
    cursor_x = x;
    cursor_y = y;
    fb_update_cursor();
}

void fb_set_colour(u8int fg, u8int bg)
{
    colour = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_newline(void)
{
    cursor_x = 0;
    cursor_y++;
    if (cursor_y >= FB_HEIGHT) {
        fb_scroll();
    }
    fb_update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, colour);
    cursor_x++;
    if (cursor_x >= FB_WIDTH) {     /* end of the line, wrap to the next one */
        fb_newline();
    } else {
        fb_update_cursor();
    }
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {      /* go back to the end of the line above */
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    } else {
        return;                     /* already at 0,0 */
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', colour);
    fb_update_cursor();
}

void fb_write_string(const char *s)
{
    while (*s != '\0') {
        fb_write_char(*s);
        s++;
    }
}

void fb_write_int(s32int n)
{
    char digits[12];
    int count = 0;
    u32int value;

    if (n < 0) {
        fb_write_char('-');
        value = (u32int)(-(n + 1)) + 1;   /* this way -2147483648 works too */
    } else {
        value = (u32int) n;
    }

    /* get the digits backwards (last digit first) */
    do {
        digits[count] = '0' + (value % 10);
        value = value / 10;
        count++;
    } while (value > 0);

    /* then print them the right way round */
    while (count > 0) {
        count--;
        fb_write_char(digits[count]);
    }
}

void fb_write_hex(u32int n)
{
    const char *hex = "0123456789ABCDEF";
    int shift;

    fb_write_string("0x");
    for (shift = 28; shift >= 0; shift -= 4) {   /* 8 hex digits, 4 bits each */
        fb_write_char(hex[(n >> shift) & 0xF]);
    }
}

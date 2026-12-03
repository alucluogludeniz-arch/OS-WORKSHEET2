#include "frame_buffer.h"
#include "interrupts.h"
#include "hardware_interrupt_enabler.h"
#include "terminal.h"

/* ---------- task 2: C functions ---------- */

/* from chapter 3 of the book, called from loader.asm */
int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

/* my own function 1: the biggest of three numbers */
int max_of_three(int a, int b, int c)
{
    int max = a;
    if (b > max) max = b;
    if (c > max) max = c;
    return max;
}

/* my own function 2: n! = 1 * 2 * ... * n */
int factorial(int n)
{
    int result = 1;
    while (n > 1) {
        result = result * n;
        n--;
    }
    return result;
}

/* ---------- task 3: test the framebuffer API ---------- */

static void framebuffer_test(void)
{
    fb_set_colour(WHITE, BLUE);
    fb_write_string(" myos - worksheet 2 ");
    fb_set_colour(LIGHT_GREY, BLACK);

    /* fb_move: write something somewhere else on the screen */
    fb_move(55, 0);
    fb_set_colour(YELLOW, BLACK);
    fb_write_string("I am at x=55, y=0");

    fb_move(0, 4);
    fb_set_colour(LIGHT_RED, BLACK);
    fb_write_string("red ");
    fb_set_colour(LIGHT_GREEN, BLACK);
    fb_write_string("green ");
    fb_set_colour(LIGHT_BLUE, BLACK);
    fb_write_string("blue ");
    fb_set_colour(BLACK, LIGHT_GREY);
    fb_write_string("black on grey");
    fb_set_colour(LIGHT_GREY, BLACK);

    fb_move(0, 5);
    fb_write_string("numbers: ");
    fb_write_int(2026);
    fb_write_string(", ");
    fb_write_int(-42);
    fb_write_string(", hex ");
    fb_write_hex(0xCAFEBABE);
    fb_write_char('\n');
}

void kmain(int sum_from_loader)
{
    fb_clear();
    framebuffer_test();

    /* task 2 results */
    fb_move(0, 2);
    fb_write_string("sum_of_three(1, 2, 3) from loader.asm = ");
    fb_write_int(sum_from_loader);
    fb_move(0, 3);
    fb_write_string("max_of_three(4, 9, 2) = ");
    fb_write_int(max_of_three(4, 9, 2));
    fb_write_string("   factorial(5) = ");
    fb_write_int(factorial(5));

    /* part 2: keyboard interrupts + terminal */
    fb_move(0, 7);
    interrupts_install_idt();
    enable_hardware_interrupts();
    terminal_run();     /* never returns */
}

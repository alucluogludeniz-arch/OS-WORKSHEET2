#include "terminal.h"
#include "frame_buffer.h"
#include "input.h"
#include "io.h"
#include "hardware_interrupt_enabler.h"

#define LINE_SIZE 71   /* 70 characters + the 0 at the end */
#define OS_VERSION "myos version 0.2 (worksheet 2)"

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_colour(char *args);
static void cmd_shutdown(char *args);

/* the table of commands - to add a new one just add a line here */
static struct command commands[] = {
    { "help",     "show this list",                        cmd_help },
    { "echo",     "echo [text] - print the text",          cmd_echo },
    { "clear",    "clear the screen",                      cmd_clear },
    { "version",  "show the OS version",                   cmd_version },
    { "colour",   "colour [red|green|blue|yellow|white|grey]", cmd_colour },
    { "shutdown", "stop the OS",                           cmd_shutdown },
};

#define NUM_COMMANDS (sizeof(commands) / sizeof(commands[0]))

static u8int text_colour = LIGHT_GREY;

/* there is no C library so I need my own string compare. returns 1 if same */
static int str_equal(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void cmd_help(__attribute__((unused)) char *args)
{
    u32int i;

    fb_write_string("commands:\n");
    for (i = 0; i < NUM_COMMANDS; i++) {
        fb_write_string("  ");
        fb_write_string(commands[i].name);
        fb_write_string(" - ");
        fb_write_string(commands[i].help);
        fb_write_char('\n');
    }
}

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_write_char('\n');
}

static void cmd_clear(__attribute__((unused)) char *args)
{
    fb_clear();
}

static void cmd_version(__attribute__((unused)) char *args)
{
    fb_write_string(OS_VERSION);
    fb_write_char('\n');
}

static void cmd_colour(char *args)
{
    if (str_equal(args, "red"))         text_colour = LIGHT_RED;
    else if (str_equal(args, "green"))  text_colour = LIGHT_GREEN;
    else if (str_equal(args, "blue"))   text_colour = LIGHT_BLUE;
    else if (str_equal(args, "yellow")) text_colour = YELLOW;
    else if (str_equal(args, "white"))  text_colour = WHITE;
    else if (str_equal(args, "grey"))   text_colour = LIGHT_GREY;
    else {
        fb_write_string("unknown colour, try: colour red\n");
        return;
    }
    fb_set_colour(text_colour, BLACK);
    fb_write_string("colour changed\n");
}

static void cmd_shutdown(__attribute__((unused)) char *args)
{
    fb_write_string("shutting down...\n");
    outw(0x604, 0x2000);    /* this makes qemu turn the machine off */

    /* if we are still here it didn't work, so just stop the CPU */
    fb_write_string("it is now safe to quit qemu\n");
    disable_hardware_interrupts();
    while (1) {
        __asm__ volatile ("hlt");
    }
}

/* split the line into the command (first word) and the args (the rest),
   then find the command in the table and run it */
static void run_command(char *line)
{
    char *name;
    char *args;
    u32int i;

    while (*line == ' ') line++;     /* skip spaces at the start */
    if (*line == '\0') {
        return;                      /* empty line, nothing to do */
    }

    name = line;
    args = line;
    while (*args != ' ' && *args != '\0') args++;   /* find the end of the first word */
    if (*args == ' ') {
        *args = '\0';                /* end the command name here */
        args++;
        while (*args == ' ') args++; /* skip spaces before the args */
    }

    for (i = 0; i < NUM_COMMANDS; i++) {
        if (str_equal(name, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }

    fb_write_string("unknown command: ");
    fb_write_string(name);
    fb_write_string(" (type help)\n");
}

void terminal_run(void)
{
    char line[LINE_SIZE];

    fb_write_string("type help to see the commands\n");
    while (1) {
        fb_set_colour(LIGHT_GREEN, BLACK);
        fb_write_string("myos> ");
        fb_set_colour(text_colour, BLACK);

        readline(line, LINE_SIZE);
        run_command(line);
    }
}

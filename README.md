# OS Worksheet 2 - Tiny OS

This is my repo for worksheet 2 (part 1 and part 2). It's a really small operating system that boots with GRUB in qemu. It writes text to the screen with a framebuffer driver, gets keyboard input with interrupts, and has a little terminal with some commands.

I followed chapters 2, 3, 4 and 6 of The Little Book of OS Development.

## Folders

```
source/    loader.asm (where it starts), link.ld, kmain.c, terminal.c
drivers/   frame_buffer, io, pic, interrupts, keyboard, input (the buffer)
iso/       boot/grub/menu.lst - the grub folder that goes on the iso
Makefile
```

## How to build and run (on csctcloud)

```
make              # builds kernel.elf and os.iso
make run          # part 1 task 1, no screen, writes the cpu log to logQ.txt
make run-curses   # runs it with the screen in the terminal
make clean
```

To quit `make run` press **Ctrl+A** then **X**. `make run-curses` can't be quit from the keyboard because qemu takes all the keys, so in a second terminal do `telnet localhost 45454` and type `quit`. If the port is already used by someone else on the server you can pick another one with `make run-curses PORT=45999`.

I took the `-d cpu -D logQ.txt` off the curses run because the log gets massive when the OS is running for a while waiting for keys, and the server is already nearly full.

---

# Part 1

## Task 1 - Booting

The first kernel only puts `0xCAFEBABE` into eax and then loops forever. GRUB only jumps to our code if it finds the multiboot header at the start, so the asm file starts with the magic number, the flags and a checksum (magic + flags + checksum has to be 0):

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
```

There's no C library or `main` like in worksheet 1, so it gets linked with `ld` and the linker script `link.ld`, which puts the code at 1MB (0x00100000) because the memory below that is used by GRUB, the BIOS and memory mapped I/O. `ENTRY(loader)` says where execution starts.

On csctcloud `ld` gave a warning "missing .note.GNU-stack section implies executable stack" (same as in worksheet 1), so I added `-z noexecstack` to the ld flags.

The Makefile builds `kernel.elf`, copies it into `iso/boot/`, copies `stage2_eltorito` from `/opt/os` into `iso/boot/grub/`, and then makes `os.iso` with genisoimage. `menu.lst` tells grub where the kernel is.

To test it I ran `make run`, quit it, and searched the log:

```
grep -m1 CAFEBABE logQ.txt
```

![cafebabe in the log](screenshots/task1_cafebabe.png)

EAX=cafebabe shows up, so the OS booted and ran my code.

## Task 2 - Calling C

C needs a stack, and there isn't one when grub jumps to us, so I reserve 4KB in `.bss` and point esp at the **end** of it, because the stack grows downwards:

```nasm
KERNEL_STACK_SIZE equ 4096
section .bss
kernel_stack:
    resb KERNEL_STACK_SIZE
...
    mov esp, kernel_stack + KERNEL_STACK_SIZE
```

Then I call `sum_of_three(1, 2, 3)` from the book. With the cdecl convention the arguments are pushed backwards (last one first) and the answer comes back in eax:

```nasm
    push dword 3
    push dword 2
    push dword 1
    call sum_of_three    ; eax = 6
    add esp, 12          ; remove the 3 arguments
    push eax             ; pass the 6 to kmain
    call kmain
```

My two extra C functions are `max_of_three(a, b, c)` and `factorial(n)` in `kmain.c`. kmain prints all the results on the screen (see the task 3 screenshot):

| function | expected | got |
|---|---|---|
| sum_of_three(1, 2, 3) (called from asm) | 6 | 6 |
| max_of_three(4, 9, 2) | 9 | 9 |
| factorial(5) | 120 | 120 |

The C files are compiled with `-nostdlib -nostdinc -fno-builtin -ffreestanding` because there is no standard library in our OS, and `-fno-pie` so the code doesn't try to use position independent stuff that needs a loader.

## Task 3 - Framebuffer driver

The framebuffer is memory mapped at `0xB8000`. The screen is 80x25 and every cell is 2 bytes: the character and then the colour (background in the top 4 bits, foreground in the bottom 4).

```c
static char *fb = (char *) FB_ADDRESS;   // 0xB8000

static void fb_write_cell(u32int i, char c, u8int col)
{
    fb[i * 2] = c;
    fb[i * 2 + 1] = col;
}
```

The blinking cursor is different, it uses I/O ports so I need `outb` which is written in assembler in `io.s`. The position is 16 bits so it's sent in two halves:

```c
u16int pos = cursor_y * FB_WIDTH + cursor_x;
outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
outb(FB_DATA_PORT, (pos >> 8) & 0xFF);
outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
outb(FB_DATA_PORT, pos & 0xFF);
```

My API (`drivers/frame_buffer.h`):

| function | what it does |
|---|---|
| `fb_clear()` | clears the screen and puts the cursor at 0,0 |
| `fb_move(x, y)` | moves the cursor to column x, row y |
| `fb_set_colour(fg, bg)` | colour for everything written after |
| `fb_write_char(c)` | one character, handles `\n` and wraps at the end of a line |
| `fb_write_string(s)` | a string |
| `fb_write_int(n)` | a number, also negative ones |
| `fb_write_hex(n)` | a number in hex like 0xCAFEBABE |
| `fb_newline()` / `fb_backspace()` | used by the keyboard in part 2 |

When the text gets to the bottom it scrolls up instead of going off the screen. For `fb_write_int` I get the digits with `% 10` which gives them backwards, so I store them and print them in reverse.

The test is in `framebuffer_test()` in kmain.c: a title with a blue background, text moved to x=55 with `fb_move`, different colours, and numbers.

![framebuffer test](screenshots/task3_framebuffer.png)

Everything came out where it should: the yellow text is at x=55 on the top row, the colours are right, -42 prints with the minus, and 0xCAFEBABE comes out correctly in hex. The cursor is after the prompt, so the cursor code with the I/O ports works too.

---

# Part 2

## Interrupts

When a key is pressed the keyboard sends IRQ 1 to the PIC, and the PIC interrupts the CPU. The CPU looks in the IDT (interrupt descriptor table) to find the handler.

- `pic_remap` moves IRQs 0-15 to interrupts 32-47, because by default they clash with the CPU's own exceptions. So the keyboard (IRQ 1) becomes interrupt **33**. I also mask all the IRQs at the end of the remap and only unmask the keyboard, because otherwise the timer would fire and there's no IDT entry for it, which crashes the OS.
- `interrupts_install_idt` puts `interrupt_handler_33` in entry 33 and loads the table with `lidt` (in `interrupt_handlers.s`).
- `interrupt_asm.s` saves all the registers, calls the C `interrupt_handler`, restores them and returns with `iret`.
- `pic_acknowledge` has to be called at the end or the PIC won't send any more interrupts.

One thing I changed from the worksheet: the order of `struct cpu_state`. The asm pushes eax first and edi last, and the stack grows down, so edi ends up at the lowest address. That means edi has to be the first field in the struct, not eax.

## Task 1 - Showing keyboard input

```c
input = keyboard_read_scan_code();
if (!(input & 0x80) && input <= KEYBOARD_MAX_ASCII) {   // key press, not release
    ascii = keyboard_scan_code_to_ascii(input);
    if (ascii == '\b') {
        if (line_length > 0) { fb_backspace(); line_length--; input_buffer_put(ascii); }
    } else if (ascii == '\n') {
        fb_newline(); line_length = 0; input_buffer_put(ascii);
    } else if (ascii != 0 && line_length < MAX_LINE_LENGTH) {
        fb_write_char(ascii); line_length++; input_buffer_put(ascii);
    }
}
```

The keyboard gives scan codes, not letters, and releasing a key also sends a code (with bit 7 set), so those get ignored. I added `line_length` so backspace can't delete the `myos>` prompt, and so you can't type more on the screen than fits in the terminal's buffer.

## Task 2 - Input buffer (getc and readline)

The characters go into a **circular buffer** (256 bytes). The interrupt handler adds at `head` and `getc` takes from `tail`. When it gets to the end it goes back to 0 with `% INPUT_BUFFER_SIZE`. If `head == tail` it's empty, and if adding would make head catch up to tail it's full, so the new key gets dropped instead of overwriting old ones.

```c
u8int getc(void)
{
    disable_hardware_interrupts();
    while (head == tail) {
        wait_for_interrupt();           // sleep until a key comes
        disable_hardware_interrupts();
    }
    c = buffer[tail];
    tail = (tail + 1) % INPUT_BUFFER_SIZE;
    enable_hardware_interrupts();
    return c;
}
```

Synchronisation: the buffer is changed by the interrupt handler and by getc, so I turn interrupts off while getc looks at head and tail. When the buffer is empty it calls `wait_for_interrupt` which does `sti` then `hlt`. `sti` only takes effect after the next instruction, so a key press can't sneak in between and make it sleep forever. The variables are `volatile` so the compiler always reads them again from memory.

`readline(buf, size)` calls getc until Enter. Backspace removes the last character, and it stops saving at `size - 1` so there's always space for the `\0` (no buffer overflow).

## Task 3 - Terminal

`terminal_run` shows `myos> `, reads a line and runs it. The commands are in a table so adding a new one is just one line:

```c
struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static struct command commands[] = {
    { "help",  "show this list",               cmd_help },
    { "echo",  "echo [text] - print the text", cmd_echo },
    ...
};
```

To parse a line I skip spaces at the start, find the end of the first word and put a `\0` there, so the line turns into two strings: the command name and the args. Then I compare the name with every command in the table. There's no C library so I wrote my own `str_equal`.

Commands: `help`, `echo`, `clear`, `version`, `colour` (changes the text colour, one of the extension ideas) and `shutdown` (writes to port 0x604 which turns qemu off).

![terminal](screenshots/terminal.png)

Tests:

| typed | expected | got |
|---|---|---|
| `help` | list of commands | ✔ |
| `echo hello world` | hello world | ✔ |
| `version` | the version | ✔ |
| `colour red` then `echo hi` | hi in red | ✔ |
| `abc` | unknown command: abc | ✔ |
| `hellp`, 2 backspaces, `lo` | unknown command: hello (so backspace really removed the chars from the buffer too) | ✔ |
| empty line (just enter) | nothing, new prompt | ✔ |
| backspace 6 times on `888` | 888 deleted but the prompt stays | ✔ |
| `clear` | screen cleared, prompt at the top | ✔ |
| `shutdown` | qemu closes | ✔ qemu closed and I was back at the csctcloud prompt |

The screen also scrolled up properly when the commands got to the bottom (in the screenshot the title has scrolled off the top).

One thing that happened by accident: once I typed `dshutdown` and it said "unknown command: dshutdown", which is right, it only matches the exact name.

![clear](screenshots/terminal_clear.png)

---

## References

- Helin, E. and Renberg, A. (2015) *The little book about OS development*. Available from Blackboard. (chapters 2, 3, 4 and 6)
- OSDev Wiki, *8259 PIC*, https://wiki.osdev.org/8259_PIC (for pic_remap).
- OSDev Wiki, *Interrupt Descriptor Table*, https://wiki.osdev.org/Interrupt_Descriptor_Table
- OSDev Wiki, *Text Mode Cursor*, https://wiki.osdev.org/Text_Mode_Cursor
- QEMU documentation, https://www.qemu.org/docs/master/ (for the shutdown port and curses mode).

## Who I worked with / AI

I didn't work with anyone else. I used Claude (AI) to help me understand the book chapters (multiboot, the stack, the PIC and the IDT) and to help write and debug the code. I built it and tested it myself on csctcloud.

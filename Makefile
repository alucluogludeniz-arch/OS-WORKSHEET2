OBJECTS = source/loader.o \
          source/kmain.o \
          source/terminal.o \
          drivers/io.o \
          drivers/frame_buffer.o \
          drivers/hardware_interrupt_enabler.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/interrupts.o \
          drivers/keyboard.o \
          drivers/pic.o \
          drivers/input.o

CC = gcc
CFLAGS = -Idrivers -Isource -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -fno-pie -ffreestanding -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
LDFLAGS = -T ./source/link.ld -melf_i386 -z noexecstack
AS = nasm
ASFLAGS = -f elf

# change the port if someone else on csctcloud is using it: make run-curses PORT=45999
PORT = 45454

all: os.iso

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

# grub needs this file, it is on csctcloud in /opt/os
iso/boot/grub/stage2_eltorito:
	cp /opt/os/stage2_eltorito iso/boot/grub/stage2_eltorito

# copy the kernel into the grub folders and make the bootable iso
os.iso: kernel.elf iso/boot/grub/stage2_eltorito iso/boot/grub/menu.lst
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R \
		-b boot/grub/stage2_eltorito \
		-no-emul-boot \
		-boot-load-size 4 \
		-A os \
		-input-charset utf8 \
		-quiet \
		-boot-info-table \
		-o os.iso \
		iso

# part 1 task 1 - no screen, cpu log goes in logQ.txt (quit with ctrl-a then x)
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# with the screen (curses). to quit: in another terminal  telnet localhost 45454  then  quit
run-curses: os.iso
	qemu-system-i386 -display curses -monitor telnet::$(PORT),server,nowait \
		-boot d -cdrom os.iso -m 32 -no-reboot

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run run-curses clean

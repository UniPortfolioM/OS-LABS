OBJECTS = source/loader.o \
          source/kmain.o \
          drivers/framebuffer.o \
          drivers/io.o \
          drivers/pic.o \
          drivers/interrupts.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/hardware_interrupt_enabler.o \
          drivers/keyboard.o \
          drivers/input.o \
          drivers/terminal.o

CC = gcc
AS = nasm
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -fno-pic -fno-pie \
         -Wall -Wextra -Werror -Idrivers -c
ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386

all: os.iso

source/kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o source/kernel.elf

iso/boot/kernel.elf: source/kernel.elf
	cp $< $@

os.iso: iso/boot/kernel.elf iso/boot/grub/menu.lst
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

run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32

# Use your own port number here if 45454 is taken on the shared server.
# NOTE: no "-serial mon:stdio" here. In curses mode it steals the terminal's
# keystrokes, so typing never reaches the OS. The telnet monitor is only for "quit".
run-curses: os.iso
	qemu-system-i386 -display curses \
		-monitor telnet::45454,server,nowait \
		-boot d -cdrom os.iso -m 32

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f $(OBJECTS) source/kernel.elf iso/boot/kernel.elf os.iso logQ.txt

.PHONY: all run run-curses clean

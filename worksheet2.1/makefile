AS          = nasm
ASFLAGS     = -f elf
CC = gcc
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c -fno-pic -fno-pie -Idrivers
LD          = ld
LDFLAGS     = -T source/link.ld -m elf_i386

OBJECTS  = source/loader.o source/kmain.o drivers/framebuffer.o drivers/io.o
KERNEL_ELF  = source/kernel.elf
ISO_IMAGE   = os.iso
LOG_FILE    = logQ.txt

.PHONY: all clean run

all: $(ISO_IMAGE)

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL_ELF): $(OBJECTS)
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

iso/boot/kernel.elf: $(KERNEL_ELF)
	mkdir -p iso/boot/grub
	cp $< $@

$(ISO_IMAGE): iso/boot/kernel.elf iso/boot/grub/menu.lst
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot \
	    -boot-load-size 4 -A os -input-charset utf8 -quiet \
	    -boot-info-table -o $@ iso

run: $(ISO_IMAGE)
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait -serial mon:stdio -boot d -cdrom os.iso -m 32

clean:
	rm -rf $(OBJECTS) $(KERNEL_ELF) $(ISO_IMAGE) $(LOG_FILE) iso/boot/kernel.elf
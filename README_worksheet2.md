# UFCFWK-15-2 Worksheet 2: Tiny OS (Parts 1 and 2)

**Name:** Matt

## Declarations

- **Use of AI:** I used Claude and Gemini to help review/debug code, and draft this README.
- **References:** The Little Book About OS Development (chapters 1 to 4); PC Assembly Language (Carter).

## Repository layout

```
.
├── README.md
├── Makefile
├── .gitignore
├── source/        loader.asm  kmain.c  link.ld
├── drivers/       framebuffer.c/.h  io.asm/.h  pic.c/.h  types.h
│                  interrupts.c/.h  interrupt_asm.asm  interrupt_handlers.asm
│                  hardware_interrupt_enabler.asm/.h  keyboard.c/.h
│                  input.c/.h  terminal.c/.h
└── iso/boot/grub/ menu.lst  stage2_eltorito
```

![Repository layout](screenshots/35.png)

---

---

# Part 1: Booting a kernel, calling C, and the framebuffer

## Task 1: Booting the kernel

GRUB Legacy loads the kernel from an ISO image. It looks for a **multiboot header** (a magic number, flags and a checksum that add up to zero), loads the ELF file at 1 MB, and jumps to `loader`.

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM
```

The linker script puts the kernel at 1 MB and sets the entry point:

```
ENTRY(loader)
SECTIONS {
    . = 0x00100000;
    ...
}
```

`menu.lst` tells GRUB which kernel to load, with no timeout:

```
default=0
timeout=0
title os
kernel /boot/kernel.elf
```

![menu.lst](screenshots/36.png)

![Linker script](screenshots/37.png)

**How it works**
- The kernel is loaded at 1 MB because the memory below that is used by the BIOS, GRUB and memory-mapped hardware.
- GRUB checks the magic number to make sure it is jumping into an OS and not random code. The checksum is chosen so that magic + flags + checksum = 0.
- The linker script (`link.ld`) makes `ld` produce an ELF with each section at the right address, and `ENTRY(loader)` makes `loader` the first instruction run.

**Build:** `make` assembles and compiles each file, links `kernel.elf`, copies it into the ISO tree, and runs `genisoimage` to make `os.iso`.

![make clean && make](screenshots/17.png)

![os.iso created](screenshots/18.png)

The makefile has a `run` target that boots the ISO with `qemu-system-i386 -nographic ...` (Task 1), and a `run-curses` target for the framebuffer (Task 3).

### Proof that the first kernel booted

My first kernel only did `mov eax, 0xCAFEBABE` and looped forever:

```nasm
loader:
    mov eax, 0xCAFEBABE
.loop:
    jmp .loop
```

![First loader (the CAFEBABE version, not my final loader)](screenshots/19.png)

GRUB loading it. It found the multiboot header and the ELF entry point (`entry=0x10000c`), then handed control to the kernel:

![GRUB boots the kernel](screenshots/20.png)

I ran it in QEMU with CPU logging and searched the log. The worksheet's command uses `-nographic` and Ctrl-C. I used `-display none` with `-dfilter` instead, which logs only the kernel's address range, because the BIOS and GRUB output otherwise fills the log before the kernel starts:

```
timeout 20 qemu-system-i386 -display none -boot d -cdrom os.iso -m 32 \
    -d cpu -dfilter 0x100000..0x1fffff -D logQ.txt
grep -i -A2 "EAX=cafebabe" logQ.txt | head -4
```

![CAFEBABE in the log](screenshots/41.png)

The log shows `EAX=cafebabe` with `EIP=00100011`. The `mov` is at `0x1000c` and is 5 bytes long, so `0x100011` is the `jmp` straight after it. The CPU ran my code. (The log grows very fast while the kernel spins, so `logQ.txt` is in `.gitignore`.)

---

## Task 2: Calling C from assembly

C needs a stack, and there is none to rely on at boot. The loader reserves 4096 bytes in `.bss`, points `esp` at the **end** of that block (the stack grows downwards), then calls `kmain`:

```nasm
section .bss
kernel_stack:
    resb KERNEL_STACK_SIZE

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
    call kmain
.loop:
    jmp .loop
```

![Loader stack setup](screenshots/22.png)

The C functions:

```c
int sum_of_three(int arg1, int arg2, int arg3) { return arg1 + arg2 + arg3; }
int max(int a, int b) { if (a > b) return a; return b; }
int min(int a, int b) { if (a < b) return a; return b; }
```

![kmain.c functions](screenshots/32.png)

`max` and `min` use a comparison and a branch, so the result still comes back in `eax` whichever path runs.

### How the call works (cdecl)

The compiler's output for `sum_of_three(1, 2, 3)` (`objdump -d -M intel`):

```
10005a:  push 0x3
10005c:  push 0x2
10005e:  push 0x1
100060:  call 100018 <sum_of_three>
100065:  add  esp,0xc
```

- Arguments are pushed **right to left**, so argument 1 ends up closest to the return address.
- `call` pushes the return address (`0x100065`, the instruction after the call). The callee finds its arguments at `[ebp+8]`, `[ebp+0xc]` and `[ebp+0x10]` after its `push ebp / mov ebp, esp`.
- The result is returned in **`eax`**.
- The **caller** cleans up with `add esp, 0xc` (3 arguments x 4 bytes).

Stack inside `sum_of_three` after `push ebp / mov ebp, esp` (higher addresses at the top):

```
[ebp+0x10]  arg3 = 3
[ebp+0x0c]  arg2 = 2
[ebp+0x08]  arg1 = 1
[ebp+0x04]  return address (0x100065)
[ebp+0x00]  saved ebp
```

### Testing the functions

I called each function from `kmain` with known inputs and printed the results on the screen:

![Results of sum_of_three, max and min](screenshots/33.png)

| Function | Inputs | Expected | Printed on screen | Return address in the CPU log |
|---|---|---|---|---|
| `sum_of_three` | 1, 2, 3 | 6 | `sum = 6` | `EIP=00100065` |
| `max` | 9, 7 | 9 | `max = 9` | `EIP=00100074` |
| `min` | 3, 5 | 3 | `min = 3` | `EIP=00100083` |

The CPU log shows execution resuming at each address straight after its `call`, which is the return address the call pushed.

### Makefile

The C files are compiled for a kernel with these flags:

```make
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c \
         -fno-pic -fno-pie -Idrivers
```

- `-m32` builds 32-bit code; `-nostdlib -nostdinc -nostartfiles -nodefaultlibs` mean no C library or start-up code; `-fno-builtin` stops GCC replacing code with library calls; `-fno-stack-protector` removes stack canaries (which need libc); `-fno-pic -fno-pie` produces fixed-address code; `-Idrivers` lets files `#include "framebuffer.h"`.
- Two pattern rules, `%.o: %.c` and `%.o: %.asm`, build every object, so adding a file only means adding it to `OBJECTS`.

---

## Task 3: Framebuffer driver

The screen is **memory-mapped**: writing to `0x000B8000` and above changes what appears. It is an 80 x 25 grid of 2-byte cells. The low byte is the ASCII character and the high byte holds the colours (background in the top 4 bits, foreground in the bottom 4), so a white `A` on black is the 16-bit value `0x0F41`. (x86 is little-endian, so it is stored as the bytes `41 0F`, which is why the worksheet writes `0x410F`.)

```c
void fb_write(unsigned short x, unsigned short y, char c,
              unsigned char fg, unsigned char bg)
{
    volatile unsigned short *fb = (volatile unsigned short *) FB_ADDRESS;
    unsigned short index = y * FB_COL + x;
    unsigned char colour = (bg << 4) | (fg & 0x0f);
    fb[index] = (colour << 8) | (unsigned char) c;
}
```

- `volatile` stops the compiler removing the writes, because it cannot see that they change the screen.
- `unsigned short *` means `fb[index]` steps 2 bytes at a time, so I do not multiply by 2.

The **cursor** is different. It is controlled through **I/O ports**, not memory. I write the position (`y * 80 + x`) as two bytes through port `0x3D4` (command) and `0x3D5` (data):

```c
void fb_move(unsigned short x, unsigned short y)
{
    unsigned short pos = y * FB_COL + x;
    outb(FB_COM_PORT, FB_HIGH_BYTE_COM);   /* 14 */
    outb(FB_DATA_PORT, (pos >> 8) & 0x00FF);
    outb(FB_COM_PORT, FB_LOW_BYTE_COM);    /* 15 */
    outb(FB_DATA_PORT, pos & 0x00FF);
}
```

C cannot emit the `out` instruction, so `outb` is written in assembly. By cdecl the port is at `[esp+4]` and the data at `[esp+8]` (`[esp]` holds the return address):

```nasm
outb:
    mov al, [esp + 8]
    mov dx, [esp + 4]
    out dx, al
    ret
```

The rest of the API: `fb_colour_set`, `fb_putc` (handles `\n`, wraps at column 80, scrolls when the cursor passes row 25), `fb_print`, `fb_clear`, `fb_print_dec` and `fb_print_hex`. Decimal printing takes `% 10` for each digit, which gives them in reverse, so the digits go into a buffer and are printed backwards.

**How it works:** the cell index is `y * 80 + x`, and there is no `* 2` because `fb` is a pointer to 16-bit values, so `fb[index]` already steps 2 bytes. The cursor needs I/O ports because it is not part of the memory-mapped screen. `outb` reads `[esp+4]` and `[esp+8]` because under cdecl the return address is at `[esp]`, then the arguments follow in order.

**Test kernel output:** colours, zero, a negative number, hex, and an `X` with the cursor moved next to it:

![Framebuffer test](screenshots/34.png)

**Scrolling:** 30 lines are more than the 25 rows, so the screen scrolls:

![Scroll test](screenshots/28.png)

The loop that produced it:

![Scroll test code](screenshots/29.png)

**Running it:**

```
make run-curses        # QEMU in the terminal
telnet localhost 45454 # in a second terminal, then type "quit"
```

---

## Part 1 testing and reflection

- **Tested:** the three C functions (on screen and in the CPU log); the framebuffer (colour, cursor, wrap, scroll, zero, negative and hex numbers); the original CAFEBABE loader in the log.
- **Problems I found and fixed:**
  - `min` returned the larger value until I swapped the returns.
  - `section .text:` had a stray colon copied from the worksheet. I changed it to `section .text`.
  - The link failed with `undefined reference to 'outb'` until I added `drivers/io.o` to `OBJECTS`.
  - The log did not contain my kernel until I ran QEMU longer and filtered the address range.
- **Limitations:** no cursor wrapping edge cases beyond the ones tested, and the stack is a fixed 4 KB.
- **What I learned:** how a machine boots from nothing, why C needs a stack set up first, how cdecl passes arguments and returns values, and the difference between memory-mapped I/O and I/O ports.

---

# Part 2: Interrupts, keyboard input and a terminal

This part builds on the kernel, loader and framebuffer driver from Part 1.

## I/O library: `inb`

Part 1 only had `outb`. Reading the keyboard needs `inb`, which reads a byte from an I/O port. Like `outb`, C cannot do this itself, so it is written in assembly. By cdecl the port is at `[esp+4]`, the `in` instruction needs it in `dx`, and the byte read comes back in `al`, which is the low byte of `eax`, the return register:

```nasm
inb:
    mov dx, [esp + 4]
    in  al, dx
    ret
```

## Interrupts and the PIC

When a key is pressed, the keyboard raises **IRQ1** on the Programmable Interrupt Controller (PIC). The PIC tells the CPU, which looks up a handler in the **Interrupt Descriptor Table (IDT)**.

**Remapping the PIC.** By default the PIC sends IRQs 0 to 7 as interrupts 8 to 15, which collide with CPU exceptions (0 to 31). `pic_remap` moves them to 32 and above by sending a fixed sequence of setup words (ICW1 to ICW4) to both PICs, saving and restoring the masks around it. So the keyboard (IRQ1) arrives as interrupt **33**.

**The IDT.** It has 256 entries of 8 bytes. Each entry splits the handler address into a low and a high half, with the code segment selector `0x08` and the type byte `0x8E` (present, privilege 0, 32-bit interrupt gate). `lidt` takes the table's **limit**, which is the size minus one:

```c
idt.address = (u32int) &idt_descriptors;
idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
load_idt((u32int) &idt);
```

**The assembly handler.** It pushes a dummy error code and the interrupt number, saves the registers, calls the C handler, restores the registers, drops the two pushed values and returns with `iret`:

```nasm
common_interrupt_handler:
    push eax ... push edi        ; save registers
    call interrupt_handler       ; the C code
    pop edi ... pop eax          ; restore registers
    add esp, 8                   ; drop interrupt number + error code
    iret
```

`iret` differs from `ret` because it also pops the code segment and the flags, so the interrupted code resumes exactly as it was.

**Acknowledging.** After handling an interrupt, `pic_acknowledge` writes `0x20` to the PIC. Without it the PIC will not deliver another interrupt from that line.

**How it works:** the PIC is remapped so hardware interrupts do not overlap the CPU's own exceptions. An IDT entry holds the handler's address (split in two), the code segment selector and the type and attribute byte. The handler saves the registers because the interrupted code does not know it was interrupted, so they must be exactly as it left them.

### A bug I found: the timer interrupt

My first boot with interrupts enabled reset the machine. QEMU's interrupt log (`-d int`) showed interrupt `0x20` arriving straight after `sti`. That is **IRQ0, the timer**. I had no IDT entry for it, so the CPU raised a general protection fault, then a double fault, then a triple fault, which resets the machine. The worksheet's line only *unmasks* the keyboard and leaves the timer alone. I fixed it by masking every IRQ except the keyboard:

```c
outb(PIC_1_DATA, 0xFD);   /* 1111 1101: only IRQ1 enabled */
outb(PIC_2_DATA, 0xFF);   /* mask the whole slave PIC */
```

## Task 1: Display keyboard input

The handler reads the status port `0x64` (bit 0 means a byte is waiting) and the scan code from `0x60`. A scan code with bit 7 set is a key **release**, which I ignore. The rest are converted to ASCII with a table.

```c
if (!(input & 0x80) && input <= KEYBOARD_MAX_ASCII) {
    ascii = keyboard_scan_code_to_ascii(input);
    if (ascii != 0) {
        input_put((char) ascii);
    }
}
```

The table has no Shift handling, so only lowercase letters and unshifted symbols work.

Typed characters appear on screen, Backspace deletes the last character, Enter moves to a new line, and `clear` clears the screen. These are shown in the terminal session below.

## Task 2: Input buffer API (`getc` and `readline`)

The interrupt handler puts characters into a **circular buffer** of 256 bytes. It moves `head` (writes) while `getc` moves `tail` (reads). One slot is left empty so that `head == tail` means empty and `(head + 1) % 256 == tail` means full. If the buffer is full, the new character is dropped. The indices are `volatile` because the interrupt handler changes them behind the compiler's back.

```c
char getc(void)
{
    for (;;) {
        disable_hardware_interrupts();          /* cli */
        if (head != tail) {
            c = input_buffer[tail];
            tail = (tail + 1) % INPUT_BUFFER_SIZE;
            enable_hardware_interrupts();
            return c;
        }
        __asm__ volatile ("sti; hlt");          /* wait for the next interrupt */
    }
}
```

`sti` only takes effect after the next instruction, so `sti; hlt` cannot miss an interrupt that arrives between the empty check and the halt. The CPU sleeps instead of spinning.

`readline(buf, size)` calls `getc` in a loop. Enter ends the line, Backspace only deletes if characters have been typed (so it can never delete the prompt), and characters beyond `size - 1` are ignored so there is always room for the `'\0'`. `readline` also does the echoing, so the interrupt handler only fills the buffer.

## Task 3: Terminal

`terminal_run` loops: print the prompt `myos> `, `readline`, then run the line. Parsing is done in place: skip leading spaces, find the end of the first word and overwrite the space with `'\0'`, skip more spaces, and treat the rest as the arguments.

```c
struct command {
    const char *name;
    void (*function)(char *args);
};

static const struct command commands[] = {
    { "echo",    cmd_echo    },
    { "clear",   cmd_clear   },
    { "version", cmd_version },
    { "help",    cmd_help    },
};
```

The lookup loops over the table with my own `str_equal` (there is no C library). An empty line does nothing, and an unknown command prints `unknown command: <name>`.

**A session** (`help`, `echo hello world`, `version`, and an unknown command):

![Terminal session](screenshots/30.png)

**Clear:**

![After clear](screenshots/31.png)

Typed characters appear after the prompt (first screenshot above). Backspace and Enter are handled in `readline`.

## Running it

```
make run-curses        # QEMU in the terminal: type here
telnet localhost 45454 # in a second terminal, then type "quit"
```

The keyboard input goes to the terminal running QEMU. The telnet session is only the QEMU monitor, used to quit. I left `-serial mon:stdio` out of the curses command because it intercepts the terminal's keystrokes.

---

## Part 2 testing and reflection

- **Tested:** typing, Backspace and Enter; each terminal command (`echo`, `clear`, `version`, `help`); an unknown command; an empty line.
- **Problems I found and fixed:**
  - The worksheet's `pic_remap` was missing setup words, so I completed the ICW sequence.
  - The IDT size must be the table size minus one, so I corrected it.
  - The timer interrupt reset the machine until I masked every IRQ except the keyboard.
  - The worksheet's telnet port `75454` is not a valid port (the maximum is 65535), so I used `45454`.
- **Limitations:**
  - No Shift or Caps Lock, so lowercase only.
  - It relies on GRUB's descriptor table (`0x08`) instead of setting up its own.
  - The input buffer drops characters when full.
  - Only the keyboard interrupt has a handler; every other IRQ is masked.
- **What I would add:** command history with the arrow keys, tab completion, and my own GDT.
- **What I learned:** how hardware interrupts reach the CPU through the PIC and the IDT, why a handler must acknowledge the PIC and return with `iret`, and how a circular buffer lets an interrupt handler and normal code share input safely.

# UFCFWK-15-2 Worksheet 1: An Echo of Assembler

**Name:** Matt
**Module:** UFCFWK-15-2 Operating Systems / Advanced Systems Programming

## Declarations

- **Use of AI:** I used Claude and Gemini to help review/debug code, and draft this README.
- **References:**
  - Carter, P. *PC Assembly Language* (course book), sections 2.2 and 2.3.
  - Week 8 lecture slides, introduction to assembler.

## Repository layout

```
repo-name/
├── README.md
├── Makefile
├── asm_io.asm
├── asm_io.inc
├── driver.c
├── task1.asm
├── task1_2.asm
├── task2_1.asm
├── task2_2.asm
└── task2_3.asm
```

![Source files in src/](screenshots/2.png)


---

## Task 1: First assembler programs

### How a program is built

Each `.asm` file is assembled to a 32-bit object file, `driver.c` is compiled to an object file, and `gcc` links them with the I/O library:

```
nasm -f elf task1.asm -o task1.o
nasm -f elf asm_io.asm -o asm_io.o
gcc -m32 -c driver.c -o driver.o
gcc -m32 -no-pie driver.o task1.o asm_io.o -o task1
```

![Building task1](screenshots/3.png)

- `-f elf` produces a 32-bit ELF object.
- `-m32` is needed because the server is 64-bit but the programs are 32-bit.
- `-no-pie` links the program at a fixed address, because the assembly objects are not position independent.
- The linker warning about an executable stack comes from the supplied `asm_io.o`. It is harmless.
- `driver.c` contains `main`, which calls `asm_main`. The assembly program has no C start-up code of its own, so C provides it.

### Program 1: adding two integers (slide 18)

```nasm
segment .data
    integer1 dd 15
    integer2 dd 6

segment .bss
    result resd 1

asm_main:
    enter 0, 0
    pusha

    mov eax, [integer1]
    add eax, [integer2]
    mov [result], eax
    call print_int
    call print_nl

    popa
    mov eax, 0
    leave
    ret
```

![Running task1](screenshots/4.png)

The program prints `21` (15 + 6).

**How it works** [EDIT in your own words]
- `.data` holds the two initialised values (`dd` is a 4-byte "define double word"). `.bss` reserves uninitialised space for the result (`resd 1`).
- `enter 0, 0` builds a stack frame (it is `push ebp; mov ebp, esp`) and `leave` undoes it (`mov esp, ebp; pop ebp`).
- `pusha` / `popa` save and restore all the general registers, so the C caller's values are untouched.
- `mov eax, [integer1]` loads the value stored at that address (the square brackets mean "the contents of"). `add` adds the second, and `print_int` prints whatever is in `eax`.
- `mov eax, 0` before returning, because `asm_main` is called from C and `eax` holds its return value.

### Program 2 (`task1_2.asm`)

This program sums the numbers 1 to 100 stored in an array. It is the same program as Task 2.2, so its explanation is in that section.

```
nasm -f elf task1_2.asm -o task1_2.o
gcc -m32 -no-pie driver.o task1_2.o asm_io.o -o task1_2
./task1_2
```

![Building and running task1_2](screenshots/15.png)

[EDIT: say in your own words how this relates to the second program in the lecture material. If slide 22 shows a different program, write that one into `task1_2.asm` instead and update this section.]

---

## Task 2: Loops and conditionals

### 2.1 Name and welcome message (`task2_1.asm`)

The program asks for a name and a number. If the number is greater than 50 and less than 100, it prints a welcome message that many times. Otherwise it prints an error message.

```nasm
call read_int
mov [count], eax
cmp eax, 50
jle invalid_input        ; 50 or less -> error
cmp eax, 100
jge invalid_input        ; 100 or more -> error
mov ecx, [count]

print_loop:
    push ecx
    ...                  ; print "Hello, <name>"
    pop ecx
    loop print_loop
```

**Valid input.** Building and running with the number 52:

![2.1 with 52](screenshots/5.png)

The upper end of the range, 99:

![2.1 with 99](screenshots/6.png)

[RETAKE both: also show the number of greetings, e.g. `printf 'Matt\n52\n' | ./task2_1 | grep -c Hello` printing `52`, and the same for 99.]

**Invalid input.** A negative number, then 100, 50 and 10 are all rejected with an error message:

![2.1 invalid inputs](screenshots/7.png)

| Input | Result |
|---|---|
| `52` | `Hello, Matt` printed 52 times |
| `99` | printed 99 times |
| `-5` | error |
| `100` | error |
| `50` | error |
| `10` | error |

**How it works** [EDIT]
- The name is read one character at a time with `read_char` until a newline (ASCII 10), and stored in `name_buf` with a terminating `0`.
- `cmp` sets the CPU flags and `jle` / `jge` jump depending on them. The number must be strictly between 50 and 100, which is why both bounds are rejected.
- `loop` decrements `ecx` and jumps while it is not zero, so `ecx` holds the repeat count. I push and pop `ecx` around the printing, because the print routines call into C, which is allowed to change it.

### 2.2 Array of 100 elements (`task2_2.asm`)

```nasm
segment .bss
    array resd 100

init_loop:
    mov eax, ecx
    add eax, 1
    mov [array + ecx * 4], eax    ; array[i] = i + 1
    inc ecx
    cmp ecx, 100
    jl init_loop
```

A second loop adds `[array + ecx * 4]` into `ebx`.

![2.2 build and run](screenshots/8.png)

The sum printed is `5050`.

**How it works** [EDIT]
- `resd 100` reserves 100 four-byte slots (400 bytes).
- `[array + ecx * 4]` is the base address plus the index times 4, because each element is 4 bytes.
- The sum of 1 to 100 is 100 x 101 / 2 = 5050, which matches the output.

### 2.3 Sum of a chosen range (`task2_3.asm`)

The array is filled the same way (element `i` holds `i + 1`). The user enters a start and an end **index** (0 to 99). The program validates both and sums that part of the array.

```nasm
cmp eax, 0
jl invalid_range          ; start < 0
cmp eax, 100
jge invalid_range         ; start >= 100
cmp ebx, 0
jl invalid_range          ; end < 0
cmp ebx, 100
jge invalid_range         ; end >= 100
cmp eax, ebx
jg invalid_range          ; start > end

sum_loop:
    add edx, [array + ecx * 4]
    cmp ecx, ebx
    je result             ; stop after adding the last element
    inc ecx
    jmp sum_loop
```

**Valid range.** Start 10, end 20 gives 176:

![2.3 valid range](screenshots/9.png)

**Invalid ranges.** An end of -1 and a start of -5 are rejected:

![2.3 invalid ranges](screenshots/10.png)

[RETAKE: the second case is cut off, so make sure both error messages are fully visible.]

| Start | End | Result | Why |
|---|---|---|---|
| 10 | 20 | `176` | indexes 10 to 20 hold the values 11 to 21 |
| 10 | -1 | error | end below 0 |
| -5 | 10 | error | start below 0 |
| [EDIT: more cases, e.g. 20 / 10, 5 / 100, 0 / 99, 5 / 5] | | | |

**How it works** [EDIT]
- The range is in **indexes**, not values. Because element `i` holds `i + 1`, indexes 10 to 20 sum the values 11 to 21, which is 176.
- `jl`, `jge` and `jg` are signed comparisons, so a negative number is caught by `jl`.
- The loop compares `ecx` with `ebx` after adding, so the end index is included.

---

## Task 3: Makefile

The makefile has one rule per object file and per program, and an `all` rule listed first, so plain `make` builds everything:

```make
all: task1 task2_1 task2_2 task2_3

task1: driver.o task1.o asm_io.o
	gcc -m32 -no-pie driver.o task1.o asm_io.o -o task1

task1.o: task1.asm
	nasm -f elf task1.asm -o task1.o

clean:
	rm -f *.o task1 task2_1 task2_2 task2_3
```

**`make clean`** removes the objects and executables. The listing before and after:

![make clean](screenshots/11.png)

**`make` from clean** builds every target:

![make](screenshots/12.png)

**Running `make` again** with nothing changed:

![make again](screenshots/13.png)

**Only changed files are rebuilt.** After `touch task1.asm`, only `task1` is rebuilt:

[TODO: screenshot of `touch task1.asm` then `make`, saved as `screenshots/14.png`, then add `![touch and make](screenshots/14.png)` here.]

**How it works** [EDIT]
- A rule is `target: prerequisites` followed by a tab-indented recipe. make compares file timestamps and only reruns a recipe if a prerequisite is newer than the target.
- `all` is first, so it is the default goal. It lists all four programs as prerequisites.
- `clean` deletes the generated files so I can rebuild from scratch.

---

## Task 4: Documentation

This README documents the worksheet. The full source is in the repo, and only short snippets appear above.



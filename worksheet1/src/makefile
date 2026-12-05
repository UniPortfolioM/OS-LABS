all: task1 task2_1 task2_2 task2_3

task1: driver.o task1.o  asm_io.o
	gcc -m32 -no-pie driver.o task1.o asm_io.o -o task1

task1.o: task1.asm
	nasm -f elf task1.asm -o task1.o

task2_1: driver.o task2_1.o asm_io.o
	gcc -m32 -no-pie driver.o task2_1.o asm_io.o -o task2_1

task2_1.o: task2_1.asm
	nasm -f elf task2_1.asm -o task2_1.o

task2_2: driver.o task2_2.o asm_io.o
	gcc -m32 -no-pie driver.o task2_2.o asm_io.o -o task2_2

task2_2.o: task2_2.asm
	nasm -f elf task2_2.asm -o task2_2.o

task2_3: driver.o task2_3.o asm_io.o
	gcc -m32 -no-pie driver.o task2_3.o asm_io.o -o task2_3

task2_3.o: task2_3.asm
	nasm -f elf task2_3.asm -o task2_3.o

asm_io.o: asm_io.asm
	nasm -f elf asm_io.asm -o asm_io.o

driver.o: driver.c
	gcc -m32 -c driver.c -o driver.o

clean:
	rm -f *.o task1 task2_1 task2_2 task2_3

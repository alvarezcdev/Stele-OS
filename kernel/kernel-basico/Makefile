CC      = gcc
LD      = ld
CFLAGS  = -m32 -ffreestanding -fno-stack-protector -fno-pic -fno-pie -O2 -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld

kernel.bin: kernel.o linker.ld
	$(LD) $(LDFLAGS) -o kernel.bin kernel.o

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c kernel.c -o kernel.o

run: kernel.bin
	qemu-system-i386 -kernel kernel.bin

clean:
	rm -f kernel.o kernel.bin

.PHONY: run clean

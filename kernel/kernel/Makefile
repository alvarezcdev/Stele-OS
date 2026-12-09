# Makefile - Kernel x86 de 32 bits (i386)
#
# Con un compilador cruzado (recomendado):  make CROSS=i686-elf-
# Con el gcc del sistema (x86_64 o i386):   make
#
# Dependencias: gcc/binutils, grub-pc-bin + xorriso (para la ISO), qemu-system-x86.

CROSS ?=
CC    := $(CROSS)gcc
LD    := $(CROSS)ld

CFLAGS  := -m32 -std=gnu11 -ffreestanding -O2 -Wall -Wextra -Werror \
           -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables \
           -mno-mmx -mno-sse -mno-sse2
ASFLAGS := -m32
LDFLAGS := -m elf_i386 -T linker.ld -nostdlib -z max-page-size=0x1000 -z noexecstack

OBJS := boot.o kernel.o
KERNEL := kernel.bin
ISO := kernel.iso

.PHONY: all check iso run run-iso clean

all: $(KERNEL)

$(KERNEL): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.s
	$(CC) $(ASFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Verifica que GRUB reconoce el binario como kernel Multiboot.
check: $(KERNEL)
	grub-file --is-x86-multiboot $(KERNEL) && echo "Multiboot OK"

iso: $(KERNEL) grub.cfg
	mkdir -p isodir/boot/grub
	cp $(KERNEL) isodir/boot/$(KERNEL)
	cp grub.cfg isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) isodir

# QEMU carga el kernel Multiboot directamente (sin GRUB).
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL)

# Arranque completo: GRUB desde la ISO.
run-iso: iso
	qemu-system-i386 -cdrom $(ISO)

clean:
	rm -rf $(OBJS) $(KERNEL) $(ISO) isodir

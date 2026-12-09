# Makefile - Kernel x86 de 32 bits (i386)
#
# Con un compilador cruzado (recomendado):  make CROSS=i686-elf-
# Con el gcc del sistema (x86_64 o i386):   make
#
# Dependencias: gcc/binutils, grub-pc-bin + xorriso (para la ISO), qemu-system-x86.

CROSS ?=
CC    := $(CROSS)gcc
LD    := $(CROSS)ld

EXTRA   ?=
CFLAGS  := -m32 -std=gnu11 -ffreestanding -O2 -Wall -Wextra -Werror -I. \
           -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables \
           -mno-mmx -mno-sse -mno-sse2 -MMD -MP $(EXTRA)
ASFLAGS := -m32
LDFLAGS := -m elf_i386 -T linker.ld -nostdlib -z max-page-size=0x1000 -z noexecstack

SRCS_S := $(wildcard *.s)
SRCS_C := $(wildcard *.c)
OBJS   := $(SRCS_S:.s=.o) $(SRCS_C:.c=.o)
KERNEL := kernel.bin
ISO := kernel.iso

.PHONY: all check iso run run-iso test debug clean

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

# Prueba automatica sin ventana: arranca en QEMU, guarda el registro serie y
# comprueba que el kernel llego al final (esto exige que las interrupciones
# y el reloj funcionen, porque la autoprueba espera 100 ms con hlt).
SERIAL_LOG := serial.log
test: $(KERNEL)
	@rm -f $(SERIAL_LOG)
	-timeout 8 qemu-system-i386 -kernel $(KERNEL) -display none -no-reboot \
	    -serial file:$(SERIAL_LOG)
	@cat $(SERIAL_LOG)
	@grep -q "Kernel listo" $(SERIAL_LOG) && echo "TEST OK" || { echo "TEST FALLO"; exit 1; }

# Espera un depurador en el puerto 1234:  gdb kernel.bin -ex "target remote :1234"
debug: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -s -S -serial stdio

# QEMU carga el kernel Multiboot directamente (sin GRUB).
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -serial stdio

# Arranque completo: GRUB desde la ISO.
run-iso: iso
	qemu-system-i386 -cdrom $(ISO)

clean:
	rm -rf $(OBJS) $(OBJS:.o=.d) $(KERNEL) $(ISO) isodir $(SERIAL_LOG)

-include $(OBJS:.o=.d)

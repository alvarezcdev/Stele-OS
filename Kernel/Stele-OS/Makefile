# Makefile - Stele-OS: kernel x86 de 32 bits (i386)
#
# Con un compilador cruzado (recomendado):  make CROSS=i686-elf-
# Con el gcc del sistema (x86_64 o i386):   make
#
# Todo lo generado va a build/ (make clean lo borra).
# Dependencias: gcc/binutils, grub-pc-bin + xorriso (para la ISO), qemu-system-x86.

CROSS ?=
CC    := $(CROSS)gcc
LD    := $(CROSS)ld

# Carpetas con codigo fuente. Cada una se agrega al camino de #include.
SRC_DIRS := arch/i386 kernel drivers
BUILD    := build

SRCS_S := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.s))
SRCS_C := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.c))
OBJS   := $(patsubst %.s,$(BUILD)/%.o,$(SRCS_S)) $(patsubst %.c,$(BUILD)/%.o,$(SRCS_C))

LINKER_SCRIPT := arch/i386/linker.ld
GRUB_CFG      := arch/i386/grub.cfg

EXTRA   ?=
CFLAGS  := -m32 -std=gnu11 -ffreestanding -O2 -Wall -Wextra -Werror \
           $(addprefix -I,$(SRC_DIRS)) \
           -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables \
           -mno-mmx -mno-sse -mno-sse2 -MMD -MP $(EXTRA)
ASFLAGS := -m32
LDFLAGS := -m elf_i386 -T $(LINKER_SCRIPT) -nostdlib -z max-page-size=0x1000 -z noexecstack

KERNEL     := $(BUILD)/kernel.bin
ISO        := $(BUILD)/kernel.iso
ISODIR     := $(BUILD)/isodir
SERIAL_LOG := $(BUILD)/serial.log

.PHONY: all check iso run run-iso test debug clean

all: $(KERNEL)

$(KERNEL): $(OBJS) $(LINKER_SCRIPT)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Verifica que GRUB reconoce el binario como kernel Multiboot.
check: $(KERNEL)
	grub-file --is-x86-multiboot $(KERNEL) && echo "Multiboot OK"

iso: $(KERNEL) $(GRUB_CFG)
	mkdir -p $(ISODIR)/boot/grub
	cp $(KERNEL) $(ISODIR)/boot/kernel.bin
	cp $(GRUB_CFG) $(ISODIR)/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(ISODIR)

# Prueba automatica sin ventana: arranca en QEMU, guarda el registro serie y
# comprueba que el kernel llego al final (esto exige que las interrupciones
# y el reloj funcionen, porque la autoprueba espera 100 ms con hlt).
test: $(KERNEL)
	@rm -f $(SERIAL_LOG)
	-timeout 8 qemu-system-i386 -kernel $(KERNEL) -display none -no-reboot \
	    -serial file:$(SERIAL_LOG)
	@cat $(SERIAL_LOG)
	@grep -q "Kernel listo" $(SERIAL_LOG) && echo "TEST OK" || { echo "TEST FALLO"; exit 1; }

# Espera un depurador en el puerto 1234:  gdb build/kernel.bin -ex "target remote :1234"
debug: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -s -S -serial stdio

# QEMU carga el kernel Multiboot directamente (sin GRUB).
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -serial stdio

# Arranque completo: GRUB desde la ISO.
run-iso: iso
	qemu-system-i386 -cdrom $(ISO)

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)

/*
 * linker.ld - Mapa de memoria del kernel (i386).
 *
 * El kernel se carga en 1 MiB (0x00100000): por debajo estan la BIOS, la
 * memoria de video (0xB8000) y otras zonas reservadas.
 */
OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(_start)

SECTIONS
{
    . = 1M;
    _kernel_inicio = .;

    /* La cabecera Multiboot va PRIMERO (debe estar en los primeros 8 KB). */
    .multiboot : ALIGN(4)
    {
        KEEP(*(.multiboot))
    }

    .text : ALIGN(4K)
    {
        *(.text .text.*)
    }

    .rodata : ALIGN(4K)
    {
        *(.rodata .rodata.*)
    }

    .data : ALIGN(4K)
    {
        *(.data .data.*)
    }

    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss .bss.*)
    }

    _kernel_fin = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.note .note.*)
    }
}

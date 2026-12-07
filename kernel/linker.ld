/*
 * linker.ld - Le dice al enlazador como ordenar el kernel en memoria.
 */

/* El programa empieza en la etiqueta _start (definida en kernel.c) */
ENTRY(_start)

SECTIONS
{
    /* El kernel se carga en 1 MB (1M). Por debajo de ahi hay memoria
       reservada para la BIOS y el video. */
    . = 1M;

    /* El encabezado Multiboot va PRIMERO para quedar en los primeros 8 KB. */
    .text : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    .rodata : ALIGN(4K)
    {
        *(.rodata)
    }

    .data : ALIGN(4K)
    {
        *(.data)
    }

    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
}

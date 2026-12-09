/*
 * boot.s - Punto de entrada del kernel para x86 de 32 bits (i386).
 *
 * Sintaxis AT&T (GNU as). Este archivo hace lo minimo que C no puede hacer:
 *   1. Declara la cabecera Multiboot (para que GRUB/QEMU reconozcan el kernel).
 *   2. Reserva la pila y deja el procesador en un estado conocido.
 *   3. Llama a kernel_main(magic, info) y, si regresa, detiene el CPU.
 *
 * Estado del procesador cuando el cargador salta a _start (Multiboot 1):
 *   - Modo protegido de 32 bits, paginacion desactivada, A20 habilitada.
 *   - Interrupciones desactivadas (IF = 0).
 *   - %eax = 0x2BADB002 (firma del cargador).
 *   - %ebx = direccion fisica de la estructura multiboot_info.
 *   - %esp es invalido: hay que configurar la pila nosotros.
 */

.set MB_MAGIC,    0x1BADB002
.set MB_FLAGS,    0x00000000
.set MB_CHECKSUM, -(MB_MAGIC + MB_FLAGS)   /* magic + flags + checksum = 0 */

/* La cabecera debe quedar en los primeros 8 KB del archivo, alineada a 4. */
.section .multiboot, "a"
.align 4
    .long MB_MAGIC
    .long MB_FLAGS
    .long MB_CHECKSUM

/* Pila de 16 KB. En x86 crece hacia abajo, por eso %esp apunta al final. */
.section .bss
.align 16
pila_base:
    .skip 16384
pila_tope:

.section .text
.global _start
.type _start, @function
_start:
    cli                         /* sin interrupciones: aun no hay IDT       */
    cld                         /* la ABI exige DF = 0 antes de llamar a C  */

    movl $pila_tope, %esp
    xorl %ebp, %ebp             /* fin de la cadena de marcos de pila       */

    /* ABI System V i386: %esp debe estar alineado a 16 bytes en el call. */
    andl $-16, %esp
    subl $8, %esp               /* relleno: 8 + 2 argumentos (8) = 16       */
    pushl %ebx                  /* 2do argumento: puntero multiboot_info    */
    pushl %eax                  /* 1er argumento: firma del cargador        */
    call kernel_main

    /* Si kernel_main regresa, detenemos el procesador para siempre. */
    cli
1:  hlt
    jmp 1b
.size _start, . - _start

/* Pila no ejecutable (evita la advertencia de ld en binutils recientes). */
.section .note.GNU-stack, "", @progbits

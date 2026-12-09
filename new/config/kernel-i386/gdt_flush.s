/*
 * gdt_flush.s - void gdt_cargar(const struct puntero_gdt *puntero)
 *
 * Carga la GDT y recarga todos los registros de segmento. %cs solo se puede
 * cambiar con un salto lejano (ljmp), por eso el salto a la etiqueta local.
 */
.section .text
.global gdt_cargar
.type gdt_cargar, @function
gdt_cargar:
    movl 4(%esp), %eax
    lgdt (%eax)

    movw $0x10, %ax             /* selector de datos del kernel */
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    ljmp $0x08, $1f             /* selector de codigo del kernel */
1:  ret
.size gdt_cargar, . - gdt_cargar

.section .note.GNU-stack, "", @progbits

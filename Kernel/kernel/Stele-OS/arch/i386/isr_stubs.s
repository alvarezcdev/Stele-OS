/*
 * isr_stubs.s - Puntos de entrada de las interrupciones (vectores 0..47).
 *
 * Cada stub deja la pila con el mismo formato (numero de vector + codigo de
 * error) y salta a isr_comun, que guarda el estado, llama a C y regresa con iret.
 * Algunas excepciones (8, 10-14, 17, 21, 29, 30) ya empujan un codigo de error
 * por hardware; para las demas empujamos un 0 y asi la estructura es uniforme.
 *
 * isr_tabla recoge la direccion de cada stub; idt.c la usa para llenar la IDT.
 */

.section .rodata.isr_tabla, "a"
.global isr_tabla
isr_tabla:

.macro ISR_SIN_ERROR n
.section .text
isr\n:
    pushl $0
    pushl $\n
    jmp isr_comun
.pushsection .rodata.isr_tabla, "a"
    .long isr\n
.popsection
.endm

.macro ISR_CON_ERROR n
.section .text
isr\n:
    pushl $\n
    jmp isr_comun
.pushsection .rodata.isr_tabla, "a"
    .long isr\n
.popsection
.endm

.section .text
ISR_SIN_ERROR 0
ISR_SIN_ERROR 1
ISR_SIN_ERROR 2
ISR_SIN_ERROR 3
ISR_SIN_ERROR 4
ISR_SIN_ERROR 5
ISR_SIN_ERROR 6
ISR_SIN_ERROR 7
ISR_CON_ERROR 8
ISR_SIN_ERROR 9
ISR_CON_ERROR 10
ISR_CON_ERROR 11
ISR_CON_ERROR 12
ISR_CON_ERROR 13
ISR_CON_ERROR 14
ISR_SIN_ERROR 15
ISR_SIN_ERROR 16
ISR_CON_ERROR 17
ISR_SIN_ERROR 18
ISR_SIN_ERROR 19
ISR_SIN_ERROR 20
ISR_CON_ERROR 21
ISR_SIN_ERROR 22
ISR_SIN_ERROR 23
ISR_SIN_ERROR 24
ISR_SIN_ERROR 25
ISR_SIN_ERROR 26
ISR_SIN_ERROR 27
ISR_SIN_ERROR 28
ISR_CON_ERROR 29
ISR_CON_ERROR 30
ISR_SIN_ERROR 31
ISR_SIN_ERROR 32
ISR_SIN_ERROR 33
ISR_SIN_ERROR 34
ISR_SIN_ERROR 35
ISR_SIN_ERROR 36
ISR_SIN_ERROR 37
ISR_SIN_ERROR 38
ISR_SIN_ERROR 39
ISR_SIN_ERROR 40
ISR_SIN_ERROR 41
ISR_SIN_ERROR 42
ISR_SIN_ERROR 43
ISR_SIN_ERROR 44
ISR_SIN_ERROR 45
ISR_SIN_ERROR 46
ISR_SIN_ERROR 47

.section .text
.extern manejador_interrupcion

isr_comun:
    pushal                      /* eax, ecx, edx, ebx, esp, ebp, esi, edi */
    pushl %ds
    pushl %es
    pushl %fs
    pushl %gs

    movw $0x10, %ax             /* segmentos de datos del kernel */
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    cld                         /* la ABI exige DF = 0 */

    movl %esp, %ebx             /* %ebx (preservado por C) guarda el marco */
    andl $-16, %esp             /* pila alineada a 16 bytes en el call */
    subl $12, %esp
    pushl %ebx                  /* argumento: struct marco_interrupcion * */
    call manejador_interrupcion
    movl %ebx, %esp

    popl %gs
    popl %fs
    popl %es
    popl %ds
    popal
    addl $8, %esp               /* descarta numero de vector y codigo de error */
    iret

.section .note.GNU-stack, "", @progbits

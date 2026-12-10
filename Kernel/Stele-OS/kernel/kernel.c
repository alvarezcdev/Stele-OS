/*
 * kernel.c - El kernel mas pequeno posible que imprime lineas de texto.
 *
 * Un kernel es el primer programa que se ejecuta cuando el computador
 * arranca. No hay sistema operativo debajo: no existen printf, ni archivos,
 * ni nada. Para escribir en pantalla hay que escribir directamente en la
 * memoria de video.
 *
 * Arquitectura objetivo: x86 de 32 bits (i386), modo protegido.
 *
 * Estructura del proyecto:
 *   arch/i386/boot.s         Cabecera Multiboot, pila y punto de entrada (_start).
 *   arch/i386/linker.ld      Mapa de memoria: carga el kernel en 1 MiB.
 *   arch/i386/grub.cfg       Entrada del gestor de arranque GRUB.
 *   arch/i386/gdt.c          Tabla global de descriptores (+ gdt_flush.s).
 *   arch/i386/idt.c, isr.c   Tabla de interrupciones y despachador (+ isr_stubs.s).
 *   arch/i386/pic.c, pit.c   Controlador de interrupciones 8259 y reloj del sistema.
 *   arch/i386/io.h           Acceso a puertos de E/S y utilidades de CPU.
 *   kernel/kernel.c          Este archivo: kernel_main.
 *   kernel/kprintf.c         printf minimo (pantalla y puerto serie).
 *   drivers/vga.c            Pantalla en modo texto.
 *   drivers/serial.c         Registro de depuracion por COM1.
 *   drivers/teclado.c        Teclado PS/2.
 *   Makefile                 Compila en build/, genera la ISO y ejecuta en QEMU.
 */

#include <stddef.h>
#include <stdint.h>

#include "gdt.h"
#include "idt.h"
#include "io.h"
#include "kprintf.h"
#include "pic.h"
#include "pit.h"
#include "serial.h"
#include "teclado.h"
#include "vga.h"

/* Esta compilacion solo es valida para 32 bits. */
#if !defined(__i386__)
#error "Este kernel debe compilarse para i386 (use -m32 o un compilador i686-elf)."
#endif

/* Firma que el cargador Multiboot deja en %eax antes de saltar a _start. */
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

#define FRECUENCIA_RELOJ_HZ 100

/* ------------------------------------------------------------------ */
/* El kernel                                                          */
/* ------------------------------------------------------------------ */
/*
 * boot.s llama a esta funcion con los dos valores que dejo el cargador:
 *   magic: firma del cargador (0x2BADB002 si es compatible con Multiboot).
 *   info:  direccion fisica de la estructura multiboot_info.
 */
void kernel_main(uint32_t magic, uint32_t info)
{
    serial_iniciar();
    vga_limpiar();

    /* Si no nos cargo un cargador Multiboot, el estado del CPU no es fiable. */
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        vga_poner_color(BLANCO, ROJO);
        vga_imprimir_linea("Error: el kernel no fue cargado por un cargador Multiboot.");
        klog("[error] firma Multiboot invalida: %08x\n", magic);
        return;
    }
    klog("[ok] Multiboot (info en %p)\n", (void *)(uintptr_t)info);

    /* Orden importante: primero las tablas y el PIC, y solo despues sti. */
    gdt_iniciar();
    klog("[ok] GDT\n");
    idt_iniciar();
    klog("[ok] IDT (excepciones 0-31, IRQ 32-47)\n");
    pic_iniciar();
    klog("[ok] PIC remapeado\n");
    pit_iniciar(FRECUENCIA_RELOJ_HZ);
    teclado_iniciar();
    habilitar_interrupciones();

    /* Autoprueba: si las interrupciones funcionan, el reloj avanza ~10 ticks. */
    uint32_t t0 = pit_ticks();
    pit_dormir_ms(100);
    klog("[ok] PIT a %u Hz: %u ticks en 100 ms\n", FRECUENCIA_RELOJ_HZ, pit_ticks() - t0);

    vga_poner_color(VERDE_CLARO, NEGRO);
    vga_imprimir_linea("=== Mi primer kernel ===");
    vga_escribir_caracter('\n');

    vga_poner_color(BLANCO, NEGRO);
    vga_imprimir_linea("Hola! Este texto lo escribe un kernel, sin sistema operativo debajo.");
    vga_imprimir_linea("Cada letra se guarda directo en la memoria de video (direccion 0xB8000).");
    vga_imprimir_linea("Una linea nueva es solo mover la posicion de escritura a la siguiente fila.");
    vga_escribir_caracter('\n');

    vga_poner_color(AMARILLO, NEGRO);
    vga_imprimir_linea("Ahora imprimo lineas numeradas con un bucle:");

    vga_poner_color(CIAN_CLARO, NEGRO);
    for (unsigned int i = 1; i <= 10; i++) {
        vga_imprimir("  Linea ");
        vga_imprimir_numero(i);
        vga_imprimir(" de 10");
        vga_escribir_caracter('\n');
    }

    vga_escribir_caracter('\n');
    vga_poner_color(ROSA, NEGRO);
    vga_imprimir_linea("Fin. El procesador queda detenido (instruccion hlt).");
    klog("[ok] Kernel listo\n");

#ifdef PRUEBA_EXCEPCION
    /* make EXTRA=-DPRUEBA_EXCEPCION : provoca una division por cero a proposito. */
    __asm__ volatile ("divl %2" : : "a"(1u), "d"(0u), "r"(0u));   /* #DE real */
#endif

    /*
     * El procesador pasa casi todo el tiempo detenido en hlt y solo despierta
     * con cada interrupcion. Lo que se teclea se muestra en pantalla.
     */
    vga_poner_color(BLANCO, NEGRO);
    for (;;)
        vga_escribir_caracter(teclado_leer());
}

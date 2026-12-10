/* io.h - Acceso a puertos de E/S y utilidades de CPU (x86 de 32 bits). */
#ifndef IO_H
#define IO_H

#include <stdint.h>

static inline void salida_byte(uint16_t puerto, uint8_t valor)
{
    __asm__ volatile ("outb %0, %1" : : "a"(valor), "Nd"(puerto));
}

static inline uint8_t entrada_byte(uint16_t puerto)
{
    uint8_t valor;
    __asm__ volatile ("inb %1, %0" : "=a"(valor) : "Nd"(puerto));
    return valor;
}

/* Pequena pausa: escribir en el puerto 0x80 (POST) tarda ~1 microsegundo. */
static inline void io_espera(void)
{
    salida_byte(0x80, 0);
}

static inline void habilitar_interrupciones(void)    { __asm__ volatile ("sti"); }
static inline void deshabilitar_interrupciones(void) { __asm__ volatile ("cli"); }

/* Detiene el CPU hasta la proxima interrupcion. */
static inline void esperar_interrupcion(void)        { __asm__ volatile ("hlt"); }

/* Detiene el CPU para siempre (ni las interrupciones lo despiertan). */
static inline void __attribute__((noreturn)) detener_para_siempre(void)
{
    for (;;)
        __asm__ volatile ("cli; hlt");
}

#endif

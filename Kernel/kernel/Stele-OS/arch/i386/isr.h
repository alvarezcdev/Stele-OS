/* isr.h - Rutinas de servicio de interrupcion (excepciones e IRQ). */
#ifndef ISR_H
#define ISR_H

#include <stdint.h>

/* Estado guardado por isr_stubs.s al entrar (el orden coincide con las pilas). */
struct marco_interrupcion {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp_pushal, ebx, edx, ecx, eax;   /* pushal */
    uint32_t num_int, codigo_error;
    uint32_t eip, cs, eflags;                                 /* los pone la CPU */
};

typedef void (*manejador_interrupcion_t)(struct marco_interrupcion *marco);

/* Asocia una funcion a un vector (0..47). */
void isr_registrar(uint8_t vector, manejador_interrupcion_t manejador);

#endif

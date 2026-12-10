/*
 * idt.c - Tabla de Descriptores de Interrupcion (IDT).
 *
 * La IDT dice a la CPU que funcion ejecutar para cada vector. Los vectores
 * 0..47 apuntan a los stubs de isr_stubs.s (isr_tabla); el resto queda "no presente".
 */
#include <stdint.h>

#include "gdt.h"
#include "idt.h"

#define IDT_ENTRADAS   256
#define VECTORES_USADOS 48
#define PUERTA_INT32   0x8E     /* presente | ring 0 | puerta de interrupcion de 32 bits */

struct puerta_idt {
    uint16_t base_baja;
    uint16_t selector;
    uint8_t  cero;
    uint8_t  tipo_atributos;
    uint16_t base_alta;
} __attribute__((packed));

struct puntero_idt {
    uint16_t limite;
    uint32_t base;
} __attribute__((packed));

extern const uint32_t isr_tabla[VECTORES_USADOS];   /* definida en isr_stubs.s */

static struct puerta_idt idt[IDT_ENTRADAS];
static struct puntero_idt puntero;

static void poner_puerta(uint8_t vector, uint32_t manejador)
{
    idt[vector].base_baja      = (uint16_t)(manejador & 0xFFFF);
    idt[vector].selector       = SEL_CODIGO_KERNEL;
    idt[vector].cero           = 0;
    idt[vector].tipo_atributos = PUERTA_INT32;
    idt[vector].base_alta      = (uint16_t)((manejador >> 16) & 0xFFFF);
}

void idt_iniciar(void)
{
    for (int i = 0; i < IDT_ENTRADAS; i++) {
        idt[i].base_baja = 0;
        idt[i].selector = 0;
        idt[i].cero = 0;
        idt[i].tipo_atributos = 0;
        idt[i].base_alta = 0;
    }

    for (int i = 0; i < VECTORES_USADOS; i++)
        poner_puerta((uint8_t)i, isr_tabla[i]);

    puntero.limite = (uint16_t)(sizeof(idt) - 1);
    puntero.base   = (uint32_t)(uintptr_t)&idt;
    __asm__ volatile ("lidt %0" : : "m"(puntero));
}

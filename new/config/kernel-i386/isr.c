/*
 * isr.c - Despachador de interrupciones.
 *
 * isr_stubs.s guarda el estado del procesador y llama a manejador_interrupcion().
 *   - Vectores 0..31: excepciones de la CPU. Sin manejador propio son fatales:
 *     se muestra el diagnostico y el CPU se detiene (mejor que un reinicio
 *     por "triple falta" sin explicacion).
 *   - Vectores 32..47: IRQ de hardware, enviadas a su manejador y con EOI.
 */
#include <stdint.h>

#include "io.h"
#include "isr.h"
#include "kprintf.h"
#include "pic.h"
#include "vga.h"

static manejador_interrupcion_t manejadores[48];

static const char *const nombres_excepcion[32] = {
    "Division por cero",
    "Depuracion",
    "Interrupcion no enmascarable",
    "Punto de interrupcion",
    "Desbordamiento",
    "Rango excedido (BOUND)",
    "Instruccion invalida",
    "Dispositivo no disponible (FPU)",
    "Doble falta",
    "Segmento del coprocesador",
    "TSS invalido",
    "Segmento no presente",
    "Falta de segmento de pila",
    "Proteccion general",
    "Falta de pagina",
    "Reservada",
    "Error de coma flotante x87",
    "Comprobacion de alineacion",
    "Comprobacion de maquina",
    "Excepcion de coma flotante SIMD",
    "Excepcion de virtualizacion",
    "Proteccion de flujo de control",
    "Reservada", "Reservada", "Reservada", "Reservada", "Reservada", "Reservada",
    "Inyeccion del hipervisor",
    "Conflicto con el VMM",
    "Excepcion de seguridad",
    "Reservada"
};

void isr_registrar(uint8_t vector, manejador_interrupcion_t manejador)
{
    if (vector < 48)
        manejadores[vector] = manejador;
}

static void __attribute__((noreturn)) excepcion_fatal(const struct marco_interrupcion *m)
{
    deshabilitar_interrupciones();

    vga_poner_color(BLANCO, ROJO);
    kprintf("\n*** EXCEPCION %u: %s ***\n", m->num_int, nombres_excepcion[m->num_int]);
    kprintf("EIP=%08x  CS=%04x  EFLAGS=%08x  ERR=%08x\n",
            m->eip, m->cs, m->eflags, m->codigo_error);
    klog("\n*** EXCEPCION %u: %s ***\n", m->num_int, nombres_excepcion[m->num_int]);
    klog("EIP=%08x CS=%04x EFLAGS=%08x ERR=%08x\n",
         m->eip, m->cs, m->eflags, m->codigo_error);

    if (m->num_int == 14) {                 /* falta de pagina: CR2 = direccion */
        uint32_t cr2;
        __asm__ volatile ("movl %%cr2, %0" : "=r"(cr2));
        kprintf("CR2=%08x (direccion que provoco la falta)\n", cr2);
        klog("CR2=%08x\n", cr2);
    }

    kprintf("Sistema detenido.\n");
    klog("Sistema detenido.\n");
    detener_para_siempre();
}

/* Llamada desde isr_stubs.s con un puntero al estado guardado. */
void manejador_interrupcion(struct marco_interrupcion *marco)
{
    uint32_t vector = marco->num_int;

    if (vector < 32) {
        if (manejadores[vector] != 0)
            manejadores[vector](marco);
        else
            excepcion_fatal(marco);
        return;
    }

    uint8_t irq = (uint8_t)(vector - IRQ_BASE);
    if (pic_es_espuria(irq))
        return;

    if (manejadores[vector] != 0)
        manejadores[vector](marco);
    pic_fin_interrupcion(irq);
}

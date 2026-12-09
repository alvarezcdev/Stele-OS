/*
 * pit.c - Canal 0 del PIT: genera la IRQ 0 a la frecuencia pedida.
 */
#include <stdint.h>

#include "io.h"
#include "isr.h"
#include "pic.h"
#include "pit.h"

#define PIT_CANAL0     0x40
#define PIT_COMANDO    0x43
#define PIT_FREC_BASE  1193182u   /* Hz del oscilador del PIT */

static volatile uint32_t ticks = 0;
static uint32_t frecuencia = 100;

static void manejador_pit(struct marco_interrupcion *marco)
{
    (void)marco;
    ticks++;
}

void pit_iniciar(uint32_t frecuencia_hz)
{
    /* El divisor es de 16 bits: la frecuencia minima posible es ~19 Hz. */
    if (frecuencia_hz < 19)
        frecuencia_hz = 19;
    if (frecuencia_hz > PIT_FREC_BASE)
        frecuencia_hz = PIT_FREC_BASE;
    frecuencia = frecuencia_hz;

    uint32_t divisor = PIT_FREC_BASE / frecuencia_hz;

    salida_byte(PIT_COMANDO, 0x36);   /* canal 0, byte bajo/alto, modo 3 (onda cuadrada) */
    salida_byte(PIT_CANAL0, (uint8_t)(divisor & 0xFF));
    salida_byte(PIT_CANAL0, (uint8_t)((divisor >> 8) & 0xFF));

    isr_registrar(IRQ_BASE + 0, manejador_pit);
    pic_desenmascarar(0);
}

uint32_t pit_ticks(void)
{
    return ticks;
}

void pit_dormir_ms(uint32_t ms)
{
    /* Aritmetica de 32 bits (la division de 64 bits requeriria libgcc).
     * Valido para ms < ~42 millones a 100 Hz. */
    uint32_t esperar = (ms * frecuencia + 999) / 1000;
    uint32_t inicio = ticks;

    while ((uint32_t)(ticks - inicio) < esperar)
        esperar_interrupcion();
}

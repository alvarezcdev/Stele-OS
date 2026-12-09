/* pit.h - Temporizador programable 8253/8254 (reloj del sistema). */
#ifndef PIT_H
#define PIT_H

#include <stdint.h>

void     pit_iniciar(uint32_t frecuencia_hz);
uint32_t pit_ticks(void);                 /* ticks desde el arranque */
void     pit_dormir_ms(uint32_t ms);      /* requiere interrupciones activas */

#endif

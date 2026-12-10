/* pic.h - Controlador de interrupciones 8259 (PIC maestro + esclavo). */
#ifndef PIC_H
#define PIC_H

#include <stdint.h>

#define IRQ_BASE 32             /* las IRQ 0..15 se mapean a los vectores 32..47 */

void pic_iniciar(void);
void pic_desenmascarar(uint8_t irq);
void pic_enmascarar(uint8_t irq);
void pic_fin_interrupcion(uint8_t irq);
int  pic_es_espuria(uint8_t irq);   /* 1 si es una IRQ falsa (7 o 15) y ya se atendio */

#endif

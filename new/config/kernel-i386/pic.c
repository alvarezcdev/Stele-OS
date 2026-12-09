/*
 * pic.c - Reasignacion y control del PIC 8259.
 *
 * Por defecto las IRQ 0..7 llegan a los vectores 8..15, que chocan con las
 * excepciones del procesador (8 = doble falta, 13 = proteccion general...).
 * Las movemos a 32..47.
 */
#include <stdint.h>

#include "io.h"
#include "pic.h"

#define PIC1_COMANDO 0x20
#define PIC1_DATOS   0x21
#define PIC2_COMANDO 0xA0
#define PIC2_DATOS   0xA1

#define PIC_EOI      0x20       /* fin de interrupcion */
#define PIC_LEER_ISR 0x0B       /* pide el registro "en servicio" */

void pic_iniciar(void)
{
    salida_byte(PIC1_COMANDO, 0x11); io_espera();   /* ICW1: inicializar, esperar ICW4 */
    salida_byte(PIC2_COMANDO, 0x11); io_espera();
    salida_byte(PIC1_DATOS, IRQ_BASE);     io_espera();   /* ICW2: vector base maestro */
    salida_byte(PIC2_DATOS, IRQ_BASE + 8); io_espera();   /* ICW2: vector base esclavo */
    salida_byte(PIC1_DATOS, 0x04); io_espera();     /* ICW3: esclavo en la IRQ 2 */
    salida_byte(PIC2_DATOS, 0x02); io_espera();     /* ICW3: identidad en cascada */
    salida_byte(PIC1_DATOS, 0x01); io_espera();     /* ICW4: modo 8086 */
    salida_byte(PIC2_DATOS, 0x01); io_espera();

    /* Todo enmascarado salvo la IRQ 2 (cascada). Cada driver activa la suya. */
    salida_byte(PIC1_DATOS, 0xFB);
    salida_byte(PIC2_DATOS, 0xFF);
}

void pic_desenmascarar(uint8_t irq)
{
    uint16_t puerto = (irq < 8) ? PIC1_DATOS : PIC2_DATOS;
    salida_byte(puerto, (uint8_t)(entrada_byte(puerto) & ~(1u << (irq & 7))));
}

void pic_enmascarar(uint8_t irq)
{
    uint16_t puerto = (irq < 8) ? PIC1_DATOS : PIC2_DATOS;
    salida_byte(puerto, (uint8_t)(entrada_byte(puerto) | (1u << (irq & 7))));
}

void pic_fin_interrupcion(uint8_t irq)
{
    if (irq >= 8)
        salida_byte(PIC2_COMANDO, PIC_EOI);
    salida_byte(PIC1_COMANDO, PIC_EOI);
}

/*
 * El PIC puede generar una IRQ 7 (o 15) "fantasma". Se detecta porque su bit
 * no figura en el registro ISR. Una falsa IRQ 7 no lleva EOI; una falsa IRQ 15
 * lleva EOI solo al maestro (que si la vio por la cascada).
 */
int pic_es_espuria(uint8_t irq)
{
    if (irq == 7) {
        salida_byte(PIC1_COMANDO, PIC_LEER_ISR);
        return (entrada_byte(PIC1_COMANDO) & 0x80) == 0;
    }
    if (irq == 15) {
        salida_byte(PIC2_COMANDO, PIC_LEER_ISR);
        if ((entrada_byte(PIC2_COMANDO) & 0x80) == 0) {
            salida_byte(PIC1_COMANDO, PIC_EOI);
            return 1;
        }
    }
    return 0;
}

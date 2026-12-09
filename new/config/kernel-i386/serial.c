/*
 * serial.c - Driver minimo de COM1 a 115200 baudios, 8 bits, sin paridad, 1 stop.
 *
 * Sirve para ver el registro del kernel fuera de la pantalla:
 *   qemu-system-i386 -kernel kernel.bin -serial stdio
 */
#include <stdint.h>

#include "io.h"
#include "serial.h"

#define COM1 0x3F8

void serial_iniciar(void)
{
    salida_byte(COM1 + 1, 0x00);   /* sin interrupciones del UART          */
    salida_byte(COM1 + 3, 0x80);   /* DLAB = 1: acceso al divisor de baudios */
    salida_byte(COM1 + 0, 0x01);   /* divisor = 1 -> 115200 baudios (byte bajo) */
    salida_byte(COM1 + 1, 0x00);   /*                              (byte alto)  */
    salida_byte(COM1 + 3, 0x03);   /* 8 bits, sin paridad, 1 stop, DLAB = 0 */
    salida_byte(COM1 + 2, 0xC7);   /* FIFO activada, limpia, umbral 14 bytes */
    salida_byte(COM1 + 4, 0x0B);   /* DTR, RTS y OUT2 activos               */
}

static void escribir_byte(char c)
{
    while ((entrada_byte(COM1 + 5) & 0x20) == 0)
        ;                           /* espera a que el transmisor este libre */
    salida_byte(COM1, (uint8_t)c);
}

void serial_escribir(char c)
{
    if (c == '\n')
        escribir_byte('\r');
    escribir_byte(c);
}

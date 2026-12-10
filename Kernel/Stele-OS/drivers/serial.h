/* serial.h - Puerto serie COM1 (16550 UART), usado para registros de depuracion. */
#ifndef SERIAL_H
#define SERIAL_H

void serial_iniciar(void);
void serial_escribir(char c);   /* convierte '\n' en "\r\n" */

#endif

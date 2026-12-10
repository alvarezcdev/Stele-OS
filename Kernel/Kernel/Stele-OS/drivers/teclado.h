/* teclado.h - Teclado PS/2 (IRQ 1, scancodes set 1, distribucion US). */
#ifndef TECLADO_H
#define TECLADO_H

void teclado_iniciar(void);
char teclado_leer(void);        /* espera (hlt) hasta que haya una tecla */
int  teclado_hay_tecla(void);

#endif

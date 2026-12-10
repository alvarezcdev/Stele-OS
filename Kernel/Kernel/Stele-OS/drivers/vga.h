/* vga.h - Pantalla en modo texto VGA (80x25). */
#ifndef VGA_H
#define VGA_H

#include <stdint.h>

enum color {
    NEGRO = 0, AZUL, VERDE, CIAN, ROJO, MAGENTA, MARRON, GRIS_CLARO,
    GRIS, AZUL_CLARO, VERDE_CLARO, CIAN_CLARO, ROJO_CLARO, ROSA,
    AMARILLO, BLANCO
};

void vga_limpiar(void);
void vga_poner_color(enum color letra, enum color fondo);
void vga_escribir_caracter(char letra);   /* entiende '\n' y '\b' */
void vga_imprimir(const char *texto);
void vga_imprimir_linea(const char *texto);
void vga_imprimir_numero(unsigned int n);

#endif

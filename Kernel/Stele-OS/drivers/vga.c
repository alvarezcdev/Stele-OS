/*
 * vga.c - Driver de pantalla (modo texto VGA).
 *
 * La pantalla en modo texto mide 80 columnas por 25 filas = 2000 celdas.
 * Su contenido vive en la memoria desde la direccion 0xB8000. Cada celda
 * ocupa 2 bytes (16 bits):
 *
 *      bits 15..8          bits 7..0
 *   [ color de la letra ] [ codigo ASCII ]
 *
 * El byte de color son dos mitades de 4 bits: letra (abajo) y fondo (arriba).
 * Escribir un valor en esa memoria hace aparecer la letra en pantalla.
 */
#include <stddef.h>
#include <stdint.h>

#include "io.h"
#include "vga.h"

#define VGA_ANCHO   80
#define VGA_ALTO    25
#define VGA_MEMORIA ((volatile uint16_t *)0xB8000)

/* Puertos del controlador CRT (VGA) para el cursor de hardware. */
#define VGA_PUERTO_INDICE 0x3D4
#define VGA_PUERTO_DATOS  0x3D5

static size_t fila = 0;
static size_t columna = 0;
static uint8_t color_actual = GRIS_CLARO | (NEGRO << 4);

static uint16_t celda(char letra, uint8_t color)
{
    return (uint16_t)(uint8_t)letra | ((uint16_t)color << 8);
}

void vga_poner_color(enum color letra, enum color fondo)
{
    color_actual = (uint8_t)(letra | (fondo << 4));
}

/* Mueve el cursor parpadeante a la posicion de escritura actual. */
static void actualizar_cursor(void)
{
    uint16_t pos = (uint16_t)(fila * VGA_ANCHO + columna);

    salida_byte(VGA_PUERTO_INDICE, 0x0F);              /* byte bajo  */
    salida_byte(VGA_PUERTO_DATOS, (uint8_t)(pos & 0xFF));
    salida_byte(VGA_PUERTO_INDICE, 0x0E);              /* byte alto  */
    salida_byte(VGA_PUERTO_DATOS, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_limpiar(void)
{
    for (size_t i = 0; i < VGA_ANCHO * VGA_ALTO; i++)
        VGA_MEMORIA[i] = celda(' ', color_actual);
    fila = 0;
    columna = 0;
    actualizar_cursor();
}

/* Sube todas las filas una posicion y deja la ultima en blanco. */
static void desplazar(void)
{
    for (size_t f = 1; f < VGA_ALTO; f++)
        for (size_t c = 0; c < VGA_ANCHO; c++)
            VGA_MEMORIA[(f - 1) * VGA_ANCHO + c] = VGA_MEMORIA[f * VGA_ANCHO + c];

    for (size_t c = 0; c < VGA_ANCHO; c++)
        VGA_MEMORIA[(VGA_ALTO - 1) * VGA_ANCHO + c] = celda(' ', color_actual);
}

void vga_escribir_caracter(char letra)
{
    if (letra == '\n') {
        columna = 0;
        fila++;
    } else if (letra == '\b') {
        /* Retroceso: borra la letra anterior (puede subir a la fila de arriba). */
        if (columna > 0) {
            columna--;
        } else if (fila > 0) {
            fila--;
            columna = VGA_ANCHO - 1;
        }
        VGA_MEMORIA[fila * VGA_ANCHO + columna] = celda(' ', color_actual);
    } else {
        VGA_MEMORIA[fila * VGA_ANCHO + columna] = celda(letra, color_actual);
        columna++;
        if (columna == VGA_ANCHO) {
            columna = 0;
            fila++;
        }
    }

    if (fila == VGA_ALTO) {
        desplazar();
        fila = VGA_ALTO - 1;
    }

    actualizar_cursor();
}

void vga_imprimir(const char *texto)
{
    for (size_t i = 0; texto[i] != '\0'; i++)
        vga_escribir_caracter(texto[i]);
}

void vga_imprimir_linea(const char *texto)
{
    vga_imprimir(texto);
    vga_escribir_caracter('\n');
}

/* Convierte un numero a texto: 123 -> '1', '2', '3' */
void vga_imprimir_numero(unsigned int n)
{
    char digitos[10];   /* un uint32_t tiene como maximo 10 digitos */
    int cantidad = 0;

    if (n == 0) {
        vga_escribir_caracter('0');
        return;
    }
    while (n > 0) {
        digitos[cantidad++] = (char)('0' + n % 10);
        n /= 10;
    }
    while (cantidad > 0)
        vga_escribir_caracter(digitos[--cantidad]);
}

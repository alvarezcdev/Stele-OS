/*
 * kernel.c - El kernel mas pequeno posible que imprime lineas de texto.
 *
 * Un kernel es el primer programa que se ejecuta cuando el computador
 * arranca. No hay sistema operativo debajo: no existen printf, ni archivos,
 * ni nada. Para escribir en pantalla hay que escribir directamente en la
 * memoria de video.
 *
 * Arquitectura objetivo: x86 de 32 bits (i386), modo protegido.
 *
 * Archivos del proyecto:
 *   boot.s     Cabecera Multiboot, pila y punto de entrada (_start).
 *   kernel.c   Este archivo: driver de pantalla VGA y kernel_main.
 *   linker.ld  Mapa de memoria: carga el kernel en 1 MiB.
 *   grub.cfg   Entrada del gestor de arranque GRUB.
 *   Makefile   Compila, genera la ISO y ejecuta en QEMU.
 */

#include <stddef.h>
#include <stdint.h>

/* Esta compilacion solo es valida para 32 bits. */
#if !defined(__i386__)
#error "Este kernel debe compilarse para i386 (use -m32 o un compilador i686-elf)."
#endif

/* Firma que el cargador Multiboot deja en %eax antes de saltar a _start. */
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

/* ------------------------------------------------------------------ */
/* PARTE 1: Acceso a puertos de E/S                                   */
/* ------------------------------------------------------------------ */
/*
 * x86 tiene un espacio de direcciones aparte para dispositivos (puertos),
 * al que se accede con las instrucciones IN y OUT. Lo usamos para mover
 * el cursor de hardware de la pantalla.
 */
static inline void salida_byte(uint16_t puerto, uint8_t valor)
{
    __asm__ volatile ("outb %0, %1" : : "a"(valor), "Nd"(puerto));
}

/* ------------------------------------------------------------------ */
/* PARTE 2: Pantalla (modo texto VGA)                                 */
/* ------------------------------------------------------------------ */
/*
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
#define VGA_ANCHO   80
#define VGA_ALTO    25
#define VGA_MEMORIA ((volatile uint16_t *)0xB8000)

/* Puertos del controlador CRT (VGA) para el cursor de hardware. */
#define VGA_PUERTO_INDICE 0x3D4
#define VGA_PUERTO_DATOS  0x3D5

enum color {
    NEGRO = 0, AZUL, VERDE, CIAN, ROJO, MAGENTA, MARRON, GRIS_CLARO,
    GRIS, AZUL_CLARO, VERDE_CLARO, CIAN_CLARO, ROJO_CLARO, ROSA,
    AMARILLO, BLANCO
};

static size_t fila = 0;
static size_t columna = 0;
static uint8_t color_actual = GRIS_CLARO | (NEGRO << 4);

static uint16_t celda(char letra, uint8_t color)
{
    return (uint16_t)(uint8_t)letra | ((uint16_t)color << 8);
}

static void poner_color(enum color letra, enum color fondo)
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

static void limpiar_pantalla(void)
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

static void escribir_caracter(char letra)
{
    if (letra == '\n') {
        columna = 0;
        fila++;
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

static void imprimir(const char *texto)
{
    for (size_t i = 0; texto[i] != '\0'; i++)
        escribir_caracter(texto[i]);
}

static void imprimir_linea(const char *texto)
{
    imprimir(texto);
    escribir_caracter('\n');
}

/* Convierte un numero a texto: 123 -> '1', '2', '3' */
static void imprimir_numero(unsigned int n)
{
    char digitos[10];   /* un uint32_t tiene como maximo 10 digitos */
    int cantidad = 0;

    if (n == 0) {
        escribir_caracter('0');
        return;
    }
    while (n > 0) {
        digitos[cantidad++] = (char)('0' + n % 10);
        n /= 10;
    }
    while (cantidad > 0)
        escribir_caracter(digitos[--cantidad]);
}

/* ------------------------------------------------------------------ */
/* PARTE 3: El kernel                                                 */
/* ------------------------------------------------------------------ */
/*
 * boot.s llama a esta funcion con los dos valores que dejo el cargador:
 *   magic: firma del cargador (0x2BADB002 si es compatible con Multiboot).
 *   info:  direccion fisica de la estructura multiboot_info (sin usar aun).
 */
void kernel_main(uint32_t magic, uint32_t info)
{
    (void)info;

    limpiar_pantalla();

    /* Si no nos cargo un cargador Multiboot, el estado del CPU no es fiable. */
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        poner_color(BLANCO, ROJO);
        imprimir_linea("Error: el kernel no fue cargado por un cargador Multiboot.");
        return;
    }

    poner_color(VERDE_CLARO, NEGRO);
    imprimir_linea("=== Mi primer kernel ===");
    escribir_caracter('\n');

    poner_color(BLANCO, NEGRO);
    imprimir_linea("Hola! Este texto lo escribe un kernel, sin sistema operativo debajo.");
    imprimir_linea("Cada letra se guarda directo en la memoria de video (direccion 0xB8000).");
    imprimir_linea("Una linea nueva es solo mover la posicion de escritura a la siguiente fila.");
    escribir_caracter('\n');

    poner_color(AMARILLO, NEGRO);
    imprimir_linea("Ahora imprimo lineas numeradas con un bucle:");

    poner_color(CIAN_CLARO, NEGRO);
    for (unsigned int i = 1; i <= 10; i++) {
        imprimir("  Linea ");
        imprimir_numero(i);
        imprimir(" de 10");
        escribir_caracter('\n');
    }

    escribir_caracter('\n');
    poner_color(ROSA, NEGRO);
    imprimir_linea("Fin. El procesador queda detenido (instruccion hlt).");
}

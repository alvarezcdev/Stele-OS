/*
 * kernel.c - El kernel mas pequeno posible que imprime lineas de texto.
 *
 * Un kernel es el primer programa que se ejecuta cuando el computador
 * arranca. No hay sistema operativo debajo: no existen printf, ni archivos,
 * ni nada. Para escribir en pantalla hay que escribir directamente en la
 * memoria de video.
 *
 * Este archivo tiene 4 partes:
 *   1. El "encabezado Multiboot": una etiqueta que dice "soy un kernel".
 *   2. El punto de entrada (_start): prepara la pila y llama a kernel_main.
 *   3. Un mini "driver" de pantalla: escribe letras en la memoria de video.
 *   4. kernel_main: el programa en si, que imprime las lineas.
 */

#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* PARTE 1: Encabezado Multiboot                                      */
/* ------------------------------------------------------------------ */
/*
 * Multiboot es un estandar. Los cargadores de arranque (GRUB, QEMU...)
 * buscan estos tres numeros en los primeros 8 KB del archivo. Si los
 * encuentran, saben que el archivo es un kernel y lo cargan en memoria.
 *
 * La suma de los tres numeros debe dar 0, por eso el checksum es
 * "menos (magic + flags)".
 */
#define MULTIBOOT_MAGIC 0x1BADB002
#define MULTIBOOT_FLAGS 0x00000000

struct multiboot_header {
    uint32_t magic;
    uint32_t flags;
    uint32_t checksum;
};

/* La seccion ".multiboot" la coloca primero el archivo linker.ld */
__attribute__((section(".multiboot"), used))
static const struct multiboot_header cabecera = {
    MULTIBOOT_MAGIC,
    MULTIBOOT_FLAGS,
    (uint32_t)(0 - (MULTIBOOT_MAGIC + MULTIBOOT_FLAGS))
};

/* ------------------------------------------------------------------ */
/* PARTE 2: Punto de entrada                                          */
/* ------------------------------------------------------------------ */
/*
 * Cuando el cargador termina, salta a la etiqueta _start. En ese momento
 * el procesador no tiene pila (stack) y C la necesita para funcionar
 * (variables locales, llamadas a funciones). Asi que:
 *   - reservamos 16 KB de memoria como pila,
 *   - apuntamos el registro %esp (puntero de pila) al final de ella
 *     (la pila crece hacia abajo),
 *   - llamamos a kernel_main,
 *   - si kernel_main termina, detenemos el procesador para siempre.
 */
void kernel_main(void);

__asm__(
    ".section .bss\n"
    ".align 16\n"
    "pila_base:\n"
    "    .skip 16384\n"
    "pila_tope:\n"
    ".section .text\n"
    ".global _start\n"
    "_start:\n"
    "    movl $pila_tope, %esp\n"
    "    call kernel_main\n"
    "detener:\n"
    "    cli\n"
    "    hlt\n"
    "    jmp detener\n"
);

/* ------------------------------------------------------------------ */
/* PARTE 3: Pantalla (modo texto VGA)                                 */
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

static void limpiar_pantalla(void)
{
    for (size_t i = 0; i < VGA_ANCHO * VGA_ALTO; i++)
        VGA_MEMORIA[i] = celda(' ', color_actual);
    fila = 0;
    columna = 0;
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
    char digitos[10];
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
/* PARTE 4: El kernel                                                 */
/* ------------------------------------------------------------------ */
void kernel_main(void)
{
    limpiar_pantalla();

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

/*
 * teclado.c - Driver de teclado PS/2.
 *
 * El controlador genera la IRQ 1 con cada pulsacion y cada liberacion. Se lee
 * el "scancode" del puerto 0x60. Bit 7 en 1 = tecla liberada. Se traducen a
 * ASCII (distribucion US) y se guardan en un buffer circular.
 */
#include <stdint.h>

#include "io.h"
#include "isr.h"
#include "pic.h"
#include "teclado.h"

#define TECLADO_DATOS  0x60
#define TECLADO_ESTADO 0x64

#define SC_SHIFT_IZQ   0x2A
#define SC_SHIFT_DER   0x36
#define SC_BLOQ_MAYUS  0x3A
#define SC_EXTENDIDO   0xE0     /* prefijo de teclas extendidas (flechas, etc.) */

#define BUFFER_TAMANO  128      /* potencia de 2 */

/* Scancode (0x00..0x39) -> ASCII. 0 = tecla sin caracter. */
static const char mapa_normal[0x3A] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',      /* 0x00-0x0E */
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',         /* 0x0F-0x1C */
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',               /* 0x1D-0x29 */
    0, '\\','z','x','c','v','b','n','m',',','.','/', 0,                /* 0x2A-0x36 */
    '*', 0, ' '                                                        /* 0x37-0x39 */
};

static const char mapa_shift[0x3A] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~',
    0, '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' '
};

static volatile uint32_t cabeza = 0;    /* donde escribe la IRQ  */
static volatile uint32_t cola = 0;      /* donde lee el programa */
static char buffer[BUFFER_TAMANO];

static int shift = 0;
static int bloq_mayus = 0;
static int extendido = 0;

static void encolar(char c)
{
    uint32_t siguiente = (cabeza + 1) & (BUFFER_TAMANO - 1);
    if (siguiente == cola)
        return;                         /* buffer lleno: se descarta la tecla */
    buffer[cabeza] = c;
    cabeza = siguiente;
}

static void manejador_teclado(struct marco_interrupcion *marco)
{
    (void)marco;
    uint8_t sc = entrada_byte(TECLADO_DATOS);

    if (sc == SC_EXTENDIDO) {           /* ignoramos las teclas extendidas */
        extendido = 1;
        return;
    }
    if (extendido) {
        extendido = 0;
        return;
    }

    int liberada = (sc & 0x80) != 0;
    sc &= 0x7F;

    if (sc == SC_SHIFT_IZQ || sc == SC_SHIFT_DER) {
        shift = !liberada;
        return;
    }
    if (liberada)
        return;
    if (sc == SC_BLOQ_MAYUS) {
        bloq_mayus = !bloq_mayus;
        return;
    }
    if (sc >= sizeof(mapa_normal))
        return;

    char c = shift ? mapa_shift[sc] : mapa_normal[sc];
    if (c == 0)
        return;

    /* Bloq Mayus solo afecta a las letras. */
    if (bloq_mayus) {
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        else if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
    }
    encolar(c);
}

void teclado_iniciar(void)
{
    /* Vacia lo que haya pendiente en el controlador antes de activar la IRQ. */
    while (entrada_byte(TECLADO_ESTADO) & 0x01)
        (void)entrada_byte(TECLADO_DATOS);

    isr_registrar(IRQ_BASE + 1, manejador_teclado);
    pic_desenmascarar(1);
}

int teclado_hay_tecla(void)
{
    return cabeza != cola;
}

char teclado_leer(void)
{
    while (cabeza == cola)
        esperar_interrupcion();

    char c = buffer[cola];
    cola = (cola + 1) & (BUFFER_TAMANO - 1);
    return c;
}

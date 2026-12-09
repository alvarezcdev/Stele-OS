/*
 * kprintf.c - printf minimo. Una sola rutina de formato escribe por una
 * funcion de salida (VGA o serie).
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "kprintf.h"
#include "serial.h"
#include "vga.h"

typedef void (*salida_fn)(char);

static void imprimir_numero(salida_fn salida, uint32_t n, unsigned base,
                            int ancho, char relleno)
{
    static const char digitos[] = "0123456789abcdef";
    char buf[32];
    int cantidad = 0;

    if (n == 0)
        buf[cantidad++] = '0';
    while (n > 0) {
        buf[cantidad++] = digitos[n % base];
        n /= base;
    }
    for (int i = cantidad; i < ancho; i++)
        salida(relleno);
    while (cantidad > 0)
        salida(buf[--cantidad]);
}

static void formatear(salida_fn salida, const char *fmt, va_list ap)
{
    for (; *fmt != '\0'; fmt++) {
        if (*fmt != '%') {
            salida(*fmt);
            continue;
        }
        fmt++;

        char relleno = ' ';
        int ancho = 0;
        if (*fmt == '0') {
            relleno = '0';
            fmt++;
        }
        while (*fmt >= '0' && *fmt <= '9') {
            ancho = ancho * 10 + (*fmt - '0');
            fmt++;
        }

        switch (*fmt) {
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (s == NULL)
                s = "(null)";
            while (*s != '\0')
                salida(*s++);
            break;
        }
        case 'c':
            salida((char)va_arg(ap, int));
            break;
        case 'd': {
            int v = va_arg(ap, int);
            uint32_t u;
            if (v < 0) {
                salida('-');
                u = 0u - (uint32_t)v;
            } else {
                u = (uint32_t)v;
            }
            imprimir_numero(salida, u, 10, ancho, relleno);
            break;
        }
        case 'u':
            imprimir_numero(salida, va_arg(ap, unsigned int), 10, ancho, relleno);
            break;
        case 'x':
            imprimir_numero(salida, va_arg(ap, unsigned int), 16, ancho, relleno);
            break;
        case 'p':
            salida('0');
            salida('x');
            imprimir_numero(salida, (uint32_t)(uintptr_t)va_arg(ap, void *), 16, 8, '0');
            break;
        case '%':
            salida('%');
            break;
        case '\0':
            return;                 /* '%' al final de la cadena */
        default:
            salida('%');
            salida(*fmt);
            break;
        }
    }
}

void kprintf(const char *formato, ...)
{
    va_list ap;
    va_start(ap, formato);
    formatear(vga_escribir_caracter, formato, ap);
    va_end(ap);
}

void klog(const char *formato, ...)
{
    va_list ap;
    va_start(ap, formato);
    formatear(serial_escribir, formato, ap);
    va_end(ap);
}

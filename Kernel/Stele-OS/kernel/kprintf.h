/* kprintf.h - Impresion con formato para el kernel (sin libc). */
#ifndef KPRINTF_H
#define KPRINTF_H

/*
 * Formatos admitidos: %s %c %d %u %x %p %%
 * Con relleno y ancho opcionales: %08x, %4d, %02u
 */

/* Imprime en pantalla (VGA). */
void kprintf(const char *formato, ...) __attribute__((format(printf, 1, 2)));

/* Imprime en el puerto serie (registro de depuracion). */
void klog(const char *formato, ...) __attribute__((format(printf, 1, 2)));

#endif

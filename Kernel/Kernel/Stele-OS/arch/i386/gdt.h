/* gdt.h - Tabla Global de Descriptores (segmentacion plana de 4 GiB). */
#ifndef GDT_H
#define GDT_H

#define SEL_CODIGO_KERNEL 0x08
#define SEL_DATOS_KERNEL  0x10

void gdt_iniciar(void);

#endif

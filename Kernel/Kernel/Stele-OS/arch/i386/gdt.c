/*
 * gdt.c - GDT propia del kernel.
 *
 * GRUB deja una GDT temporal que no controlamos y que puede desaparecer.
 * Instalamos la nuestra con el modelo "plano": segmentos que cubren los
 * 4 GiB completos, de modo que las direcciones logicas son las fisicas.
 *
 *   0x00  descriptor nulo (obligatorio)
 *   0x08  codigo del kernel (ring 0, ejecutable, lectura)
 *   0x10  datos del kernel  (ring 0, lectura/escritura)
 */
#include <stdint.h>

#include "gdt.h"

struct entrada_gdt {
    uint16_t limite_bajo;
    uint16_t base_baja;
    uint8_t  base_media;
    uint8_t  acceso;
    uint8_t  granularidad;      /* nibble alto: banderas; nibble bajo: limite 19..16 */
    uint8_t  base_alta;
} __attribute__((packed));

struct puntero_gdt {
    uint16_t limite;
    uint32_t base;
} __attribute__((packed));

/* Definida en gdt_flush.s: carga la GDT y recarga los registros de segmento. */
extern void gdt_cargar(const struct puntero_gdt *puntero);

static struct entrada_gdt gdt[3];
static struct puntero_gdt puntero;

static void poner_entrada(int i, uint32_t base, uint32_t limite,
                          uint8_t acceso, uint8_t banderas)
{
    gdt[i].limite_bajo   = (uint16_t)(limite & 0xFFFF);
    gdt[i].base_baja     = (uint16_t)(base & 0xFFFF);
    gdt[i].base_media    = (uint8_t)((base >> 16) & 0xFF);
    gdt[i].acceso        = acceso;
    gdt[i].granularidad  = (uint8_t)(((limite >> 16) & 0x0F) | (banderas & 0xF0));
    gdt[i].base_alta     = (uint8_t)((base >> 24) & 0xFF);
}

void gdt_iniciar(void)
{
    /* acceso 0x9A = presente | ring 0 | codigo | ejecutable | legible
     * acceso 0x92 = presente | ring 0 | datos  | escribible
     * banderas 0xC = granularidad de 4 KiB + segmento de 32 bits */
    poner_entrada(0, 0, 0x00000, 0x00, 0x00);
    poner_entrada(1, 0, 0xFFFFF, 0x9A, 0xC0);
    poner_entrada(2, 0, 0xFFFFF, 0x92, 0xC0);

    puntero.limite = (uint16_t)(sizeof(gdt) - 1);
    puntero.base   = (uint32_t)(uintptr_t)&gdt;

    gdt_cargar(&puntero);
}

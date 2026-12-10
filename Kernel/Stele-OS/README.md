# Kernel i386

Kernel minimo para **x86 de 32 bits** (modo protegido), escrito en C y ensamblador
GAS, que arranca con GRUB (Multiboot 1) o directamente con QEMU.

## Que hace

- Arranca con Multiboot y comprueba la firma del cargador.
- Instala su propia **GDT** (segmentos planos) y una **IDT** (excepciones 0-31 e IRQ 32-47).
- Remapea el **PIC 8259** y programa el **PIT** a 100 Hz (reloj del sistema).
- Driver de **teclado PS/2** (distribucion US, Shift y Bloq Mayus).
- Pantalla **VGA** de texto con cursor, colores y desplazamiento.
- Registro de depuracion por **puerto serie COM1** y un `kprintf` propio.
- Las excepciones de la CPU muestran un diagnostico (EIP, CS, EFLAGS, error) y detienen el sistema.

## Estructura

```
Stele-OS/
├── .github/workflows/ci.yml   Integracion continua (compila, prueba en QEMU, publica la ISO)
├── Makefile                   Compila en build/, genera la ISO, ejecuta en QEMU
├── arch/i386/                 Todo lo que depende de la arquitectura x86 de 32 bits
│   ├── boot.s                 Cabecera Multiboot, pila, _start
│   ├── linker.ld              Mapa de memoria (carga en 1 MiB)
│   ├── grub.cfg               Entrada del gestor de arranque
│   ├── gdt.c, gdt_flush.s     Tabla global de descriptores
│   ├── idt.c, isr.c, isr_stubs.s   Tabla de interrupciones y despachador
│   ├── pic.c, pit.c           Controlador de IRQ y reloj
│   └── io.h                   Puertos de E/S y utilidades de CPU
├── kernel/                    Codigo independiente de la arquitectura
│   ├── kernel.c               kernel_main
│   └── kprintf.c              printf minimo
└── drivers/                   Dispositivos
    ├── vga.c                  Pantalla de texto
    ├── serial.c               Registro por COM1
    └── teclado.c              Teclado PS/2
```

Cada carpeta de codigo se agrega al camino de `#include` desde el `Makefile`
(variable `SRC_DIRS`): para crear un modulo nuevo basta con dejar su `.c`/`.s`
en una de ellas. Lo generado va a `build/`.

## Requisitos (Debian/Ubuntu)

```
sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools qemu-system-x86
```

Para un compilador cruzado (recomendado a largo plazo): `make CROSS=i686-elf-`.

## Uso

```
make            # compila build/kernel.bin
make check      # valida que GRUB lo reconoce como Multiboot
make run        # ejecuta en QEMU (el registro serie sale por la terminal)
make iso        # genera build/kernel.iso con GRUB
make run-iso    # arranca la ISO en QEMU
make test       # prueba automatica sin ventana (la usa el CI)
make debug      # QEMU esperando a gdb en :1234
make clean
```

Prueba del manejador de excepciones (provoca una division por cero a proposito):

```
make clean && make EXTRA=-DPRUEBA_EXCEPCION run
```

Para arrancar en un equipo real, graba `build/kernel.iso` en un USB (con `dd` o Balena Etcher)
y arranca en modo BIOS/Legacy (esta ISO de GRUB es para BIOS, no para UEFI).

## Proximos pasos naturales

Leer el mapa de memoria de Multiboot (activar el bit de memoria en la cabecera de `arch/i386/boot.s`),
gestor de memoria fisica, paginacion, heap (`kmalloc`), llamadas al sistema y modo usuario (TSS).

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

## Archivos

| Archivo | Funcion |
|---|---|
| `boot.s` | Cabecera Multiboot, pila, `_start` |
| `linker.ld` | Mapa de memoria (carga en 1 MiB) |
| `kernel.c` | `kernel_main` |
| `gdt.c`, `gdt_flush.s` | Tabla global de descriptores |
| `idt.c`, `isr.c`, `isr_stubs.s` | Tabla de interrupciones y despachador |
| `pic.c`, `pit.c`, `teclado.c` | Controlador de IRQ, reloj, teclado |
| `vga.c`, `serial.c`, `kprintf.c` | Salida por pantalla y por serie |
| `io.h` | Puertos de E/S y utilidades de CPU |
| `grub.cfg` | Entrada del gestor de arranque |
| `Makefile` | Compilacion, ISO, pruebas |
| `.github/workflows/ci.yml` | Integracion continua en GitHub |

## Requisitos (Debian/Ubuntu)

```
sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools qemu-system-x86
```

Para un compilador cruzado (recomendado a largo plazo): `make CROSS=i686-elf-`.

## Uso

```
make            # compila kernel.bin
make check      # valida que GRUB lo reconoce como Multiboot
make run        # ejecuta en QEMU (el registro serie sale por la terminal)
make iso        # genera kernel.iso con GRUB
make run-iso    # arranca la ISO en QEMU
make test       # prueba automatica sin ventana (la usa el CI)
make debug      # QEMU esperando a gdb en :1234
make clean
```

Prueba del manejador de excepciones (provoca una division por cero a proposito):

```
make clean && make EXTRA=-DPRUEBA_EXCEPCION run
```

Para arrancar en un equipo real, graba `kernel.iso` en un USB (con `dd` o Balena Etcher)
y arranca en modo BIOS/Legacy (esta ISO de GRUB es para BIOS, no para UEFI).

## Proximos pasos naturales

Leer el mapa de memoria de Multiboot (activar el bit de memoria en la cabecera de `boot.s`),
gestor de memoria fisica, paginacion, heap (`kmalloc`), llamadas al sistema y modo usuario (TSS).

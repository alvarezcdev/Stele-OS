# Primeros avances y pruebas del Kernel, por el momento imprime líneas de texto

Un kernel mínimo para entender **qué pasa cuando un computador arranca**. Imprime varias líneas en colores y se detiene.
Está escrito en **C** (con 8 líneas de ensamblador) y comentado para leerse de arriba hacia abajo.

## Archivos

| Archivo | Para qué sirve |
|---|---|
| `kernel.c` | Todo el kernel: encabezado, arranque, pantalla y programa principal. **Empieza leyendo este.** |
| `linker.ld` | Le dice al enlazador dónde poner cada parte en memoria. |
| `Makefile` | Compila (`make`) y ejecuta (`make run`). |

## Cómo arranca, paso a paso

1. Enciendes el computador (aquí, un emulador). El cargador de arranque (GRUB o QEMU) busca un archivo que tenga la etiqueta **Multiboot** en sus primeros 8 KB.
2. Copia el kernel a la memoria, en la dirección **1 MB**.
3. Salta a `_start`. Ahí no existe nada: ni pila, ni sistema operativo. `_start` apunta el puntero de pila a 16 KB reservados y llama a `kernel_main`.
4. `kernel_main` escribe letras en la **memoria de video**.
5. Al terminar, la CPU se detiene con la instrucción `hlt`.

## Cómo se escribe en pantalla

La pantalla de texto son **80 columnas × 25 filas**, y vive en memoria desde la dirección `0xB8000`. Cada celda ocupa 2 bytes:

```
  byte 2 (color)            byte 1 (letra)
 [fondo 4 bits | letra 4 bits] [código ASCII]
```

Escribir un número ahí hace aparecer la letra. Un salto de línea (`\n`) solo cambia la fila donde se escribe a continuación. Si se llena la pantalla, `desplazar()` sube todas las filas una posición.

## Compilar y ejecutar

**Linux (o Windows con WSL):**
```
sudo apt install build-essential qemu-system-x86
make
make run
```
Se abre una ventana de QEMU con el texto. Para salir, cierra la ventana.

**Windows sin WSL:** compila dentro de WSL y ejecuta `qemu-system-i386 -kernel kernel.bin` con QEMU instalado en Windows.

**macOS:** necesitas un compilador cruzado (`brew install i686-elf-gcc qemu`); cambia `gcc` por `i686-elf-gcc` y `ld` por `i686-elf-ld` en el `Makefile`.

## Experimentos para aprender

- Cambia los textos o los colores en `kernel_main`.
- Cambia `10` por `30` en el bucle: verás cómo funciona el desplazamiento (scroll).

## Límites (a propósito)

- Solo ASCII sin tildes ni ñ: la pantalla VGA usa otro juego de caracteres.
- No hay teclado, interrupciones, memoria dinámica ni `printf`. Eso es lo que se construye después.
- Es de 32 bits y se arranca con Multiboot (no es un arranque desde disco).

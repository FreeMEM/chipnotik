// La memoria que comparten Chipnotik y chipnotik-video: el vídeo pinta en ella y Chipnotik lo enseña en su ventana.
// Hay tres cuadros para que ninguno espere al otro: el vídeo escribe siempre en el que no es el último.
#ifndef CHIPNOTIK_ESCENA_MEMORIA_H
#define CHIPNOTIK_ESCENA_MEMORIA_H
#include <stdatomic.h>
#include <stdint.h>

// Hasta una pantalla 4K. Solo ocupa de verdad lo que se usa.
#define ESCENA_MAX_ANCHO 3840
#define ESCENA_MAX_ALTO 2160
#define ESCENA_PIXELES ((size_t)ESCENA_MAX_ANCHO * ESCENA_MAX_ALTO)

typedef struct EscenaMemoria {
    // El último cuadro acabado: cuántos van, por cuatro, más cuál de los tres es. Cero, ninguno.
    _Atomic uint32_t ultimo;
    struct { int32_t an, al; } mide[3];
    // Las filas van seguidas, de `an` píxeles 0xXXRRGGBB.
    _Alignas(4096) uint32_t px[3][ESCENA_PIXELES];
} EscenaMemoria;
#endif

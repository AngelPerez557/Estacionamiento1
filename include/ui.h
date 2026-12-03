#ifndef UI_H
#define UI_H

#include <ncurses.h>

#define CTRLN      14   // Ctrl+N: atajo estandar para "nuevo registro"
#define TECLA_ESC  27

#define UI_FILAS_MIN     24
#define UI_COLUMNAS_MIN  80

// Tamanio actual de la terminal (el que tenga la ventana del sistema).
void ui_dimensiones(int *filas, int *columnas);

// Si la terminal es mas chica que el minimo soportado, muestra un aviso
// y devuelve 1 (el modulo que llama debe esperar/reintentar). Devuelve 0
// si el tamanio es suficiente para dibujar la interfaz.
int ui_pantalla_insuficiente(void);

// Crea una ventana centrada en la pantalla actual, recortando el alto/ancho
// pedido si la terminal es mas chica que eso.
WINDOW *ui_ventana_centrada(int alto, int ancho);

// Lee texto dentro de una caja ya dibujada.
// modo: 0 = normal, 1 = fuerza mayusculas, 2 = oculta el texto con '*'
void ui_leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo);

#endif

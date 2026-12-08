#ifndef UI_H
#define UI_H

#include <ncurses.h>

#define CTRLN      14   // Ctrl+N: atajo estandar para "nuevo registro"
#define TECLA_ESC  27

// Estilo de la fila seleccionada: fondo claro + letra negra.
// Sin A_BOLD a proposito: en muchas consolas (Windows) el negro en negrita
// se vuelve gris claro y deja de leerse sobre el fondo claro.
#define UI_SELECCION  COLOR_PAIR(2)

#define UI_FILAS_MIN     24
#define UI_COLUMNAS_MIN  80

// Largo maximo de cada linea que se le pasa al buscador generico.
#define UI_LINEA_MAX     80

// Tamanio actual de la terminal (el que tenga la ventana del sistema).
// Antes de medir, sincroniza ncurses con el tamanio real de la consola.
void ui_dimensiones(int *filas, int *columnas);

// Compara el tamanio real de la consola con el que conoce ncurses y, si cambio,
// lo ajusta (resize_term) y limpia la pantalla. Devuelve 1 si hubo cambio.
// Necesario en Windows: la consola no avisa a ncurses al maximizar/redimensionar.
int ui_ajustar_tamano(void);

// Espera una tecla en las pantallas principales. Si mientras espera cambia el
// tamanio de la ventana, devuelve KEY_RESIZE para que el modulo se redibuje.
int ui_leer_tecla(WINDOW *win);

// Para formularios y avisos: espera una tecla y, si cambia el tamanio de la
// ventana mientras tanto, vuelve a centrar "win" y sigue esperando.
int ui_esperar_tecla(WINDOW *win);

// Si la terminal es mas chica que el minimo soportado, muestra un aviso
// y devuelve 1 (el modulo que llama debe esperar/reintentar). Devuelve 0
// si el tamanio es suficiente para dibujar la interfaz.
int ui_pantalla_insuficiente(void);

// Crea una ventana centrada en la pantalla actual, recortando el alto/ancho
// pedido si la terminal es mas chica que eso.
WINDOW *ui_ventana_centrada(int alto, int ancho);

// Lee texto dentro de una caja ya dibujada (el buffer empieza vacio).
// modo: 0 = normal, 1 = fuerza mayusculas, 2 = oculta el texto con '*'
// Devuelve 1 si se confirmo con ENTER, 0 si se cancelo con ESC (buffer queda vacio).
// El caracter ';' se ignora: es el separador de los archivos .dat.
int ui_leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo);

// Igual que ui_leer_campo, pero conserva el contenido inicial del buffer
// para que el usuario lo edite (valores precargados, ej. placa primaria).
int ui_editar_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo);

// Buscador generico: muestra "lineas" en una ventana emergente, filtra mientras
// se escribe y permite desplazarse con flechas. Devuelve el indice elegido
// dentro de "lineas", o -1 si se cancelo con ESC.
int ui_buscar_en_lista(const char *titulo, char (*lineas)[UI_LINEA_MAX], int total);

// Menu emergente de opciones fijas. Devuelve el indice elegido o -1 con ESC.
int ui_elegir_opcion(const char *titulo, const char *opciones[], int total);

// Ventana emergente de aviso; espera una tecla.
void ui_mensaje(const char *titulo, const char *texto);

// --- Utilidades compartidas ---

// Busqueda sin distinguir mayusculas/minusculas. Cadena buscada vacia = coincide.
int ui_texto_contiene(const char *texto, const char *buscado);

// Divide "linea" por ';' EN SITIO respetando campos vacios (strtok los colapsa:
// "a;;c" daria 2 campos). Devuelve cuantos campos encontro (maximo "max").
int ui_dividir_campos(char *linea, char **campos, int max);

// Fecha actual en formato AAAA-MM-DD (destino de al menos 11 bytes).
void ui_fecha_hoy(char *destino);

#endif

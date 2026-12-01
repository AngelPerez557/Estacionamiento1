#include <ncurses.h>
#include <string.h>
#include <ctype.h>
#include "clientes.h"

// Funcion auxiliar para leer texto dentro de una caja dibujada
static void leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int mayusculas) {
    int pos = 0;
    int ch;

    memset(buffer, 0, max_len + 1);
    curs_set(1);

    // Pintar fondo del campo de texto
    wattron(win, COLOR_PAIR(2));
    for (int i = 0; i < max_len; i++) {
        mvwaddch(win, y, x + i, ' ');
    }
    wmove(win, y, x);
    wrefresh(win);

    while (1) {
        ch = wgetch(win);

        if (ch == 10 || ch == 13 || ch == KEY_ENTER) {
            break;
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                mvwaddch(win, y, x + pos, ' ');
                wmove(win, y, x + pos);
                wrefresh(win);
            }
        } else if (isprint(ch) && pos < max_len) {
            char c = mayusculas ? (char)toupper(ch) : (char)ch;
            buffer[pos++] = c;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos - 1, c);
            wrefresh(win);
        }
    }

    wattroff(win, COLOR_PAIR(2));
    curs_set(0);
}

void modulo_clientes(void) {
    char identidad[20];
    char nombre[36];
    char telefono[16];
    char placa[12];
    char vehiculo[26];

    WINDOW *win = newwin(19, 68, 2, 6);
    keypad(win, TRUE);

    while (1) {
        werase(win);
        box(win, 0, 0);

        // Titulo
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE CLIENTES - REGISTRO DE NUEVO CLIENTE");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        // Etiquetas de los campos
        mvwprintw(win, 4, 4,  "No. Identidad  :");
        mvwprintw(win, 6, 4,  "Nombre Completo:");
        mvwprintw(win, 8, 4,  "Telefono       :");
        mvwprintw(win, 10, 4, "Placa Vehiculo :");
        mvwprintw(win, 12, 4, "Marca / Color  :");

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[ENTER] Siguiente campo / Guardar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        // Captura secuencial de cada campo
        leer_campo(win, 4,  22, identidad, 15, 0);
        leer_campo(win, 6,  22, nombre,    32, 0);
        leer_campo(win, 8,  22, telefono,  12, 0);
        leer_campo(win, 10, 22, placa,     10, 1); // Fuerza mayusculas en placa
        leer_campo(win, 12, 22, vehiculo,  22, 0);

        // Validar campos obligatorios
        if (strlen(identidad) == 0 || strlen(nombre) == 0 || strlen(placa) == 0) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 14, 4, "Error: Identidad, Nombre y Placa son obligatorios.");
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 16, 3, "Presiona una tecla para intentar de nuevo (ESC para salir)...");
            wrefresh(win);

            int op = wgetch(win);
            if (op == 27) break; // Tecla ESC
            continue;
        }

        // Mostrar resumen del registro capturado
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "CLIENTE CAPTURADO CORRECTAMENTE");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4,  5, "Identidad : %s", identidad);
        mvwprintw(win, 6,  5, "Nombre    : %s", nombre);
        mvwprintw(win, 8,  5, "Telefono  : %s", strlen(telefono) > 0 ? telefono : "N/A");
        mvwprintw(win, 10, 5, "Placa     : %s", placa);
        mvwprintw(win, 12, 5, "Vehiculo  : %s", strlen(vehiculo) > 0 ? vehiculo : "N/A");

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[N] Registrar otro cliente   |   [Otra tecla] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int seguir = wgetch(win);
        if (seguir != 'n' && seguir != 'N') {
            break;
        }
    }

    delwin(win);
}
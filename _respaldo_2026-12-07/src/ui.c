#include <ncurses.h>
#include <string.h>
#include <ctype.h>
#include "ui.h"

void ui_dimensiones(int *filas, int *columnas) {
    getmaxyx(stdscr, *filas, *columnas);
}

int ui_pantalla_insuficiente(void) {
    int filas, columnas;
    ui_dimensiones(&filas, &columnas);
    if (filas >= UI_FILAS_MIN && columnas >= UI_COLUMNAS_MIN) {
        return 0;
    }

    clear();
    attron(COLOR_PAIR(3) | A_BOLD);
    mvprintw(1, 1, "Ventana demasiado pequenia (%dx%d).", columnas, filas);
    mvprintw(2, 1, "Se necesitan al menos %dx%d. Agranda la ventana...", UI_COLUMNAS_MIN, UI_FILAS_MIN);
    mvprintw(3, 1, "Presiona cualquier tecla para reintentar.");
    attroff(COLOR_PAIR(3) | A_BOLD);
    refresh();
    timeout(500);
    getch();
    timeout(-1);
    return 1;
}

WINDOW *ui_ventana_centrada(int alto, int ancho) {
    int filas, columnas;
    ui_dimensiones(&filas, &columnas);

    if (alto > filas) alto = filas;
    if (ancho > columnas) ancho = columnas;

    int y = (filas - alto) / 2;
    int x = (columnas - ancho) / 2;
    if (y < 0) y = 0;
    if (x < 0) x = 0;

    WINDOW *win = newwin(alto, ancho, y, x);
    keypad(win, TRUE);
    return win;
}

void ui_leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo) {
    int pos = 0;
    int ch;

    memset(buffer, 0, max_len + 1);
    curs_set(1);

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
            char c = (modo == 1) ? (char)toupper(ch) : (char)ch;
            buffer[pos++] = c;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos - 1, modo == 2 ? '*' : c);
            wrefresh(win);
        }
    }

    wattroff(win, COLOR_PAIR(2));
    curs_set(0);
}

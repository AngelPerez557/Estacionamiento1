#include <ncurses.h>
#include <string.h>
#include <ctype.h>
#include "usuarios.h"

#define USUARIO_ADMIN   "admin"
#define PASSWORD_ADMIN  "admin123"
#define MAX_INTENTOS    3

// Funcion auxiliar para leer texto dentro de una caja dibujada.
// Si oculto != 0, cada caracter se muestra como '*' (campo de contrasena).
static void leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int oculto) {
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
            buffer[pos++] = (char)ch;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos - 1, oculto ? '*' : (char)ch);
            wrefresh(win);
        }
    }

    wattroff(win, COLOR_PAIR(2));
    curs_set(0);
}

int login_usuario(void) {
    char usuario[21];
    char contrasena[21];
    int intentos = 0;
    int acceso = 0;

    WINDOW *win = newwin(13, 50, 3, 15);
    keypad(win, TRUE);

    while (intentos < MAX_INTENTOS) {
        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "INICIO DE SESION");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 48);

        mvwprintw(win, 4, 4, "Usuario    :");
        mvwprintw(win, 6, 4, "Contrasena :");

        mvwhline(win, 9, 1, ACS_HLINE, 48);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 10, 3, "[ENTER] Continuar   Intento %d/%d", intentos + 1, MAX_INTENTOS);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        leer_campo(win, 4, 17, usuario, 20, 0);
        leer_campo(win, 6, 17, contrasena, 20, 1);

        if (strcmp(usuario, USUARIO_ADMIN) == 0 && strcmp(contrasena, PASSWORD_ADMIN) == 0) {
            acceso = 1;
            break;
        }

        intentos++;
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 8, 4, "Usuario o contrasena incorrectos.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        wrefresh(win);
    }

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, acceso ? "ACCESO CONCEDIDO" : "ACCESO DENEGADO");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 48);

    if (acceso) {
        mvwprintw(win, 5, 4, "Bienvenido, %s.", usuario);
    } else {
        mvwprintw(win, 5, 4, "Se agotaron los intentos permitidos.");
    }

    mvwhline(win, 9, 1, ACS_HLINE, 48);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 10, 3, "Presiona cualquier tecla para continuar...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    wgetch(win);
    delwin(win);

    return acceso;
}

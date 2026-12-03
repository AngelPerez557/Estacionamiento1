#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "auditoria.h"

#define ARCHIVO_AUDITORIA "auditoria.log"
#define MAX_LINEA     160
#define MAX_EVENTOS   500

void auditoria_registrar(const char *usuario, const char *accion) {
    FILE *f = fopen(ARCHIVO_AUDITORIA, "a");
    if (!f) return;

    time_t ahora = time(NULL);
    struct tm *t = localtime(&ahora);
    char fecha[20];
    strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", t);

    fprintf(f, "%s | %-12s | %s\n", fecha, (usuario && usuario[0]) ? usuario : "-", accion);
    fclose(f);
}

void modulo_auditoria(void) {
    static char lineas[MAX_EVENTOS][MAX_LINEA];
    int total = 0;

    FILE *f = fopen(ARCHIVO_AUDITORIA, "r");
    if (f) {
        while (total < MAX_EVENTOS && fgets(lineas[total], MAX_LINEA, f)) {
            lineas[total][strcspn(lineas[total], "\n")] = '\0';
            total++;
        }
        fclose(f);
    }

    int visibles = 17;
    int inicio = (total > visibles) ? total - visibles : 0;

    WINDOW *win = newwin(22, 76, 1, 2);
    keypad(win, TRUE);
    int tecla;

    while (1) {
        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "BITACORA / AUDITORIA DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 74);

        if (total == 0) {
            mvwprintw(win, 4, 3, "Aun no hay eventos registrados.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 3 + mostrados, 2, "%.72s", lineas[i]);
            }
        }

        mvwhline(win, 20, 1, ACS_HLINE, 74);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 21, 2, "[Flechas] Desplazar   [ESC/Q] Volver al menu   (%d eventos)", total);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);
        if (tecla == KEY_DOWN) {
            if (inicio + visibles < total) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        } else if (tecla == 27 || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }

    delwin(win);
}

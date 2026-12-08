#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "auditoria.h"
#include "ui.h"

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
    // Buffer circular: se conservan los ULTIMOS MAX_EVENTOS del archivo,
    // asi la bitacora siempre muestra lo mas reciente aunque el log crezca.
    static char lineas[MAX_EVENTOS][MAX_LINEA];
    long leidas = 0;
    char buffer[MAX_LINEA];

    FILE *f = fopen(ARCHIVO_AUDITORIA, "r");
    if (f) {
        while (fgets(buffer, sizeof(buffer), f)) {
            if (!strchr(buffer, '\n') && !feof(f)) {
                int c;  // linea mas larga que el buffer: descarta el resto
                while ((c = fgetc(f)) != '\n' && c != EOF) { }
            }
            buffer[strcspn(buffer, "\n")] = '\0';
            strcpy(lineas[leidas % MAX_EVENTOS], buffer);
            leidas++;
        }
        fclose(f);
    }

    int total = (leidas < MAX_EVENTOS) ? (int)leidas : MAX_EVENTOS;
    int origen = (leidas < MAX_EVENTOS) ? 0 : (int)(leidas % MAX_EVENTOS); // evento mas antiguo

    int inicio = 0;
    int primera_vez = 1;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        int filas, columnas;
        ui_dimensiones(&filas, &columnas);
        int alto = filas - 2;  if (alto < 22) alto = 22;
        int ancho = columnas - 4; if (ancho < 76) ancho = 76;

        WINDOW *win = ui_ventana_centrada(alto, ancho);
        int visibles = alto - 5; if (visibles < 3) visibles = 3;

        if (primera_vez) {
            primera_vez = 0;
            inicio = (total > visibles) ? total - visibles : 0;
        }

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "BITACORA / AUDITORIA DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        if (total == 0) {
            mvwprintw(win, 4, 3, "Aun no hay eventos registrados.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 3 + mostrados, 2, "%.*s", ancho - 4, lineas[(origen + i) % MAX_EVENTOS]);
            }
        }

        mvwhline(win, alto - 3, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 2, 2, "[Flechas] Desplazar   [ESC/Q] Volver al menu   (ultimos %d de %ld eventos)", total, leidas);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);
        if (tecla == KEY_DOWN) {
            if (inicio + visibles < total) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

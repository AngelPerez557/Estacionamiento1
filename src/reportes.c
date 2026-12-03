#include <ncurses.h>
#include "reportes.h"
#include "clientes.h"
#include "usuarios.h"
#include "espacios.h"
#include "suscripciones.h"
#include "pagos.h"
#include "ui.h"

void modulo_reportes(void) {
    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        WINDOW *win = ui_ventana_centrada(18, 60);

        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "REPORTES DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 58);

        mvwprintw(win, 4, 4, "Usuarios del sistema      : %d", usuarios_total());
        mvwprintw(win, 5, 4, "Clientes registrados      : %d", clientes_total());
        mvwprintw(win, 7, 4, "Espacios totales          : %d", espacios_total());
        mvwprintw(win, 8, 4, "Espacios ocupados         : %d", espacios_ocupados());
        mvwprintw(win, 9, 4, "Espacios libres           : %d", espacios_libres());
        mvwprintw(win, 11, 4, "Suscripciones activas     : %d", suscripciones_total());
        mvwprintw(win, 13, 4, "Cobros registrados        : %d", pagos_total());
        mvwprintw(win, 14, 4, "Total recaudado           : L. %.2f", pagos_total_recaudado());

        mvwhline(win, 15, 1, ACS_HLINE, 58);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[ESC/Q] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int tecla = wgetch(win);
        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

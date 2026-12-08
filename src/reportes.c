#include <ncurses.h>
#include <time.h>
#include "reportes.h"
#include "clientes.h"
#include "usuarios.h"
#include "espacios.h"
#include "suscripciones.h"
#include "pagos.h"
#include "ui.h"

// Calcula las fechas de inicio (AAAA-MM-DD) de hoy, de la semana (lunes) y del mes.
static void fechas_de_corte(char *hoy, char *semana, char *mes) {
    time_t ahora = time(NULL);
    struct tm t = *localtime(&ahora);
    strftime(hoy, 11, "%Y-%m-%d", &t);

    struct tm lunes = t;
    int dias_desde_lunes = (t.tm_wday + 6) % 7;   // tm_wday: 0 = domingo
    lunes.tm_mday -= dias_desde_lunes;
    mktime(&lunes);                                // normaliza cambios de mes/anio
    strftime(semana, 11, "%Y-%m-%d", &lunes);

    strftime(mes, 11, "%Y-%m-01", &t);
}

static void fila_ingresos(WINDOW *win, int y, const char *periodo, ResumenIngresos r) {
    mvwprintw(win, y, 4, "%-22s %12.2f %10.2f %12.2f %6d",
              periodo, r.suscripciones, r.casuales, r.suscripciones + r.casuales, r.cobros);
}

void modulo_reportes(void) {
    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        char hoy[11], semana[11], mes[11];
        fechas_de_corte(hoy, semana, mes);

        WINDOW *win = ui_ventana_centrada(22, 78);

        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "REPORTES DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 59, "Hoy: %s", hoy);
        mvwhline(win, 2, 1, ACS_HLINE, 76);

        // --- Estado general ---
        mvwprintw(win, 4, 4, "Usuarios: %-4d   Clientes: %-4d", usuarios_total(), clientes_total());
        mvwprintw(win, 5, 4, "Espacios: %d total  |  %d ocupados  |  %d libres",
                  espacios_total(), espacios_ocupados(), espacios_libres());
        mvwprintw(win, 6, 4, "Suscripciones: %d vigentes  |  %d vencidas",
                  suscripciones_activas(), suscripciones_total() - suscripciones_activas());

        // --- Ingresos por periodo ---
        mvwhline(win, 8, 1, ACS_HLINE, 76);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 9, 3, "INGRESOS (L.)");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        wattron(win, A_BOLD);
        mvwprintw(win, 10, 4, "%-22s %12s %10s %12s %6s", "PERIODO", "SUSCRIPCION", "CASUALES", "TOTAL", "COBROS");
        wattroff(win, A_BOLD);
        mvwhline(win, 11, 3, ACS_HLINE, 72);

        char etiqueta[32];
        fila_ingresos(win, 12, "Hoy", pagos_resumen_desde(hoy));
        snprintf(etiqueta, sizeof(etiqueta), "Semana (desde %.2s/%.2s)", semana + 8, semana + 5); // DD/MM del lunes
        fila_ingresos(win, 13, etiqueta, pagos_resumen_desde(semana));
        snprintf(etiqueta, sizeof(etiqueta), "Mes (%.7s)", mes);                  // AAAA-MM
        fila_ingresos(win, 14, etiqueta, pagos_resumen_desde(mes));
        mvwhline(win, 15, 3, ACS_HLINE, 72);
        wattron(win, A_BOLD);
        fila_ingresos(win, 16, "Historico", pagos_resumen_desde(""));
        wattroff(win, A_BOLD);

        mvwhline(win, 19, 1, ACS_HLINE, 76);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 20, 3, "Semana = lunes a hoy.   [ESC/Q] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int tecla = ui_leer_tecla(win);
        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

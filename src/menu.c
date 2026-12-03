#include <ncurses.h>
#include "menu.h"
#include "clientes.h"
#include "usuarios.h"
#include "auditoria.h"

static void mostrar_seleccion(const char *opcion) {
    WINDOW *popup = newwin(7, 46, 8, 29);
    box(popup, 0, 0);

    wattron(popup, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(popup, 2, 4, "Seleccionaste: %s", opcion);
    wattroff(popup, COLOR_PAIR(1) | A_BOLD);

    mvwprintw(popup, 4, 4, "Presiona cualquier tecla para volver...");
    wrefresh(popup);

    getch();
    delwin(popup);
}

void mostrar_menu(void) {
    const char *opciones[] = {
        "1. Usuarios",
        "2. Espacios",
        "3. Clientes",
        "4. Suscripciones",
        "5. Pagos",
        "6. Reportes",
        "7. Configuracion",
        "8. Horario",
        "9. Auditoria",
        "0. Salir"
    };

    const char *descripciones[] = {
        "Listado de usuarios del sistema. Ctrl+N agrega uno nuevo.",
        "Visualizacion de cajones, entradas y salidas.",
        "Listado de clientes registrados. Ctrl+N agrega uno nuevo.",
        "Gestion de planes semanales, quincenales y mensuales.",
        "Cobro de tickets, tarifas y generacion de recibos.",
        "Consultas de ingresos, ocupacion y estadisticas.",
        "Ajuste de tarifas, cantidad de espacios y parametros.",
        "Horarios de atencion y turnos de operadores.",
        "Bitacora de todas las acciones realizadas en el sistema.",
        "Cerrar el programa."
    };

    int total_opciones = 10;
    int seleccionado = 0;
    int tecla;

    WINDOW *win_header = newwin(3, 80, 0, 0);
    WINDOW *win_menu   = newwin(16, 26, 3, 0);
    WINDOW *win_panel  = newwin(16, 54, 3, 26);
    WINDOW *win_footer = newwin(3, 80, 19, 0);

    while (1) {
        // 1. Cabecera
        werase(win_header);
        box(win_header, 0, 0);
        wattron(win_header, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_header, 1, 2, "SISTEMA DE ESTACIONAMIENTO - GRUPO 5");
        wattroff(win_header, COLOR_PAIR(1) | A_BOLD);

        // 2. Lista de opciones (izquierda)
        werase(win_menu);
        box(win_menu, 0, 0);
        wattron(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_menu, 1, 2, "MENU DE OPCIONES");
        wattroff(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_menu, 2, 1, ACS_HLINE, 24);

        for (int i = 0; i < total_opciones; i++) {
            if (i == seleccionado) {
                wattron(win_menu, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(win_menu, 4 + i, 2, " %-20s ", opciones[i]);
                wattroff(win_menu, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(win_menu, 4 + i, 2, " %-20s ", opciones[i]);
            }
        }

        // 3. Panel informativo (derecha)
        werase(win_panel);
        box(win_panel, 0, 0);
        wattron(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_panel, 1, 3, "DETALLE DE LA OPCION");
        wattroff(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_panel, 2, 1, ACS_HLINE, 52);

        wattron(win_panel, A_BOLD);
        mvwprintw(win_panel, 5, 3, "%s", opciones[seleccionado]);
        wattroff(win_panel, A_BOLD);

        mvwprintw(win_panel, 7, 3, "%s", descripciones[seleccionado]);

        // 4. Barra inferior de controles
        werase(win_footer);
        box(win_footer, 0, 0);
        wattron(win_footer, COLOR_PAIR(3));
        mvwprintw(win_footer, 1, 2, "[Flechas] Mover   [ENTER] Seleccionar   [1-9] Acceso directo   [0/Q] Salir");
        wattroff(win_footer, COLOR_PAIR(3));

        refresh();
        wrefresh(win_header);
        wrefresh(win_menu);
        wrefresh(win_panel);
        wrefresh(win_footer);

        tecla = getch();

        if (tecla == KEY_UP) {
            seleccionado = (seleccionado == 0) ? total_opciones - 1 : seleccionado - 1;
        } else if (tecla == KEY_DOWN) {
            seleccionado = (seleccionado == total_opciones - 1) ? 0 : seleccionado + 1;
        } else if (tecla >= '1' && tecla <= '9') {
            seleccionado = tecla - '1';
            if (seleccionado == 0) {
                modulo_usuarios();
            } else if (seleccionado == 2) {
                modulo_clientes();
            } else if (seleccionado == 8) {
                modulo_auditoria();
            } else {
                mostrar_seleccion(opciones[seleccionado]);
            }
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            if (seleccionado == 9) break; // Opcion 0. Salir
            if (seleccionado == 0) {
                modulo_usuarios();
            } else if (seleccionado == 2) {
                modulo_clientes();
            } else if (seleccionado == 8) {
                modulo_auditoria();
            } else {
                mostrar_seleccion(opciones[seleccionado]);
            }
        } else if (tecla == '0' || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }

    delwin(win_header);
    delwin(win_menu);
    delwin(win_panel);
    delwin(win_footer);
}
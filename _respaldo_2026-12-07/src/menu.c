#include <ncurses.h>
#include "menu.h"
#include "clientes.h"
#include "usuarios.h"
#include "auditoria.h"
#include "espacios.h"
#include "suscripciones.h"
#include "pagos.h"
#include "reportes.h"
#include "configuracion.h"
#include "horario.h"
#include "ui.h"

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
        "Ctrl+N agrega un usuario (rol: Administrador u Operador).",
        "Visualizacion de cajones. Ctrl+N nueva entrada, S salida.",
        "Listado de clientes registrados. Ctrl+N agrega uno nuevo.",
        "Ctrl+N: busca un cliente y asigna 1/3/5 meses o 1 año.",
        "Pago de suscripciones. Ctrl+N busca una y registra el cobro.",
        "Consultas de ingresos, ocupacion y estadisticas.",
        "Ajuste de tarifas, cantidad de espacios y parametros.",
        "Un usuario por dia completo. Tecla E para asignar/cambiar.",
        "Bitacora de todas las acciones realizadas en el sistema.",
        "Cerrar el programa."
    };

    int total_opciones = 10;
    int seleccionado = 0;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        int filas, columnas;
        ui_dimensiones(&filas, &columnas);

        int alto_medio = filas - 6;
        if (alto_medio < 16) alto_medio = 16;

        int ancho_menu = columnas * 32 / 100;
        if (ancho_menu < 26) ancho_menu = 26;
        if (ancho_menu > 40) ancho_menu = 40;
        int ancho_panel = columnas - ancho_menu;
        if (ancho_panel < 30) ancho_panel = 30;

        WINDOW *win_header = newwin(3, columnas, 0, 0);
        WINDOW *win_menu   = newwin(alto_medio, ancho_menu, 3, 0);
        WINDOW *win_panel  = newwin(alto_medio, ancho_panel, 3, ancho_menu);
        WINDOW *win_footer = newwin(3, columnas, 3 + alto_medio, 0);

        // 1. Cabecera
        box(win_header, 0, 0);
        wattron(win_header, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_header, 1, 2, "%s", configuracion_nombre_sistema());
        wattroff(win_header, COLOR_PAIR(1) | A_BOLD);

        // 2. Lista de opciones (izquierda)
        box(win_menu, 0, 0);
        wattron(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_menu, 1, 2, "MENU DE OPCIONES");
        wattroff(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_menu, 2, 1, ACS_HLINE, ancho_menu - 2);

        for (int i = 0; i < total_opciones; i++) {
            if (i == seleccionado) {
                wattron(win_menu, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(win_menu, 4 + i, 2, " %-*s ", ancho_menu - 6, opciones[i]);
                wattroff(win_menu, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(win_menu, 4 + i, 2, " %-*s ", ancho_menu - 6, opciones[i]);
            }
        }

        // 3. Panel informativo (derecha)
        box(win_panel, 0, 0);
        wattron(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_panel, 1, 3, "DETALLE DE LA OPCION");
        wattroff(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_panel, 2, 1, ACS_HLINE, ancho_panel - 2);

        wattron(win_panel, A_BOLD);
        mvwprintw(win_panel, 5, 3, "%s", opciones[seleccionado]);
        wattroff(win_panel, A_BOLD);

        mvwprintw(win_panel, 7, 3, "%.*s", ancho_panel - 6, descripciones[seleccionado]);

        // 4. Barra inferior de controles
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

        delwin(win_header);
        delwin(win_menu);
        delwin(win_panel);
        delwin(win_footer);

        if (tecla == KEY_RESIZE) {
            continue;
        }

        if (tecla == KEY_UP) {
            seleccionado = (seleccionado == 0) ? total_opciones - 1 : seleccionado - 1;
            continue;
        }

        if (tecla == KEY_DOWN) {
            seleccionado = (seleccionado == total_opciones - 1) ? 0 : seleccionado + 1;
            continue;
        }

        if (tecla == '0' || tecla == 'q' || tecla == 'Q') {
            break;
        }

        int activar = 0;

        if (tecla >= '1' && tecla <= '9') {
            seleccionado = tecla - '1';
            activar = 1;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            if (seleccionado == 9) break; // Opcion 0. Salir, elegida con ENTER
            activar = 1;
        }

        if (!activar) {
            continue;
        }

        switch (seleccionado) {
            case 0: modulo_usuarios(); break;
            case 1: modulo_espacios(); break;
            case 2: modulo_clientes(); break;
            case 3: modulo_suscripciones(); break;
            case 4: modulo_pagos(); break;
            case 5: modulo_reportes(); break;
            case 6: modulo_configuracion(); break;
            case 7: modulo_horario(); break;
            case 8: modulo_auditoria(); break;
            default: break;
        }
    }
}

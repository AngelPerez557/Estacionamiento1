#include <ncurses.h>
#include <stdio.h>
#include <string.h>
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

// Opciones reservadas al rol Administrador (indices del arreglo "opciones").
// Operador: Espacios, Clientes, Suscripciones, Pagos y Reportes.
static int requiere_admin(int opcion) {
    return opcion == 0   // Usuarios
        || opcion == 6   // Configuracion
        || opcion == 7   // Horario
        || opcion == 8;  // Auditoria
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
        "Ctrl+N nuevo, E editar (clave/rol), D desactivar/reactivar.",
        "Ctrl+N: entrada (suscriptor o casual por hora). S: salida.",
        "Ctrl+N nuevo, E editar, D desactivar/reactivar.",
        "Ctrl+N: nueva o renovacion; cobra el precio del plan.",
        "Historial de cobros. Ctrl+N registra un cobro manual.",
        "Ingresos de hoy, semana, mes e historico; ocupacion.",
        "Espacios, tarifa casual y precios de los planes.",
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

        // Las ventanas se superponen 1 fila/columna para compartir el borde
        // (antes quedaban dos bordes pegados: "||").
        int alto_medio = filas - 4;          // de la fila 2 a la fila filas-3
        if (alto_medio < 18) alto_medio = 18;

        int ancho_menu = columnas * 32 / 100;
        if (ancho_menu < 26) ancho_menu = 26;
        if (ancho_menu > 40) ancho_menu = 40;
        int ancho_panel = columnas - ancho_menu;
        if (ancho_panel < 30) ancho_panel = 30;

        WINDOW *win_header = newwin(3, columnas, 0, 0);
        WINDOW *win_menu   = newwin(alto_medio, ancho_menu, 2, 0);
        WINDOW *win_panel  = newwin(alto_medio, ancho_panel + 1, 2, ancho_menu - 1);
        WINDOW *win_footer = newwin(3, columnas, 2 + alto_medio - 1, 0);

        // 1. Cabecera
        box(win_header, 0, 0);
        wattron(win_header, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_header, 1, 2, "%s", configuracion_nombre_sistema());
        wattroff(win_header, COLOR_PAIR(1) | A_BOLD);
        char sesion[48];
        snprintf(sesion, sizeof(sesion), "%s (%s)", usuario_actual(), usuario_rol_actual());
        mvwprintw(win_header, 1, columnas - (int)strlen(sesion) - 3, "%s", sesion);

        // 2. Lista de opciones (izquierda)
        box(win_menu, 0, 0);
        wattron(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_menu, 1, 2, "MENU DE OPCIONES");
        wattroff(win_menu, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_menu, 2, 1, ACS_HLINE, ancho_menu - 2);

        for (int i = 0; i < total_opciones; i++) {
            int bloqueada = requiere_admin(i) && !usuario_es_admin();
            attr_t estilo = (i == seleccionado) ? (UI_SELECCION) : (bloqueada ? A_DIM : A_NORMAL);
            wattron(win_menu, estilo);
            mvwprintw(win_menu, 4 + i, 2, " %-*s ", ancho_menu - 6, opciones[i]);
            if (bloqueada) mvwprintw(win_menu, 4 + i, ancho_menu - 6, "[A]");
            wattroff(win_menu, estilo);
        }

        // 3. Panel informativo (derecha)
        box(win_panel, 0, 0);
        wattron(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win_panel, 1, 3, "DETALLE DE LA OPCION");
        wattroff(win_panel, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win_panel, 2, 1, ACS_HLINE, ancho_panel - 1);

        wattron(win_panel, A_BOLD);
        mvwprintw(win_panel, 5, 3, "%s", opciones[seleccionado]);
        wattroff(win_panel, A_BOLD);

        mvwprintw(win_panel, 7, 3, "%.*s", ancho_panel - 6, descripciones[seleccionado]);

        if (requiere_admin(seleccionado)) {
            int permitido = usuario_es_admin();
            wattron(win_panel, permitido ? COLOR_PAIR(1) : (COLOR_PAIR(3) | A_BOLD));
            mvwprintw(win_panel, 9, 3, permitido ? "Acceso: solo Administrador."
                                                 : "Acceso restringido: requiere rol Administrador.");
            wattroff(win_panel, permitido ? COLOR_PAIR(1) : (COLOR_PAIR(3) | A_BOLD));
        }

        // 4. Barra inferior de controles
        box(win_footer, 0, 0);
        wattron(win_footer, COLOR_PAIR(3));
        mvwprintw(win_footer, 1, 2, "[Flechas] Mover   [ENTER] Seleccionar   [1-9] Acceso directo   [0/Q] Salir");
        wattroff(win_footer, COLOR_PAIR(3));

        // Uniones del marco: donde dos ventanas comparten borde se dibuja la "T"
        // correspondiente para que el marco se vea continuo.
        mvwaddch(win_menu, 0, 0, ACS_LTEE);
        mvwaddch(win_menu, 0, ancho_menu - 1, ACS_TTEE);
        mvwaddch(win_panel, 0, 0, ACS_TTEE);
        mvwaddch(win_panel, 0, ancho_panel, ACS_RTEE);
        mvwaddch(win_footer, 0, 0, ACS_LTEE);
        mvwaddch(win_footer, 0, ancho_menu - 1, ACS_BTEE);
        mvwaddch(win_footer, 0, columnas - 1, ACS_RTEE);

        refresh();
        wrefresh(win_header);
        wrefresh(win_menu);
        wrefresh(win_panel);
        wrefresh(win_footer);

        tecla = ui_leer_tecla(stdscr);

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

        if (requiere_admin(seleccionado) && !usuario_es_admin()) {
            char detalle[64];
            snprintf(detalle, sizeof(detalle), "Acceso denegado al modulo: %s", opciones[seleccionado] + 3);
            auditoria_registrar(usuario_actual(), detalle);
            ui_mensaje("ACCESO RESTRINGIDO", "Este modulo requiere el rol Administrador.");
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

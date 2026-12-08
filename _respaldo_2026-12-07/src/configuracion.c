#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "configuracion.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_CONFIG "configuracion.dat"

typedef struct {
    char nombre[40];
    int total_espacios;
    double tarifa_hora;
} Configuracion;

static Configuracion config = {"SISTEMA DE ESTACIONAMIENTO - GRUPO 5", 20, 15.0};
static int cargado = 0;

static void guardar_configuracion(void) {
    FILE *f = fopen(ARCHIVO_CONFIG, "w");
    if (!f) return;
    fprintf(f, "%s;%d;%.2f\n", config.nombre, config.total_espacios, config.tarifa_hora);
    fclose(f);
}

static void cargar_configuracion(void) {
    if (cargado) return;
    cargado = 1;

    FILE *f = fopen(ARCHIVO_CONFIG, "r");
    if (!f) {
        guardar_configuracion(); // primera ejecucion: deja los valores por defecto en disco
        return;
    }

    char linea[96];
    if (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        char *p = strtok(linea, ";");
        if (p) strncpy(config.nombre, p, sizeof(config.nombre) - 1);
        p = strtok(NULL, ";");
        if (p) config.total_espacios = atoi(p);
        p = strtok(NULL, ";");
        if (p) config.tarifa_hora = atof(p);
    }
    fclose(f);
}

int configuracion_total_espacios(void) {
    cargar_configuracion();
    return config.total_espacios;
}

double configuracion_tarifa_hora(void) {
    cargar_configuracion();
    return config.tarifa_hora;
}

const char *configuracion_nombre_sistema(void) {
    cargar_configuracion();
    return config.nombre;
}

void modulo_configuracion(void) {
    cargar_configuracion();

    char nombre[40];
    char espacios_txt[8];
    char tarifa_txt[12];

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        WINDOW *win = ui_ventana_centrada(15, 70);

        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "CONFIGURACION DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 68);

        mvwprintw(win, 4, 4, "Nombre del sistema  : %.32s", config.nombre);
        mvwprintw(win, 6, 4, "Cantidad de espacios: %d", config.total_espacios);
        mvwprintw(win, 8, 4, "Tarifa por hora (L.): %.2f", config.tarifa_hora);

        mvwhline(win, 11, 1, ACS_HLINE, 68);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 12, 3, "[ENTER] Editar valores   [ESC/Q] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int tecla = wgetch(win);

        if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            mvwprintw(win, 12, 3, "                                                  ");
            wattron(win, COLOR_PAIR(3));
            mvwprintw(win, 12, 3, "[ENTER] en un campo vacio = mantener valor actual");
            wattroff(win, COLOR_PAIR(3));
            wrefresh(win);

            ui_leer_campo(win, 4, 26, nombre, 32, 0);
            ui_leer_campo(win, 6, 26, espacios_txt, 6, 0);
            ui_leer_campo(win, 8, 26, tarifa_txt, 10, 0);

            int nuevos_espacios = atoi(espacios_txt);
            double nueva_tarifa = atof(tarifa_txt);

            if (strlen(nombre) > 0) strncpy(config.nombre, nombre, sizeof(config.nombre) - 1);
            if (nuevos_espacios > 0) config.total_espacios = nuevos_espacios;
            if (nueva_tarifa > 0) config.tarifa_hora = nueva_tarifa;

            guardar_configuracion();
            auditoria_registrar(usuario_actual(), "Configuracion del sistema actualizada");
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "configuracion.h"
#include "espacios.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_CONFIG "configuracion.dat"
#define MONTO_MAXIMO   99999.99

static const int   PLAN_MESES[TOTAL_PLANES]    = {1, 3, 5, 12};
static const char *PLAN_ETIQUETA[TOTAL_PLANES] = {"1 Mes", "3 Meses", "5 Meses", "12 Meses"};

typedef struct {
    char nombre[40];
    int total_espacios;
    double tarifa_hora;
    double precio_plan[TOTAL_PLANES];
} Configuracion;

// Valores por defecto (primera ejecucion o archivo de version anterior).
static Configuracion config = {"SISTEMA DE ESTACIONAMIENTO - GRUPO 5", 20, 15.0, {500.0, 1400.0, 2200.0, 5000.0}};
static int cargado = 0;

static void guardar_configuracion(void) {
    FILE *f = fopen(ARCHIVO_CONFIG, "w");
    if (!f) return;
    fprintf(f, "%s;%d;%.2f", config.nombre, config.total_espacios, config.tarifa_hora);
    for (int i = 0; i < TOTAL_PLANES; i++) fprintf(f, ";%.2f", config.precio_plan[i]);
    fprintf(f, "\n");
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

    char linea[160];
    if (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        char *p = strtok(linea, ";");
        if (p) snprintf(config.nombre, sizeof(config.nombre), "%s", p);
        p = strtok(NULL, ";");
        if (p) config.total_espacios = atoi(p);
        p = strtok(NULL, ";");
        if (p) config.tarifa_hora = atof(p);
        // Precios de planes: si el archivo es de la version anterior, quedan los de defecto.
        for (int i = 0; i < TOTAL_PLANES; i++) {
            p = strtok(NULL, ";");
            if (p && atof(p) > 0) config.precio_plan[i] = atof(p);
        }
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

int configuracion_plan_meses(int plan) {
    return (plan >= 0 && plan < TOTAL_PLANES) ? PLAN_MESES[plan] : 0;
}

const char *configuracion_plan_etiqueta(int plan) {
    return (plan >= 0 && plan < TOTAL_PLANES) ? PLAN_ETIQUETA[plan] : "";
}

double configuracion_plan_precio(int plan) {
    cargar_configuracion();
    return (plan >= 0 && plan < TOTAL_PLANES) ? config.precio_plan[plan] : 0.0;
}

// Convierte texto a entero exigiendo que TODO el texto sea numerico ("12abc" = invalido).
static int texto_a_entero(const char *texto, int *valor) {
    char *fin;
    long v = strtol(texto, &fin, 10);
    if (fin == texto || *fin != '\0') return 0;
    *valor = (int)v;
    return 1;
}

// Monto valido: numero completo, > 0, <= MONTO_MAXIMO y como maximo 2 decimales.
static int texto_a_monto(const char *texto, double *valor) {
    char *fin;
    double v = strtod(texto, &fin);
    if (fin == texto || *fin != '\0' || v <= 0 || v > MONTO_MAXIMO) return 0;
    const char *punto = strchr(texto, '.');
    if (punto && strlen(punto + 1) > 2) return 0;
    *valor = v;
    return 1;
}

static void dibujar(WINDOW *win) {
    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "CONFIGURACION DEL SISTEMA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 68);

    mvwprintw(win, 4, 4, "Nombre del sistema  : %.32s", config.nombre);
    mvwprintw(win, 5, 4, "Cantidad de espacios: %d", config.total_espacios);
    mvwprintw(win, 6, 4, "Tarifa casual (L./h): %.2f", config.tarifa_hora);

    wattron(win, A_BOLD);
    mvwprintw(win, 8, 4, "PRECIOS DE SUSCRIPCION (L.)");
    wattroff(win, A_BOLD);
    for (int i = 0; i < TOTAL_PLANES; i++) {
        mvwprintw(win, 9 + i, 4, "Plan %-15s: %.2f", PLAN_ETIQUETA[i], config.precio_plan[i]);
    }

    mvwhline(win, 14, 1, ACS_HLINE, 68);
}

void modulo_configuracion(void) {
    cargar_configuracion();

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        WINDOW *win = ui_ventana_centrada(17, 70);
        dibujar(win);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 15, 3, "[ENTER] Editar valores   [ESC/Q] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int tecla = ui_leer_tecla(win);

        if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            mvwprintw(win, 15, 3, "%-64s", "");
            wattron(win, COLOR_PAIR(3));
            mvwprintw(win, 15, 3, "Campo vacio = mantener valor   [ESC] Cancelar");
            wattroff(win, COLOR_PAIR(3));
            wrefresh(win);

            char nombre[40], espacios_txt[8], tarifa_txt[12], precio_txt[TOTAL_PLANES][12];
            int completo = ui_leer_campo(win, 4, 26, nombre, 32, 0)
                        && ui_leer_campo(win, 5, 26, espacios_txt, 6, 0)
                        && ui_leer_campo(win, 6, 26, tarifa_txt, 10, 0);
            for (int i = 0; completo && i < TOTAL_PLANES; i++) {
                completo = ui_leer_campo(win, 9 + i, 26, precio_txt[i], 10, 0);
            }

            if (completo) {
                // Se valida todo ANTES de modificar: o se aplica completo o nada.
                Configuracion nueva = config;
                int minimo = espacios_ultimo_ocupado();
                if (minimo < 1) minimo = 1;
                char error[80] = "";

                if (strlen(espacios_txt) > 0) {
                    if (!texto_a_entero(espacios_txt, &nueva.total_espacios) ||
                        nueva.total_espacios < 1 || nueva.total_espacios > ESPACIOS_MAX) {
                        snprintf(error, sizeof(error), "Espacios: escribe un numero entre 1 y %d.", ESPACIOS_MAX);
                    } else if (nueva.total_espacios < minimo) {
                        snprintf(error, sizeof(error), "Espacios: el espacio %d esta ocupado; minimo %d.", minimo, minimo);
                    }
                }
                if (!error[0] && strlen(tarifa_txt) > 0 && !texto_a_monto(tarifa_txt, &nueva.tarifa_hora)) {
                    snprintf(error, sizeof(error), "Tarifa: monto invalido (ej. 15 o 15.50).");
                }
                for (int i = 0; !error[0] && i < TOTAL_PLANES; i++) {
                    if (strlen(precio_txt[i]) > 0 && !texto_a_monto(precio_txt[i], &nueva.precio_plan[i])) {
                        snprintf(error, sizeof(error), "Precio del plan %s: monto invalido.", PLAN_ETIQUETA[i]);
                    }
                }

                if (error[0]) {
                    ui_mensaje("VALOR INVALIDO", error);
                } else {
                    if (strlen(nombre) > 0) snprintf(nueva.nombre, sizeof(nueva.nombre), "%s", nombre);
                    config = nueva;
                    guardar_configuracion();

                    char detalle[140];
                    snprintf(detalle, sizeof(detalle),
                             "Configuracion: %d espacios, tarifa L.%.2f, planes L.%.2f/%.2f/%.2f/%.2f",
                             config.total_espacios, config.tarifa_hora, config.precio_plan[0],
                             config.precio_plan[1], config.precio_plan[2], config.precio_plan[3]);
                    auditoria_registrar(usuario_actual(), detalle);
                }
            }
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "suscripciones.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_SUSCRIPCIONES "suscripciones.dat"
#define MAX_SUSCRIPCIONES      200

typedef struct {
    char identidad[20];
    char nombre[36];
    char tipo[12];
    char fecha_inicio[12];
    char fecha_fin[12];
} Suscripcion;

static Suscripcion suscripciones[MAX_SUSCRIPCIONES];
static int total = 0;
static int datos_cargados = 0;

static void guardar_en_archivo(const Suscripcion *s) {
    FILE *f = fopen(ARCHIVO_SUSCRIPCIONES, "a");
    if (!f) return;
    fprintf(f, "%s;%s;%s;%s;%s\n", s->identidad, s->nombre, s->tipo, s->fecha_inicio, s->fecha_fin);
    fclose(f);
}

static void cargar_suscripciones(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total = 0;

    FILE *f = fopen(ARCHIVO_SUSCRIPCIONES, "r");
    if (!f) return;

    char linea[120];
    while (total < MAX_SUSCRIPCIONES && fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '\0') continue;

        Suscripcion *s = &suscripciones[total];
        char *tok = strtok(linea, ";");
        strncpy(s->identidad, tok ? tok : "", sizeof(s->identidad) - 1);
        tok = strtok(NULL, ";");
        strncpy(s->nombre, tok ? tok : "", sizeof(s->nombre) - 1);
        tok = strtok(NULL, ";");
        strncpy(s->tipo, tok ? tok : "", sizeof(s->tipo) - 1);
        tok = strtok(NULL, ";");
        strncpy(s->fecha_inicio, tok ? tok : "", sizeof(s->fecha_inicio) - 1);
        tok = strtok(NULL, ";");
        strncpy(s->fecha_fin, tok ? tok : "", sizeof(s->fecha_fin) - 1);

        total++;
    }
    fclose(f);
}

int suscripciones_total(void) {
    cargar_suscripciones();
    return total;
}

static void calcular_fechas(const char *tipo, char *inicio, char *fin) {
    time_t ahora = time(NULL);
    struct tm t_inicio = *localtime(&ahora);
    strftime(inicio, 12, "%Y-%m-%d", &t_inicio);

    int dias = 30;
    if (strcmp(tipo, "Semanal") == 0) dias = 7;
    else if (strcmp(tipo, "Quincenal") == 0) dias = 15;

    time_t fin_epoch = ahora + (time_t)dias * 24 * 3600;
    struct tm t_fin = *localtime(&fin_epoch);
    strftime(fin, 12, "%Y-%m-%d", &t_fin);
}

static void formulario_nueva_suscripcion(WINDOW *win) {
    char identidad[20];
    char nombre[36];
    char tipo[12];

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "NUEVA SUSCRIPCION");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4, "No. Identidad       :");
    mvwprintw(win, 6, 4, "Nombre Completo     :");
    mvwprintw(win, 8, 4, "Tipo (S/Q/M)        :");
    mvwprintw(win, 9, 4, "  S=Semanal Q=Quincenal M=Mensual");

    mvwhline(win, 12, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 13, 3, "[ENTER] Siguiente campo / Guardar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_leer_campo(win, 4, 27, identidad, 15, 0);
    ui_leer_campo(win, 6, 27, nombre, 32, 0);

    char letra[2];
    ui_leer_campo(win, 8, 27, letra, 1, 1);

    if (strlen(identidad) == 0 || strlen(nombre) == 0) {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 11, 4, "Identidad y Nombre son obligatorios.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 13, 3, "Presiona cualquier tecla para volver al listado...");
        wrefresh(win);
        wgetch(win);
        return;
    }

    if (letra[0] == 'Q') strcpy(tipo, "Quincenal");
    else if (letra[0] == 'M') strcpy(tipo, "Mensual");
    else strcpy(tipo, "Semanal");

    if (total >= MAX_SUSCRIPCIONES) {
        mvwprintw(win, 11, 4, "Limite de suscripciones alcanzado.");
        wrefresh(win);
        wgetch(win);
        return;
    }

    Suscripcion *s = &suscripciones[total];
    strcpy(s->identidad, identidad);
    strcpy(s->nombre, nombre);
    strcpy(s->tipo, tipo);
    calcular_fechas(tipo, s->fecha_inicio, s->fecha_fin);
    total++;
    guardar_en_archivo(s);

    char detalle[100];
    snprintf(detalle, sizeof(detalle), "Suscripcion creada: %s - %s (hasta %s)", nombre, tipo, s->fecha_fin);
    auditoria_registrar(usuario_actual(), detalle);

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "SUSCRIPCION REGISTRADA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 4, 5, "Cliente : %s", nombre);
    mvwprintw(win, 6, 5, "Tipo    : %s", tipo);
    mvwprintw(win, 8, 5, "Vigencia: %s a %s", s->fecha_inicio, s->fecha_fin);
    mvwhline(win, 12, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 13, 3, "Presiona cualquier tecla para volver al listado...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    wgetch(win);
}

void modulo_suscripciones(void) {
    cargar_suscripciones();

    int inicio = 0;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        int filas, columnas;
        ui_dimensiones(&filas, &columnas);
        int alto = filas - 4;  if (alto < 19) alto = 19;
        int ancho = columnas - 8; if (ancho < 68) ancho = 68;

        WINDOW *win = ui_ventana_centrada(alto, ancho);
        int visibles = alto - 10; if (visibles < 3) visibles = 3;

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE SUSCRIPCIONES - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-22s %-11s %-12s %s", "NOMBRE", "TIPO", "INICIO", "VENCE");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total == 0) {
            mvwprintw(win, 6, 3, "No hay suscripciones registradas todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 5 + mostrados, 2, "%-22.22s %-11s %-12s %s",
                          suscripciones[i].nombre, suscripciones[i].tipo,
                          suscripciones[i].fecha_inicio, suscripciones[i].fecha_fin);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nueva suscripcion   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registradas: %d", total);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nueva_suscripcion(win);
        } else if (tecla == KEY_DOWN) {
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

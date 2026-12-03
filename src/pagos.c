#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "pagos.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_PAGOS "pagos.dat"
#define MAX_PAGOS      500

typedef struct {
    char placa[12];
    char concepto[40];
    double monto;
    char fecha[20];
} Pago;

static Pago pagos[MAX_PAGOS];
static int total_pagos = 0;
static int datos_cargados = 0;

static void obtener_fecha_actual(char *destino, size_t len) {
    time_t ahora = time(NULL);
    struct tm *t = localtime(&ahora);
    strftime(destino, len, "%Y-%m-%d %H:%M:%S", t);
}

static void guardar_pago_en_archivo(const Pago *p) {
    FILE *f = fopen(ARCHIVO_PAGOS, "a");
    if (!f) return;
    fprintf(f, "%s;%s;%.2f;%s\n", p->placa, p->concepto, p->monto, p->fecha);
    fclose(f);
}

static void cargar_pagos(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total_pagos = 0;

    FILE *f = fopen(ARCHIVO_PAGOS, "r");
    if (!f) return;

    char linea[120];
    while (total_pagos < MAX_PAGOS && fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '\0') continue;

        Pago *p = &pagos[total_pagos];
        char *tok = strtok(linea, ";");
        strncpy(p->placa, tok ? tok : "", sizeof(p->placa) - 1);
        tok = strtok(NULL, ";");
        strncpy(p->concepto, tok ? tok : "", sizeof(p->concepto) - 1);
        tok = strtok(NULL, ";");
        p->monto = tok ? atof(tok) : 0.0;
        tok = strtok(NULL, ";");
        strncpy(p->fecha, tok ? tok : "", sizeof(p->fecha) - 1);

        total_pagos++;
    }
    fclose(f);
}

void pagos_registrar(const char *placa, const char *concepto, double monto) {
    cargar_pagos();
    if (total_pagos >= MAX_PAGOS) return;

    Pago *p = &pagos[total_pagos];
    strncpy(p->placa, placa, sizeof(p->placa) - 1);
    p->placa[sizeof(p->placa) - 1] = '\0';
    strncpy(p->concepto, concepto, sizeof(p->concepto) - 1);
    p->concepto[sizeof(p->concepto) - 1] = '\0';
    p->monto = monto;
    obtener_fecha_actual(p->fecha, sizeof(p->fecha));
    total_pagos++;

    guardar_pago_en_archivo(p);
}

double pagos_total_recaudado(void) {
    cargar_pagos();
    double suma = 0.0;
    for (int i = 0; i < total_pagos; i++) suma += pagos[i].monto;
    return suma;
}

int pagos_total(void) {
    cargar_pagos();
    return total_pagos;
}

static void formulario_nuevo_pago(WINDOW *win) {
    char placa[12];
    char concepto[40];
    char monto_txt[12];

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "NUEVO COBRO MANUAL");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4, "Placa    :");
    mvwprintw(win, 6, 4, "Concepto :");
    mvwprintw(win, 8, 4, "Monto L. :");

    mvwhline(win, 11, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 12, 3, "[ENTER] Siguiente campo / Guardar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_leer_campo(win, 4, 15, placa, 10, 1);
    ui_leer_campo(win, 6, 15, concepto, 30, 0);
    ui_leer_campo(win, 8, 15, monto_txt, 10, 0);

    double monto = atof(monto_txt);
    if (strlen(placa) == 0 || monto <= 0) {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 10, 4, "Placa y monto (mayor a 0) son obligatorios.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 12, 3, "Presiona una tecla para volver al listado...");
        wrefresh(win);
        wgetch(win);
        return;
    }

    if (strlen(concepto) == 0) strcpy(concepto, "Cobro manual");
    pagos_registrar(placa, concepto, monto);

    char detalle[80];
    snprintf(detalle, sizeof(detalle), "Pago registrado: %s - L.%.2f (%s)", placa, monto, concepto);
    auditoria_registrar(usuario_actual(), detalle);

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "PAGO REGISTRADO CORRECTAMENTE");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 5, 5, "Placa    : %s", placa);
    mvwprintw(win, 7, 5, "Concepto : %s", concepto);
    mvwprintw(win, 9, 5, "Monto    : L. %.2f", monto);
    mvwhline(win, 11, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 12, 3, "Presiona cualquier tecla para volver al listado...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    wgetch(win);
}

void modulo_pagos(void) {
    cargar_pagos();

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
        mvwprintw(win, 1, 3, "MODULO DE PAGOS - HISTORIAL DE COBROS");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-12s %-22s %-10s %s", "PLACA", "CONCEPTO", "MONTO", "FECHA");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total_pagos == 0) {
            mvwprintw(win, 6, 3, "Aun no hay pagos registrados.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total_pagos && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 5 + mostrados, 2, "%-12.12s %-22.22s L.%-8.2f %s",
                          pagos[i].placa, pagos[i].concepto, pagos[i].monto, pagos[i].fecha);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo cobro manual   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total recaudado: L. %.2f (%d cobros)", pagos_total_recaudado(), total_pagos);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nuevo_pago(win);
        } else if (tecla == KEY_DOWN) {
            if (inicio + visibles < total_pagos) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

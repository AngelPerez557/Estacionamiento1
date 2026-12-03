#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "espacios.h"
#include "configuracion.h"
#include "pagos.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_ESPACIOS "espacios.dat"
#define MAX_ESPACIOS       200

typedef struct {
    int numero;
    int ocupado;
    char placa[12];
    time_t entrada;
} Espacio;

static Espacio espacios[MAX_ESPACIOS];
static int total = 0;
static int inicializado = 0;

static void guardar_todos_espacios(void) {
    FILE *f = fopen(ARCHIVO_ESPACIOS, "w");
    if (!f) return;
    for (int i = 0; i < total; i++) {
        fprintf(f, "%d;%d;%s;%ld\n", espacios[i].numero, espacios[i].ocupado,
                espacios[i].placa, (long)espacios[i].entrada);
    }
    fclose(f);
}

static void inicializar_espacios(void) {
    if (inicializado) return;
    inicializado = 1;

    total = configuracion_total_espacios();
    if (total > MAX_ESPACIOS) total = MAX_ESPACIOS;
    if (total < 1) total = 1;

    for (int i = 0; i < total; i++) {
        espacios[i].numero = i + 1;
        espacios[i].ocupado = 0;
        espacios[i].placa[0] = '\0';
        espacios[i].entrada = 0;
    }

    FILE *f = fopen(ARCHIVO_ESPACIOS, "r");
    if (!f) return;

    char linea[64];
    while (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        char *tok = strtok(linea, ";");
        if (!tok) continue;
        int numero = atoi(tok);
        if (numero < 1 || numero > total) continue;

        Espacio *e = &espacios[numero - 1];
        tok = strtok(NULL, ";");
        e->ocupado = tok ? atoi(tok) : 0;
        tok = strtok(NULL, ";");
        strncpy(e->placa, tok ? tok : "", sizeof(e->placa) - 1);
        tok = strtok(NULL, ";");
        e->entrada = tok ? (time_t)atol(tok) : 0;
    }
    fclose(f);
}

int espacios_total(void) {
    inicializar_espacios();
    return total;
}

int espacios_ocupados(void) {
    inicializar_espacios();
    int n = 0;
    for (int i = 0; i < total; i++) if (espacios[i].ocupado) n++;
    return n;
}

int espacios_libres(void) {
    return espacios_total() - espacios_ocupados();
}

static void formulario_entrada(WINDOW *win) {
    int libre = -1;
    for (int i = 0; i < total; i++) {
        if (!espacios[i].ocupado) { libre = i; break; }
    }

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "REGISTRAR ENTRADA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 56);

    if (libre == -1) {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 4, 4, "No hay espacios libres en este momento.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 6, 3, "Presiona cualquier tecla para volver...");
        wrefresh(win);
        wgetch(win);
        return;
    }

    char placa[12];
    mvwprintw(win, 4, 4, "Espacio asignado: %d", espacios[libre].numero);
    mvwprintw(win, 6, 4, "Placa del vehiculo:");
    mvwhline(win, 9, 1, ACS_HLINE, 56);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 10, 3, "[ENTER] Registrar entrada");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_leer_campo(win, 6, 24, placa, 10, 1);

    if (strlen(placa) == 0) {
        return; // Cancelado
    }

    espacios[libre].ocupado = 1;
    strcpy(espacios[libre].placa, placa);
    espacios[libre].entrada = time(NULL);
    guardar_todos_espacios();

    char detalle[64];
    snprintf(detalle, sizeof(detalle), "Entrada registrada: %s en espacio %d", placa, espacios[libre].numero);
    auditoria_registrar(usuario_actual(), detalle);

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "ENTRADA REGISTRADA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 56);
    mvwprintw(win, 4, 4, "Espacio : %d", espacios[libre].numero);
    mvwprintw(win, 6, 4, "Placa   : %s", placa);
    mvwhline(win, 9, 1, ACS_HLINE, 56);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 10, 3, "Presiona cualquier tecla para volver al listado...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    wgetch(win);
}

static void formulario_salida(WINDOW *win, int indice) {
    Espacio *e = &espacios[indice];
    double segundos = difftime(time(NULL), e->entrada);
    int horas = (int)ceil(segundos / 3600.0);
    if (horas < 1) horas = 1;
    double cobro = horas * configuracion_tarifa_hora();

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "REGISTRAR SALIDA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 56);

    mvwprintw(win, 4, 4, "Espacio      : %d", e->numero);
    mvwprintw(win, 6, 4, "Placa        : %s", e->placa);
    mvwprintw(win, 8, 4, "Tiempo       : %d hora(s)", horas);
    mvwprintw(win, 10, 4, "Total a pagar: L. %.2f", cobro);

    mvwhline(win, 13, 1, ACS_HLINE, 56);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 14, 3, "[ENTER] Confirmar salida y cobro   [Otra tecla] Cancelar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    int tecla = wgetch(win);
    if (tecla != 10 && tecla != 13 && tecla != KEY_ENTER) {
        return;
    }

    char concepto[48];
    snprintf(concepto, sizeof(concepto), "Cobro por estacionamiento (%d h)", horas);
    pagos_registrar(e->placa, concepto, cobro);

    char detalle[80];
    snprintf(detalle, sizeof(detalle), "Salida registrada: %s, espacio %d, L.%.2f", e->placa, e->numero, cobro);
    auditoria_registrar(usuario_actual(), detalle);

    e->ocupado = 0;
    e->placa[0] = '\0';
    e->entrada = 0;
    guardar_todos_espacios();

    mvwprintw(win, 14, 3, "                                                      ");
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 14, 3, "Salida registrada. Presiona una tecla para continuar...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    wgetch(win);
}

void modulo_espacios(void) {
    inicializar_espacios();

    int inicio = 0;
    int seleccion = 0;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        int filas, columnas;
        ui_dimensiones(&filas, &columnas);
        int alto = filas - 4;  if (alto < 19) alto = 19;
        int ancho = columnas - 8; if (ancho < 68) ancho = 68;

        WINDOW *win = ui_ventana_centrada(alto, ancho);
        int visibles = alto - 10; if (visibles < 3) visibles = 3;

        if (seleccion < inicio) inicio = seleccion;
        if (seleccion >= inicio + visibles) inicio = seleccion - visibles + 1;

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE ESPACIOS - ENTRADAS Y SALIDAS");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-10s %-12s %-10s %s", "ESPACIO", "ESTADO", "PLACA", "DESDE");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        int mostrados = 0;
        for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
            char desde[20] = "";
            if (espacios[i].ocupado) {
                struct tm *t = localtime(&espacios[i].entrada);
                strftime(desde, sizeof(desde), "%H:%M", t);
            }

            char linea[96];
            snprintf(linea, sizeof(linea), "%-10d %-12s %-10s %s",
                     espacios[i].numero, espacios[i].ocupado ? "OCUPADO" : "Libre",
                     espacios[i].ocupado ? espacios[i].placa : "-", desde);

            if (i == seleccion) {
                wattron(win, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(win, 5 + mostrados, 2, "%-*s", ancho - 4, linea);
                wattroff(win, COLOR_PAIR(2) | A_BOLD);
            } else if (espacios[i].ocupado) {
                wattron(win, COLOR_PAIR(3));
                mvwprintw(win, 5 + mostrados, 2, "%s", linea);
                wattroff(win, COLOR_PAIR(3));
            } else {
                mvwprintw(win, 5 + mostrados, 2, "%s", linea);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nueva entrada   [S] Registrar salida   [Flechas] Mover");
        mvwprintw(win, alto - 2, 3, "Libres: %d   Ocupados: %d   Total: %d   [ESC/Q] Volver",
                  espacios_libres(), espacios_ocupados(), total);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_entrada(win);
        } else if ((tecla == 's' || tecla == 'S') && espacios[seleccion].ocupado) {
            formulario_salida(win, seleccion);
        } else if (tecla == KEY_DOWN) {
            if (seleccion < total - 1) seleccion++;
        } else if (tecla == KEY_UP) {
            if (seleccion > 0) seleccion--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

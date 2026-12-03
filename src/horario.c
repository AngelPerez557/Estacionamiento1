#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include "horario.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_HORARIO "horario.dat"
#define MAX_TURNOS        100

typedef struct {
    char dia[12];
    char turno[10];
    char encargado[30];
    char hora_inicio[6];
    char hora_fin[6];
} Turno;

static Turno turnos[MAX_TURNOS];
static int total = 0;
static int datos_cargados = 0;

static void guardar_en_archivo(const Turno *t) {
    FILE *f = fopen(ARCHIVO_HORARIO, "a");
    if (!f) return;
    fprintf(f, "%s;%s;%s;%s;%s\n", t->dia, t->turno, t->encargado, t->hora_inicio, t->hora_fin);
    fclose(f);
}

static void cargar_horario(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total = 0;

    FILE *f = fopen(ARCHIVO_HORARIO, "r");
    if (!f) return;

    char linea[100];
    while (total < MAX_TURNOS && fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '\0') continue;

        Turno *t = &turnos[total];
        char *tok = strtok(linea, ";");
        strncpy(t->dia, tok ? tok : "", sizeof(t->dia) - 1);
        tok = strtok(NULL, ";");
        strncpy(t->turno, tok ? tok : "", sizeof(t->turno) - 1);
        tok = strtok(NULL, ";");
        strncpy(t->encargado, tok ? tok : "", sizeof(t->encargado) - 1);
        tok = strtok(NULL, ";");
        strncpy(t->hora_inicio, tok ? tok : "", sizeof(t->hora_inicio) - 1);
        tok = strtok(NULL, ";");
        strncpy(t->hora_fin, tok ? tok : "", sizeof(t->hora_fin) - 1);

        total++;
    }
    fclose(f);
}

static void formulario_nuevo_turno(WINDOW *win) {
    char dia[12], turno[10], encargado[30], hora_inicio[6], hora_fin[6];

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "NUEVO TURNO");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4,  "Dia (ej. Lunes)    :");
    mvwprintw(win, 6, 4,  "Turno              :");
    mvwprintw(win, 8, 4,  "Encargado          :");
    mvwprintw(win, 10, 4, "Hora inicio (HH:MM):");
    mvwprintw(win, 12, 4, "Hora fin    (HH:MM):");

    mvwhline(win, 15, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 16, 3, "[ENTER] Siguiente campo / Guardar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_leer_campo(win, 4,  25, dia, 11, 0);
    ui_leer_campo(win, 6,  25, turno, 9, 0);
    ui_leer_campo(win, 8,  25, encargado, 28, 0);
    ui_leer_campo(win, 10, 25, hora_inicio, 5, 0);
    ui_leer_campo(win, 12, 25, hora_fin, 5, 0);

    if (strlen(dia) == 0 || strlen(turno) == 0 || strlen(encargado) == 0) {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 14, 4, "Dia, Turno y Encargado son obligatorios.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 16, 3, "Presiona cualquier tecla para volver al listado...");
        wrefresh(win);
        wgetch(win);
        return;
    }

    if (total >= MAX_TURNOS) {
        mvwprintw(win, 14, 4, "Limite de turnos alcanzado.");
        wrefresh(win);
        wgetch(win);
        return;
    }

    Turno *t = &turnos[total];
    strcpy(t->dia, dia);
    strcpy(t->turno, turno);
    strcpy(t->encargado, encargado);
    strcpy(t->hora_inicio, hora_inicio);
    strcpy(t->hora_fin, hora_fin);
    total++;
    guardar_en_archivo(t);

    char detalle[96];
    snprintf(detalle, sizeof(detalle), "Turno agregado: %s %s - %s", dia, turno, encargado);
    auditoria_registrar(usuario_actual(), detalle);
}

void modulo_horario(void) {
    cargar_horario();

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
        mvwprintw(win, 1, 3, "MODULO DE HORARIO - TURNOS DE OPERADORES");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-10s %-8s %-20s %-6s %s", "DIA", "TURNO", "ENCARGADO", "INICIO", "FIN");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total == 0) {
            mvwprintw(win, 6, 3, "No hay turnos registrados todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 5 + mostrados, 2, "%-10.10s %-8.8s %-20.20s %-6s %s",
                          turnos[i].dia, turnos[i].turno, turnos[i].encargado,
                          turnos[i].hora_inicio, turnos[i].hora_fin);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo turno   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registrados: %d", total);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nuevo_turno(win);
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

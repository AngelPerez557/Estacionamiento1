#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include "horario.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_HORARIO "horario.dat"
#define TOTAL_DIAS 7
#define MAX_USUARIOS_UI 10

static const char *DIAS[TOTAL_DIAS] = {
    "Lunes", "Martes", "Miercoles", "Jueves", "Viernes", "Sabado", "Domingo"
};

static char asignado[TOTAL_DIAS][21];
static int datos_cargados = 0;

static void guardar_horario(void) {
    FILE *f = fopen(ARCHIVO_HORARIO, "w");
    if (!f) return;
    for (int i = 0; i < TOTAL_DIAS; i++) {
        fprintf(f, "%s;%s\n", DIAS[i], asignado[i]);
    }
    fclose(f);
}

static void cargar_horario(void) {
    if (datos_cargados) return;
    datos_cargados = 1;

    for (int i = 0; i < TOTAL_DIAS; i++) asignado[i][0] = '\0';

    FILE *f = fopen(ARCHIVO_HORARIO, "r");
    if (!f) return;

    char linea[64];
    while (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        char *dia = strtok(linea, ";");
        char *usuario = strtok(NULL, ";");
        if (!dia) continue;

        for (int i = 0; i < TOTAL_DIAS; i++) {
            if (strcmp(dia, DIAS[i]) == 0) {
                strncpy(asignado[i], usuario ? usuario : "", sizeof(asignado[i]) - 1);
                break;
            }
        }
    }
    fclose(f);
}

// Ventana emergente para elegir un usuario real del sistema (o dejar el dia sin asignar).
// Devuelve 1 si se confirmo una seleccion (resultado puede quedar vacio = "Sin asignar"),
// o 0 si se cancelo con ESC.
static int elegir_usuario(char *resultado, int max_len) {
    char nombres[MAX_USUARIOS_UI][21];
    int total_u = usuarios_listar(nombres, MAX_USUARIOS_UI);
    int total_opciones = total_u + 1; // +1 = "(Sin asignar)"
    int sel = 0;
    int confirmado = 0;
    int tecla;

    while (1) {
        WINDOW *pop = ui_ventana_centrada(total_opciones + 5, 40);

        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "SELECCIONA UN USUARIO");
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 38);

        for (int i = 0; i < total_opciones; i++) {
            const char *texto = (i == 0) ? "(Sin asignar)" : nombres[i - 1];
            if (i == sel) {
                wattron(pop, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(pop, 3 + i, 2, " %-34s ", texto);
                wattroff(pop, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(pop, 3 + i, 2, " %-34s ", texto);
            }
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, total_opciones + 3, 2, "[ENTER] Elegir   [ESC] Cancelar");
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        tecla = wgetch(pop);
        delwin(pop);

        if (tecla == KEY_UP) {
            sel = (sel == 0) ? total_opciones - 1 : sel - 1;
        } else if (tecla == KEY_DOWN) {
            sel = (sel == total_opciones - 1) ? 0 : sel + 1;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            confirmado = 1;
            break;
        } else if (tecla == TECLA_ESC) {
            confirmado = 0;
            break;
        }
    }

    if (confirmado) {
        if (sel == 0) {
            resultado[0] = '\0';
        } else {
            strncpy(resultado, nombres[sel - 1], max_len - 1);
            resultado[max_len - 1] = '\0';
        }
    }

    return confirmado;
}

void modulo_horario(void) {
    cargar_horario();

    int seleccion = 0;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;

        int filas, columnas;
        ui_dimensiones(&filas, &columnas);
        int alto = filas - 4;  if (alto < 19) alto = 19;
        int ancho = columnas - 8; if (ancho < 68) ancho = 68;

        WINDOW *win = ui_ventana_centrada(alto, ancho);

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE HORARIO - UN USUARIO POR DIA COMPLETO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-12s %s", "DIA", "USUARIO ASIGNADO");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        for (int i = 0; i < TOTAL_DIAS; i++) {
            const char *usuario = (asignado[i][0] != '\0') ? asignado[i] : "(Sin asignar)";
            if (i == seleccion) {
                wattron(win, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(win, 5 + i, 2, " %-12s %-20s ", DIAS[i], usuario);
                wattroff(win, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(win, 5 + i, 2, " %-12s %-20s ", DIAS[i], usuario);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[E] Asignar/Cambiar usuario   [Flechas] Mover   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Cada dia completo lo cubre un solo usuario (sin fraccionar).");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if ((tecla == 'e' || tecla == 'E')) {
            char nuevo[21];
            if (elegir_usuario(nuevo, sizeof(nuevo))) {
                strcpy(asignado[seleccion], nuevo);
                guardar_horario();

                char detalle[64];
                if (nuevo[0] != '\0') {
                    snprintf(detalle, sizeof(detalle), "Horario: %s asignado a %s", DIAS[seleccion], nuevo);
                } else {
                    snprintf(detalle, sizeof(detalle), "Horario: %s quedo sin asignar", DIAS[seleccion]);
                }
                auditoria_registrar(usuario_actual(), detalle);
            }
        } else if (tecla == KEY_DOWN) {
            if (seleccion < TOTAL_DIAS - 1) seleccion++;
        } else if (tecla == KEY_UP) {
            if (seleccion > 0) seleccion--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

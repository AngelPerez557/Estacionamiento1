#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "clientes.h"
#include "usuarios.h"
#include "auditoria.h"

#define ARCHIVO_CLIENTES "clientes.dat"
#define MAX_CLIENTES      200
#define CTRLN              14   // Ctrl+N

typedef struct {
    char identidad[20];
    char nombre[36];
    char telefono[16];
    char placa[12];
    char vehiculo[26];
} Cliente;

static Cliente clientes[MAX_CLIENTES];
static int total_clientes = 0;
static int datos_cargados = 0;

static void guardar_cliente_en_archivo(const Cliente *c) {
    FILE *f = fopen(ARCHIVO_CLIENTES, "a");
    if (!f) return;
    fprintf(f, "%s;%s;%s;%s;%s\n", c->identidad, c->nombre, c->telefono, c->placa, c->vehiculo);
    fclose(f);
}

static void cargar_clientes(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total_clientes = 0;

    FILE *f = fopen(ARCHIVO_CLIENTES, "r");
    if (!f) return;

    char linea[160];
    while (total_clientes < MAX_CLIENTES && fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '\0') continue;

        Cliente *c = &clientes[total_clientes];
        char *p = strtok(linea, ";");
        strncpy(c->identidad, p ? p : "", sizeof(c->identidad) - 1);
        p = strtok(NULL, ";");
        strncpy(c->nombre, p ? p : "", sizeof(c->nombre) - 1);
        p = strtok(NULL, ";");
        strncpy(c->telefono, p ? p : "", sizeof(c->telefono) - 1);
        p = strtok(NULL, ";");
        strncpy(c->placa, p ? p : "", sizeof(c->placa) - 1);
        p = strtok(NULL, ";");
        strncpy(c->vehiculo, p ? p : "", sizeof(c->vehiculo) - 1);

        total_clientes++;
    }
    fclose(f);
}

// Funcion auxiliar para leer texto dentro de una caja dibujada
static void leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int mayusculas) {
    int pos = 0;
    int ch;

    memset(buffer, 0, max_len + 1);
    curs_set(1);

    // Pintar fondo del campo de texto
    wattron(win, COLOR_PAIR(2));
    for (int i = 0; i < max_len; i++) {
        mvwaddch(win, y, x + i, ' ');
    }
    wmove(win, y, x);
    wrefresh(win);

    while (1) {
        ch = wgetch(win);

        if (ch == 10 || ch == 13 || ch == KEY_ENTER) {
            break;
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                mvwaddch(win, y, x + pos, ' ');
                wmove(win, y, x + pos);
                wrefresh(win);
            }
        } else if (isprint(ch) && pos < max_len) {
            char c = mayusculas ? (char)toupper(ch) : (char)ch;
            buffer[pos++] = c;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos - 1, c);
            wrefresh(win);
        }
    }

    wattroff(win, COLOR_PAIR(2));
    curs_set(0);
}

static void formulario_nuevo_cliente(WINDOW *win) {
    char identidad[20];
    char nombre[36];
    char telefono[16];
    char placa[12];
    char vehiculo[26];

    while (1) {
        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "NUEVO CLIENTE");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4,  "No. Identidad  :");
        mvwprintw(win, 6, 4,  "Nombre Completo:");
        mvwprintw(win, 8, 4,  "Telefono       :");
        mvwprintw(win, 10, 4, "Placa Vehiculo :");
        mvwprintw(win, 12, 4, "Marca / Color  :");

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[ENTER] Siguiente campo / Guardar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        // Captura secuencial de cada campo
        leer_campo(win, 4,  22, identidad, 15, 0);
        leer_campo(win, 6,  22, nombre,    32, 0);
        leer_campo(win, 8,  22, telefono,  12, 0);
        leer_campo(win, 10, 22, placa,     10, 1); // Fuerza mayusculas en placa
        leer_campo(win, 12, 22, vehiculo,  22, 0);

        // Validar campos obligatorios
        if (strlen(identidad) == 0 || strlen(nombre) == 0 || strlen(placa) == 0) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 14, 4, "Error: Identidad, Nombre y Placa son obligatorios.");
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 16, 3, "Presiona una tecla para intentar de nuevo (ESC para salir)...");
            wrefresh(win);

            int op = wgetch(win);
            if (op == 27) return; // Tecla ESC
            continue;
        }

        if (total_clientes >= MAX_CLIENTES) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 14, 4, "Limite de clientes alcanzado.");
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 16, 3, "Presiona cualquier tecla para volver al listado...");
            wrefresh(win);
            wgetch(win);
            return;
        }

        Cliente *c = &clientes[total_clientes];
        strcpy(c->identidad, identidad);
        strcpy(c->nombre, nombre);
        strcpy(c->telefono, telefono);
        strcpy(c->placa, placa);
        strcpy(c->vehiculo, vehiculo);
        total_clientes++;
        guardar_cliente_en_archivo(c);

        char detalle[80];
        snprintf(detalle, sizeof(detalle), "Cliente registrado: %s (%s)", nombre, placa);
        auditoria_registrar(usuario_actual(), detalle);

        // Mostrar resumen del registro capturado
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "CLIENTE REGISTRADO CORRECTAMENTE");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4,  5, "Identidad : %s", identidad);
        mvwprintw(win, 6,  5, "Nombre    : %s", nombre);
        mvwprintw(win, 8,  5, "Telefono  : %s", strlen(telefono) > 0 ? telefono : "N/A");
        mvwprintw(win, 10, 5, "Placa     : %s", placa);
        mvwprintw(win, 12, 5, "Vehiculo  : %s", strlen(vehiculo) > 0 ? vehiculo : "N/A");

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[N] Registrar otro cliente   |   [Otra tecla] Volver al listado");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int seguir = wgetch(win);
        if (seguir != 'n' && seguir != 'N') {
            return;
        }
    }
}

void modulo_clientes(void) {
    cargar_clientes();

    WINDOW *win = newwin(19, 68, 2, 6);
    keypad(win, TRUE);
    int inicio = 0;
    int visibles = 10;
    int tecla;

    while (1) {
        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE CLIENTES - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-14s %-22s %-10s %s", "IDENTIDAD", "NOMBRE", "PLACA", "VEHICULO");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, 66);

        if (total_clientes == 0) {
            mvwprintw(win, 6, 3, "No hay clientes registrados todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total_clientes && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 5 + mostrados, 2, "%-14.14s %-22.22s %-10s %.20s",
                          clientes[i].identidad, clientes[i].nombre,
                          clientes[i].placa, clientes[i].vehiculo);
            }
        }

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[Ctrl+N] Nuevo cliente   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, 17, 3, "Total registrados: %d", total_clientes);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nuevo_cliente(win);
        } else if (tecla == KEY_DOWN) {
            if (inicio + visibles < total_clientes) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        } else if (tecla == 27 || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }

    delwin(win);
}

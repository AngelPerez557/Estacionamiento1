#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include "clientes.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_CLIENTES "clientes.dat"
#define MAX_CLIENTES      200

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

int clientes_total(void) {
    cargar_clientes();
    return total_clientes;
}

int clientes_listar(ClienteResumen *destino, int max) {
    cargar_clientes();
    int n = (total_clientes < max) ? total_clientes : max;
    for (int i = 0; i < n; i++) {
        strncpy(destino[i].identidad, clientes[i].identidad, sizeof(destino[i].identidad) - 1);
        destino[i].identidad[sizeof(destino[i].identidad) - 1] = '\0';
        strncpy(destino[i].nombre, clientes[i].nombre, sizeof(destino[i].nombre) - 1);
        destino[i].nombre[sizeof(destino[i].nombre) - 1] = '\0';
        strncpy(destino[i].placa, clientes[i].placa, sizeof(destino[i].placa) - 1);
        destino[i].placa[sizeof(destino[i].placa) - 1] = '\0';
    }
    return n;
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

        ui_leer_campo(win, 4,  22, identidad, 15, 0);
        ui_leer_campo(win, 6,  22, nombre,    32, 0);
        ui_leer_campo(win, 8,  22, telefono,  12, 0);
        ui_leer_campo(win, 10, 22, placa,     10, 1); // Fuerza mayusculas en placa
        ui_leer_campo(win, 12, 22, vehiculo,  22, 0);

        if (strlen(identidad) == 0 || strlen(nombre) == 0 || strlen(placa) == 0) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 14, 4, "Error: Identidad, Nombre y Placa son obligatorios.");
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 16, 3, "Presiona una tecla para intentar de nuevo (ESC para salir)...");
            wrefresh(win);

            int op = wgetch(win);
            if (op == TECLA_ESC) return;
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
        mvwprintw(win, 1, 3, "MODULO DE CLIENTES - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-14s %-22s %-10s %s", "IDENTIDAD", "NOMBRE", "PLACA", "VEHICULO");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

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

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo cliente   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registrados: %d", total_clientes);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nuevo_cliente(win);
        } else if (tecla == KEY_DOWN) {
            if (inicio + visibles < total_clientes) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

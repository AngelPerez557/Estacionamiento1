#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include "pagos.h"
#include "suscripciones.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_PAGOS      "pagos.dat"
#define MAX_PAGOS           500
#define MAX_SUSCRIPCIONES_UI 200

typedef struct {
    char identidad[20];
    char nombre[36];
    char tipo[12];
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
    fprintf(f, "%s;%s;%s;%.2f;%s\n", p->identidad, p->nombre, p->tipo, p->monto, p->fecha);
    fclose(f);
}

static void cargar_pagos(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total_pagos = 0;

    FILE *f = fopen(ARCHIVO_PAGOS, "r");
    if (!f) return;

    char linea[140];
    while (total_pagos < MAX_PAGOS && fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '\0') continue;

        Pago *p = &pagos[total_pagos];
        char *tok = strtok(linea, ";");
        strncpy(p->identidad, tok ? tok : "", sizeof(p->identidad) - 1);
        tok = strtok(NULL, ";");
        strncpy(p->nombre, tok ? tok : "", sizeof(p->nombre) - 1);
        tok = strtok(NULL, ";");
        strncpy(p->tipo, tok ? tok : "", sizeof(p->tipo) - 1);
        tok = strtok(NULL, ";");
        p->monto = tok ? atof(tok) : 0.0;
        tok = strtok(NULL, ";");
        strncpy(p->fecha, tok ? tok : "", sizeof(p->fecha) - 1);

        total_pagos++;
    }
    fclose(f);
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

static int texto_contiene(const char *texto, const char *buscado) {
    if (buscado[0] == '\0') return 1;

    char t[64], b[64];
    int i;
    for (i = 0; texto[i] && i < 63; i++) t[i] = (char)tolower((unsigned char)texto[i]);
    t[i] = '\0';
    for (i = 0; buscado[i] && i < 63; i++) b[i] = (char)tolower((unsigned char)buscado[i]);
    b[i] = '\0';

    return strstr(t, b) != NULL;
}

// Buscador de suscripciones activas a las que se les quiere cobrar un pago.
// Devuelve 1 si se eligio una (copiada en destino), 0 si se cancelo.
static int elegir_suscripcion(SuscripcionResumen *destino) {
    static SuscripcionResumen lista[MAX_SUSCRIPCIONES_UI];
    int total_s = suscripciones_listar(lista, MAX_SUSCRIPCIONES_UI);

    if (total_s == 0) {
        WINDOW *aviso = ui_ventana_centrada(7, 58);
        werase(aviso);
        box(aviso, 0, 0);
        wattron(aviso, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(aviso, 2, 3, "Primero registra una suscripcion (modulo Suscripciones).");
        wattroff(aviso, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(aviso, 4, 3, "Presiona cualquier tecla para volver...");
        wrefresh(aviso);
        wgetch(aviso);
        delwin(aviso);
        return 0;
    }

    char filtro[32] = "";
    int indices[MAX_SUSCRIPCIONES_UI];
    int total_filtrado = 0;
    int sel = 0;
    int tecla;
    int confirmado = 0;

    while (1) {
        total_filtrado = 0;
        for (int i = 0; i < total_s; i++) {
            if (texto_contiene(lista[i].nombre, filtro) || texto_contiene(lista[i].identidad, filtro)) {
                indices[total_filtrado++] = i;
            }
        }
        if (sel >= total_filtrado) sel = (total_filtrado > 0) ? total_filtrado - 1 : 0;

        int visibles = 10;
        WINDOW *pop = ui_ventana_centrada(visibles + 7, 62);

        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "BUSCAR SUSCRIPCION A COBRAR");
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 60);

        mvwprintw(pop, 3, 2, "Buscar: %s_", filtro);

        for (int i = 0; i < total_filtrado && i < visibles; i++) {
            SuscripcionResumen *s = &lista[indices[i]];
            char linea[72];
            snprintf(linea, sizeof(linea), "%-22.22s %-11s vence %s", s->nombre, s->tipo, s->fecha_fin);
            if (i == sel) {
                wattron(pop, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(pop, 5 + i, 2, "%-58s", linea);
                wattroff(pop, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(pop, 5 + i, 2, "%s", linea);
            }
        }
        if (total_filtrado == 0) {
            mvwprintw(pop, 5, 2, "Sin coincidencias.");
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, visibles + 5, 2, "[Flechas] Mover [ENTER] Elegir [ESC] Cancelar");
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        tecla = wgetch(pop);
        delwin(pop);

        if (tecla == KEY_UP) {
            if (sel > 0) sel--;
        } else if (tecla == KEY_DOWN) {
            if (sel < total_filtrado - 1) sel++;
        } else if (tecla == KEY_BACKSPACE || tecla == 127 || tecla == 8) {
            size_t len = strlen(filtro);
            if (len > 0) filtro[len - 1] = '\0';
            sel = 0;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            if (total_filtrado > 0) confirmado = 1;
            break;
        } else if (tecla == TECLA_ESC) {
            confirmado = 0;
            break;
        } else if (isprint(tecla) && strlen(filtro) < sizeof(filtro) - 1) {
            size_t len = strlen(filtro);
            filtro[len] = (char)tecla;
            filtro[len + 1] = '\0';
            sel = 0;
        }
    }

    if (confirmado) {
        *destino = lista[indices[sel]];
    }

    return confirmado;
}

static void formulario_nuevo_pago(WINDOW *win) {
    SuscripcionResumen s;
    if (!elegir_suscripcion(&s)) {
        return;
    }

    char monto_txt[12];

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "PAGO DE SUSCRIPCION");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4, "Cliente      : %s", s.nombre);
    mvwprintw(win, 6, 4, "Suscripcion  : %s (vence %s)", s.tipo, s.fecha_fin);
    mvwprintw(win, 8, 4, "Monto L.     :");

    mvwhline(win, 11, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 12, 3, "[ENTER] Registrar pago");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_leer_campo(win, 8, 19, monto_txt, 10, 0);
    double monto = atof(monto_txt);

    if (monto <= 0) {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 10, 4, "El monto debe ser mayor a 0.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 12, 3, "Presiona cualquier tecla para volver al listado...");
        wrefresh(win);
        wgetch(win);
        return;
    }

    if (total_pagos >= MAX_PAGOS) {
        mvwprintw(win, 10, 4, "Limite de pagos alcanzado.");
        wrefresh(win);
        wgetch(win);
        return;
    }

    Pago *p = &pagos[total_pagos];
    strncpy(p->identidad, s.identidad, sizeof(p->identidad) - 1);
    strncpy(p->nombre, s.nombre, sizeof(p->nombre) - 1);
    strncpy(p->tipo, s.tipo, sizeof(p->tipo) - 1);
    p->monto = monto;
    obtener_fecha_actual(p->fecha, sizeof(p->fecha));
    total_pagos++;
    guardar_pago_en_archivo(p);

    char detalle[96];
    snprintf(detalle, sizeof(detalle), "Pago de suscripcion: %s - %s - L.%.2f", s.nombre, s.tipo, monto);
    auditoria_registrar(usuario_actual(), detalle);

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "PAGO REGISTRADO CORRECTAMENTE");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 5, 5, "Cliente     : %s", s.nombre);
    mvwprintw(win, 7, 5, "Suscripcion : %s", s.tipo);
    mvwprintw(win, 9, 5, "Monto       : L. %.2f", monto);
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
        mvwprintw(win, 1, 3, "MODULO DE PAGOS - PAGOS DE SUSCRIPCION");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-22s %-11s %-10s %s", "CLIENTE", "TIPO", "MONTO", "FECHA");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total_pagos == 0) {
            mvwprintw(win, 6, 3, "Aun no hay pagos registrados.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total_pagos && mostrados < visibles; i++, mostrados++) {
                mvwprintw(win, 5 + mostrados, 2, "%-22.22s %-11s L.%-8.2f %s",
                          pagos[i].nombre, pagos[i].tipo, pagos[i].monto, pagos[i].fecha);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Cobrar suscripcion (busca al cliente)   [Flechas] Desplazar");
        mvwprintw(win, alto - 2, 3, "Total recaudado: L. %.2f (%d pagos)   [ESC/Q] Volver",
                  pagos_total_recaudado(), total_pagos);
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

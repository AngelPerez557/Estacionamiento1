#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "pagos.h"
#include "suscripciones.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_PAGOS      "pagos.dat"
#define MAX_PAGOS           500
#define MAX_SUSCRIPCIONES_UI 200
#define MONTO_MAXIMO         99999.99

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

ResumenIngresos pagos_resumen_desde(const char *desde) {
    cargar_pagos();
    ResumenIngresos r = {0.0, 0.0, 0};
    for (int i = 0; i < total_pagos; i++) {
        // La fecha se guarda como "AAAA-MM-DD HH:MM:SS": basta comparar los 10 primeros caracteres.
        if (desde[0] && strncmp(pagos[i].fecha, desde, 10) < 0) continue;
        if (strcmp(pagos[i].tipo, "Casual") == 0) r.casuales += pagos[i].monto;
        else                                      r.suscripciones += pagos[i].monto;
        r.cobros++;
    }
    return r;
}

int pagos_total(void) {
    cargar_pagos();
    return total_pagos;
}

// Buscador de suscripciones VIGENTES a las que se les puede cobrar un pago.
// Las vencidas no se listan: no se cobra sobre una suscripcion expirada.
// Devuelve 1 si se eligio una (copiada en destino), 0 si se cancelo.
static int elegir_suscripcion(SuscripcionResumen *destino) {
    static SuscripcionResumen todas[MAX_SUSCRIPCIONES_UI];
    static SuscripcionResumen vigentes[MAX_SUSCRIPCIONES_UI];
    static char lineas[MAX_SUSCRIPCIONES_UI][UI_LINEA_MAX];

    int total_s = suscripciones_listar(todas, MAX_SUSCRIPCIONES_UI);
    int n = 0;
    for (int i = 0; i < total_s; i++) {
        if (!suscripciones_fecha_vigente(todas[i].fecha_fin)) continue;
        vigentes[n] = todas[i];
        snprintf(lineas[n], UI_LINEA_MAX, "%-22.22s %-15s %-9s vence %s",
                 vigentes[n].nombre, vigentes[n].identidad, vigentes[n].tipo, vigentes[n].fecha_fin);
        n++;
    }

    if (n == 0) {
        ui_mensaje("SIN SUSCRIPCIONES VIGENTES", "No hay suscripciones vigentes a las cuales cobrar.");
        return 0;
    }

    int elegido = ui_buscar_en_lista("BUSCAR SUSCRIPCION A COBRAR", lineas, n);
    if (elegido < 0) return 0;

    *destino = vigentes[elegido];
    return 1;
}

// Valida el monto: numero completo (rechaza "12abc"), mayor a 0, maximo
// 2 decimales y por debajo de MONTO_MAXIMO. Devuelve NULL si es valido.
static const char *validar_monto(const char *texto, double *monto) {
    char *fin;
    *monto = strtod(texto, &fin);
    if (texto[0] == '\0' || fin == texto || *fin != '\0') return "El monto debe ser un numero (ej. 500 o 500.50).";
    if (*monto <= 0)                                     return "El monto debe ser mayor a 0.";
    if (*monto > MONTO_MAXIMO)                           return "El monto excede el maximo permitido (L. 99,999.99).";
    const char *punto = strchr(texto, '.');
    if (punto && strlen(punto + 1) > 2)                  return "El monto admite como maximo 2 decimales.";
    return NULL;
}

int pagos_registrar(const char *identidad, const char *nombre, const char *tipo, double monto) {
    cargar_pagos();
    if (total_pagos >= MAX_PAGOS) return 0;

    Pago *p = &pagos[total_pagos];
    snprintf(p->identidad, sizeof(p->identidad), "%s", identidad);
    snprintf(p->nombre, sizeof(p->nombre), "%s", nombre);
    snprintf(p->tipo, sizeof(p->tipo), "%s", tipo);
    p->monto = monto;
    obtener_fecha_actual(p->fecha, sizeof(p->fecha));
    total_pagos++;
    guardar_pago_en_archivo(p);
    return 1;
}

static void formulario_nuevo_pago(WINDOW *win) {
    SuscripcionResumen s;
    if (!elegir_suscripcion(&s)) {
        return;
    }

    if (total_pagos >= MAX_PAGOS) {
        ui_mensaje("LIMITE ALCANZADO", "Limite de pagos alcanzado.");
        return;
    }

    char monto_txt[12];
    double monto = 0.0;
    const char *error = NULL;

    while (1) {
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "PAGO DE SUSCRIPCION");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4, "Cliente      : %.40s", s.nombre);
        mvwprintw(win, 6, 4, "Suscripcion  : %s (vence %s)", s.tipo, s.fecha_fin);
        mvwprintw(win, 8, 4, "Monto L.     :");

        if (error) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 10, 4, "%s", error);
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
        }

        mvwhline(win, 11, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 12, 3, "[ENTER] Registrar pago   [ESC] Cancelar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        if (!ui_leer_campo(win, 8, 19, monto_txt, 10, 0)) {
            return; // ESC: se cancela el cobro
        }

        error = validar_monto(monto_txt, &monto);
        if (!error) break;
    }

    pagos_registrar(s.identidad, s.nombre, s.tipo, monto);

    char detalle[96];
    snprintf(detalle, sizeof(detalle), "Pago de suscripcion: %.30s - %s - L.%.2f", s.nombre, s.tipo, monto);
    auditoria_registrar(usuario_actual(), detalle);

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "PAGO REGISTRADO CORRECTAMENTE");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 5, 5, "Cliente     : %.40s", s.nombre);
    mvwprintw(win, 7, 5, "Suscripcion : %s", s.tipo);
    mvwprintw(win, 9, 5, "Monto       : L. %.2f", monto);
    mvwhline(win, 11, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 12, 3, "Presiona cualquier tecla para volver al listado...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    ui_esperar_tecla(win);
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
        mvwprintw(win, 1, 3, "MODULO DE PAGOS - SUSCRIPCIONES Y CASUALES");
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
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Cobro manual a suscripcion vigente   [Flechas] Desplazar");
        mvwprintw(win, alto - 2, 3, "Total recaudado: L. %.2f (%d pagos)   [ESC/Q] Volver",
                  pagos_total_recaudado(), total_pagos);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);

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

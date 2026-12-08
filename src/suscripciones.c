#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "suscripciones.h"
#include "clientes.h"
#include "configuracion.h"
#include "pagos.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_SUSCRIPCIONES "suscripciones.dat"
#define MAX_SUSCRIPCIONES      200
#define MAX_CLIENTES_UI        200

// El registro interno y el resumen publico tienen los mismos campos.
typedef SuscripcionResumen Suscripcion;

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

int suscripciones_listar(SuscripcionResumen *destino, int max) {
    cargar_suscripciones();
    int n = (total < max) ? total : max;
    memcpy(destino, suscripciones, (size_t)n * sizeof(Suscripcion));
    return n;
}

int suscripciones_fecha_vigente(const char *fecha_fin) {
    char hoy[11];
    ui_fecha_hoy(hoy);
    // AAAA-MM-DD se compara correctamente como texto.
    return strcmp(fecha_fin, hoy) >= 0;
}

// 1 = vigente hoy, 2 = programada (renovacion que aun no inicia), 0 = vencida.
static int estado(const Suscripcion *s) {
    char hoy[11];
    ui_fecha_hoy(hoy);
    if (strcmp(s->fecha_fin, hoy) < 0)    return 0;
    if (strcmp(s->fecha_inicio, hoy) > 0) return 2;
    return 1;
}

int suscripciones_activas(void) {
    cargar_suscripciones();
    int n = 0;
    for (int i = 0; i < total; i++) {
        if (estado(&suscripciones[i]) == 1) n++;
    }
    return n;
}

int suscripciones_buscar_vigente(const char *identidad, SuscripcionResumen *destino) {
    cargar_suscripciones();
    int mejor = -1;
    for (int i = 0; i < total; i++) {
        if (strcmp(suscripciones[i].identidad, identidad) != 0) continue;
        if (!suscripciones_fecha_vigente(suscripciones[i].fecha_fin)) continue;
        if (mejor < 0 || strcmp(suscripciones[i].fecha_fin, suscripciones[mejor].fecha_fin) > 0) mejor = i;
    }
    if (mejor < 0) return 0;
    if (destino) *destino = suscripciones[mejor];
    return 1;
}

// Suma "meses" a una fecha AAAA-MM-DD. mktime normaliza el desborde de mes/anio.
static void sumar_meses(const char *desde, int meses, char *destino) {
    struct tm t = {0};
    sscanf(desde, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
    t.tm_year -= 1900;
    t.tm_mon  += meses - 1;   // tm_mon va de 0 a 11
    t.tm_hour  = 12;          // mediodia: evita saltos por horario de verano
    t.tm_isdst = -1;
    mktime(&t);
    strftime(destino, 12, "%Y-%m-%d", &t);
}

// Buscador de clientes ya registrados (el cliente debe existir previamente).
// Devuelve 1 si se eligio uno (copiado en identidad_out/nombre_out), 0 si se cancelo.
static int elegir_cliente(char *identidad_out, char *nombre_out) {
    static ClienteResumen clientes_ui[MAX_CLIENTES_UI];
    static char lineas[MAX_CLIENTES_UI][UI_LINEA_MAX];
    int total_clientes_ui = clientes_listar(clientes_ui, MAX_CLIENTES_UI);

    if (total_clientes_ui == 0) {
        ui_mensaje("SIN CLIENTES", "Primero debes registrar al cliente (modulo Clientes).");
        return 0;
    }

    for (int i = 0; i < total_clientes_ui; i++) {
        snprintf(lineas[i], UI_LINEA_MAX, "%-26.26s %-15s %s",
                 clientes_ui[i].nombre, clientes_ui[i].identidad, clientes_ui[i].placa);
    }

    int elegido = ui_buscar_en_lista("BUSCAR CLIENTE", lineas, total_clientes_ui);
    if (elegido < 0) return 0;

    snprintf(identidad_out, 20, "%s", clientes_ui[elegido].identidad);
    snprintf(nombre_out, 36, "%s", clientes_ui[elegido].nombre);
    return 1;
}

// Selector de plan con su precio actual (definido en Configuracion).
// Devuelve el indice del plan o -1 si se cancelo.
static int elegir_plan(void) {
    char textos[TOTAL_PLANES][48];
    const char *opciones[TOTAL_PLANES];
    for (int i = 0; i < TOTAL_PLANES; i++) {
        snprintf(textos[i], sizeof(textos[i]), "%-10s  L. %10.2f",
                 configuracion_plan_etiqueta(i), configuracion_plan_precio(i));
        opciones[i] = textos[i];
    }
    return ui_elegir_opcion("PLAN DE SUSCRIPCION", opciones, TOTAL_PLANES);
}

static void formulario_nueva_suscripcion(WINDOW *win) {
    char identidad[20];
    char nombre[36];
    if (!elegir_cliente(identidad, nombre)) return;

    // Renovacion encadenada: si ya tiene una vigente, la nueva arranca cuando esa vence.
    SuscripcionResumen actual;
    int renovacion = suscripciones_buscar_vigente(identidad, &actual);

    int plan = elegir_plan();
    if (plan < 0) return;

    Suscripcion nueva;
    snprintf(nueva.identidad, sizeof(nueva.identidad), "%s", identidad);
    snprintf(nueva.nombre, sizeof(nueva.nombre), "%s", nombre);
    snprintf(nueva.tipo, sizeof(nueva.tipo), "%s", configuracion_plan_etiqueta(plan));
    if (renovacion) {
        snprintf(nueva.fecha_inicio, sizeof(nueva.fecha_inicio), "%s", actual.fecha_fin);
    } else {
        ui_fecha_hoy(nueva.fecha_inicio);
    }
    sumar_meses(nueva.fecha_inicio, configuracion_plan_meses(plan), nueva.fecha_fin);
    double precio = configuracion_plan_precio(plan);

    // Confirmacion: la suscripcion se registra junto con su cobro.
    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, renovacion ? "RENOVACION DE SUSCRIPCION" : "NUEVA SUSCRIPCION");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 4, 5,  "Cliente  : %.40s", nombre);
    mvwprintw(win, 5, 5,  "Plan     : %s", nueva.tipo);
    mvwprintw(win, 6, 5,  "Vigencia : %s a %s", nueva.fecha_inicio, nueva.fecha_fin);
    if (renovacion) {
        mvwprintw(win, 7, 5, "(Inicia al vencer la actual: %s, %s)", actual.tipo, actual.fecha_fin);
    }
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 9, 5,  "A COBRAR : L. %.2f", precio);
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 12, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 13, 3, "[ENTER] Cobrar y registrar   [Otra tecla] Cancelar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    int tecla = ui_esperar_tecla(win);
    if (tecla != 10 && tecla != 13 && tecla != KEY_ENTER) return;

    if (total >= MAX_SUSCRIPCIONES) {
        ui_mensaje("LIMITE ALCANZADO", "Limite de suscripciones alcanzado.");
        return;
    }
    // Primero el cobro: si no se puede registrar, la suscripcion no se crea.
    if (!pagos_registrar(identidad, nombre, nueva.tipo, precio)) {
        ui_mensaje("LIMITE ALCANZADO", "No se pudo registrar el cobro: limite de pagos.");
        return;
    }

    suscripciones[total++] = nueva;
    guardar_en_archivo(&nueva);

    char detalle[140];
    snprintf(detalle, sizeof(detalle), "Suscripcion %s: %.30s - %s (%s a %s) - cobro L.%.2f",
             renovacion ? "renovada" : "creada", nombre, nueva.tipo,
             nueva.fecha_inicio, nueva.fecha_fin, precio);
    auditoria_registrar(usuario_actual(), detalle);

    mvwprintw(win, 13, 3, "%-62s", "");
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 13, 3, "Suscripcion registrada y cobrada. Presiona una tecla...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    ui_esperar_tecla(win);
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
        mvwprintw(win, 3, 2, "%-22s %-11s %-12s %-12s %s", "NOMBRE", "TIPO", "INICIO", "VENCE", "ESTADO");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total == 0) {
            mvwprintw(win, 6, 3, "No hay suscripciones registradas todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
                static const char *ETIQUETAS[] = {"VENCIDA", "VIGENTE", "PROGRAMADA"};
                int e = estado(&suscripciones[i]);
                attr_t color = (e == 0) ? (COLOR_PAIR(3) | A_BOLD) : (COLOR_PAIR(1) | A_BOLD);
                mvwprintw(win, 5 + mostrados, 2, "%-22.22s %-11s %-12s %-12s ",
                          suscripciones[i].nombre, suscripciones[i].tipo,
                          suscripciones[i].fecha_inicio, suscripciones[i].fecha_fin);
                wattron(win, color);
                wprintw(win, "%s", ETIQUETAS[e]);
                wattroff(win, color);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nueva / renovar (cobra el plan)   [Flechas] Desplazar");
        mvwprintw(win, alto - 2, 3, "Total: %d   Vigentes: %d   [ESC/Q] Volver", total, suscripciones_activas());
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);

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

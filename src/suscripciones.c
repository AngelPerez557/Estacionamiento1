#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "suscripciones.h"
#include "clientes.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_SUSCRIPCIONES "suscripciones.dat"
#define MAX_SUSCRIPCIONES      200
#define MAX_CLIENTES_UI        200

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

static const struct { const char *etiqueta; int meses; } DURACIONES[] = {
    {"1 Mes",    1},
    {"3 Meses",  3},
    {"5 Meses",  5},
    {"1 Anio",  12},
};
#define TOTAL_DURACIONES ((int)(sizeof(DURACIONES) / sizeof(DURACIONES[0])))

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
    for (int i = 0; i < n; i++) {
        strncpy(destino[i].identidad, suscripciones[i].identidad, sizeof(destino[i].identidad) - 1);
        destino[i].identidad[sizeof(destino[i].identidad) - 1] = '\0';
        strncpy(destino[i].nombre, suscripciones[i].nombre, sizeof(destino[i].nombre) - 1);
        destino[i].nombre[sizeof(destino[i].nombre) - 1] = '\0';
        strncpy(destino[i].tipo, suscripciones[i].tipo, sizeof(destino[i].tipo) - 1);
        destino[i].tipo[sizeof(destino[i].tipo) - 1] = '\0';
        strncpy(destino[i].fecha_inicio, suscripciones[i].fecha_inicio, sizeof(destino[i].fecha_inicio) - 1);
        destino[i].fecha_inicio[sizeof(destino[i].fecha_inicio) - 1] = '\0';
        strncpy(destino[i].fecha_fin, suscripciones[i].fecha_fin, sizeof(destino[i].fecha_fin) - 1);
        destino[i].fecha_fin[sizeof(destino[i].fecha_fin) - 1] = '\0';
    }
    return n;
}

static void calcular_fechas(int meses, char *inicio, char *fin) {
    time_t ahora = time(NULL);
    struct tm t_inicio = *localtime(&ahora);
    strftime(inicio, 12, "%Y-%m-%d", &t_inicio);

    struct tm t_fin = t_inicio;
    t_fin.tm_mon += meses;
    mktime(&t_fin); // normaliza el desbordamiento de mes/anio
    strftime(fin, 12, "%Y-%m-%d", &t_fin);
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

// Buscador de clientes ya registrados (el cliente debe existir previamente).
// Devuelve 1 si se eligio uno (copiado en identidad_out/nombre_out), 0 si se cancelo.
static int elegir_cliente(char *identidad_out, char *nombre_out) {
    static ClienteResumen clientes_ui[MAX_CLIENTES_UI];
    int total_clientes_ui = clientes_listar(clientes_ui, MAX_CLIENTES_UI);

    if (total_clientes_ui == 0) {
        WINDOW *aviso = ui_ventana_centrada(7, 56);
        werase(aviso);
        box(aviso, 0, 0);
        wattron(aviso, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(aviso, 2, 3, "Primero debes registrar al cliente (modulo Clientes).");
        wattroff(aviso, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(aviso, 4, 3, "Presiona cualquier tecla para volver...");
        wrefresh(aviso);
        wgetch(aviso);
        delwin(aviso);
        return 0;
    }

    char filtro[32] = "";
    int indices[MAX_CLIENTES_UI];
    int total_filtrado = 0;
    int sel = 0;
    int tecla;
    int confirmado = 0;

    while (1) {
        total_filtrado = 0;
        for (int i = 0; i < total_clientes_ui; i++) {
            if (texto_contiene(clientes_ui[i].nombre, filtro) || texto_contiene(clientes_ui[i].identidad, filtro)) {
                indices[total_filtrado++] = i;
            }
        }
        if (sel >= total_filtrado) sel = (total_filtrado > 0) ? total_filtrado - 1 : 0;

        int visibles = 10;
        WINDOW *pop = ui_ventana_centrada(visibles + 7, 60);

        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "BUSCAR CLIENTE");
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 58);

        mvwprintw(pop, 3, 2, "Buscar: %s_", filtro);

        for (int i = 0; i < total_filtrado && i < visibles; i++) {
            ClienteResumen *c = &clientes_ui[indices[i]];
            char linea[70];
            snprintf(linea, sizeof(linea), "%-20.20s %-12s %s", c->nombre, c->identidad, c->placa);
            if (i == sel) {
                wattron(pop, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(pop, 5 + i, 2, "%-56s", linea);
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
        ClienteResumen *c = &clientes_ui[indices[sel]];
        strncpy(identidad_out, c->identidad, 19);
        identidad_out[19] = '\0';
        strncpy(nombre_out, c->nombre, 35);
        nombre_out[35] = '\0';
    }

    return confirmado;
}

// Selector de duracion: 1 Mes, 3 Meses, 5 Meses, 1 Anio.
static int elegir_duracion(int *meses_out, char *etiqueta_out) {
    int sel = 0;
    int tecla;
    int confirmado = 0;

    while (1) {
        WINDOW *pop = ui_ventana_centrada(TOTAL_DURACIONES + 5, 34);

        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "DURACION DE LA SUSCRIPCION");
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 32);

        for (int i = 0; i < TOTAL_DURACIONES; i++) {
            if (i == sel) {
                wattron(pop, COLOR_PAIR(2) | A_BOLD);
                mvwprintw(pop, 3 + i, 2, " %-28s ", DURACIONES[i].etiqueta);
                wattroff(pop, COLOR_PAIR(2) | A_BOLD);
            } else {
                mvwprintw(pop, 3 + i, 2, " %-28s ", DURACIONES[i].etiqueta);
            }
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, TOTAL_DURACIONES + 3, 2, "[ENTER] Elegir   [ESC] Cancelar");
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        tecla = wgetch(pop);
        delwin(pop);

        if (tecla == KEY_UP) {
            sel = (sel == 0) ? TOTAL_DURACIONES - 1 : sel - 1;
        } else if (tecla == KEY_DOWN) {
            sel = (sel == TOTAL_DURACIONES - 1) ? 0 : sel + 1;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            confirmado = 1;
            break;
        } else if (tecla == TECLA_ESC) {
            confirmado = 0;
            break;
        }
    }

    if (confirmado) {
        *meses_out = DURACIONES[sel].meses;
        strcpy(etiqueta_out, DURACIONES[sel].etiqueta);
    }
    return confirmado;
}

static void formulario_nueva_suscripcion(WINDOW *win) {
    char identidad[20];
    char nombre[36];

    if (!elegir_cliente(identidad, nombre)) {
        return;
    }

    int meses;
    char tipo[12];
    if (!elegir_duracion(&meses, tipo)) {
        return;
    }

    if (total >= MAX_SUSCRIPCIONES) {
        werase(win);
        box(win, 0, 0);
        mvwprintw(win, 2, 4, "Limite de suscripciones alcanzado.");
        wrefresh(win);
        wgetch(win);
        return;
    }

    Suscripcion *s = &suscripciones[total];
    strcpy(s->identidad, identidad);
    strcpy(s->nombre, nombre);
    strcpy(s->tipo, tipo);
    calcular_fechas(meses, s->fecha_inicio, s->fecha_fin);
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
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nueva suscripcion (busca al cliente)   [Flechas] Desplazar");
        mvwprintw(win, alto - 2, 3, "Total registradas: %d   [ESC/Q] Volver", total);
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

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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
    int activo;           // 0 = desactivado: no recibe suscripciones ni entradas nuevas
} Cliente;

static Cliente clientes[MAX_CLIENTES];
static int total_clientes = 0;
static int datos_cargados = 0;

static void escribir_cliente(FILE *f, const Cliente *c) {
    fprintf(f, "%s;%s;%s;%s;%s;%d\n", c->identidad, c->nombre, c->telefono, c->placa, c->vehiculo, c->activo);
}

static void guardar_cliente_en_archivo(const Cliente *c) {
    FILE *f = fopen(ARCHIVO_CLIENTES, "a");
    if (!f) return;
    escribir_cliente(f, c);
    fclose(f);
}

// Reescribe el archivo completo (necesario al editar o desactivar).
static void guardar_todos_clientes(void) {
    FILE *f = fopen(ARCHIVO_CLIENTES, "w");
    if (!f) return;
    for (int i = 0; i < total_clientes; i++) escribir_cliente(f, &clientes[i]);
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

        char *campos[6];
        int n = ui_dividir_campos(linea, campos, 6);   // respeta campos vacios (ej. sin telefono)

        Cliente *c = &clientes[total_clientes];
        snprintf(c->identidad, sizeof(c->identidad), "%s", campos[0]);
        snprintf(c->nombre,    sizeof(c->nombre),    "%s", n > 1 ? campos[1] : "");
        snprintf(c->telefono,  sizeof(c->telefono),  "%s", n > 2 ? campos[2] : "");
        snprintf(c->placa,     sizeof(c->placa),     "%s", n > 3 ? campos[3] : "");
        snprintf(c->vehiculo,  sizeof(c->vehiculo),  "%s", n > 4 ? campos[4] : "");
        c->activo = (n > 5) ? atoi(campos[5]) : 1;     // formato anterior: activo por defecto

        total_clientes++;
    }
    fclose(f);
}

static void copiar_resumen(ClienteResumen *destino, const Cliente *c) {
    snprintf(destino->identidad, sizeof(destino->identidad), "%s", c->identidad);
    snprintf(destino->nombre, sizeof(destino->nombre), "%s", c->nombre);
    snprintf(destino->placa, sizeof(destino->placa), "%s", c->placa);
}

int clientes_total(void) {
    cargar_clientes();
    return total_clientes;
}

static int contar_activos(void) {
    int n = 0;
    for (int i = 0; i < total_clientes; i++) if (clientes[i].activo) n++;
    return n;
}

int clientes_listar(ClienteResumen *destino, int max) {
    cargar_clientes();
    int n = 0;
    for (int i = 0; i < total_clientes && n < max; i++) {
        if (clientes[i].activo) copiar_resumen(&destino[n++], &clientes[i]);
    }
    return n;
}

int clientes_buscar(const char *identidad, ClienteResumen *destino) {
    cargar_clientes();
    for (int i = 0; i < total_clientes; i++) {
        if (strcmp(clientes[i].identidad, identidad) == 0) {
            if (destino) copiar_resumen(destino, &clientes[i]);
            return 1;
        }
    }
    return 0;
}

// Devuelve el mensaje de error si la identidad o la placa ya existen en otro
// cliente (activo o no); NULL si son unicas. "excluir" = indice propio al editar.
static const char *validar_unicidad(const char *identidad, const char *placa, int excluir) {
    for (int i = 0; i < total_clientes; i++) {
        if (i == excluir) continue;
        if (identidad && strcmp(clientes[i].identidad, identidad) == 0) return "Error: ya existe un cliente con esa identidad.";
        if (strcmp(clientes[i].placa, placa) == 0)                      return "Error: esa placa ya pertenece a otro cliente.";
    }
    return NULL;
}

// Dibuja el formulario comun de alta/edicion.
static void dibujar_formulario(WINDOW *win, const char *titulo, const char *ayuda) {
    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "%s", titulo);
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4,  "No. Identidad  :");
    mvwprintw(win, 6, 4,  "Nombre Completo:");
    mvwprintw(win, 8, 4,  "Telefono       :");
    mvwprintw(win, 10, 4, "Placa primaria :");
    mvwprintw(win, 12, 4, "Marca / Color  :");

    mvwhline(win, 15, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 16, 3, "%s", ayuda);
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
}

// Muestra un error en el formulario. Devuelve 1 si el usuario quiere reintentar.
static int error_reintentar(WINDOW *win, const char *error) {
    wattron(win, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(win, 14, 4, "%-60s", error);
    wattroff(win, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(win, 16, 3, "%-62s", "Presiona una tecla para corregir (ESC para salir)...");
    wrefresh(win);
    return ui_esperar_tecla(win) != TECLA_ESC;
}

static void formulario_nuevo_cliente(WINDOW *win) {
    char identidad[20];
    char nombre[36];
    char telefono[16];
    char placa[12];
    char vehiculo[26];

    while (1) {
        dibujar_formulario(win, "NUEVO CLIENTE", "[ENTER] Siguiente campo / Guardar   [ESC] Cancelar");

        // Cualquier ESC cancela el alta completa (cortocircuito del &&).
        int completo = ui_leer_campo(win, 4,  22, identidad, 15, 0)
                    && ui_leer_campo(win, 6,  22, nombre,    32, 0)
                    && ui_leer_campo(win, 8,  22, telefono,  12, 0)
                    && ui_leer_campo(win, 10, 22, placa,     10, 1)  // placa primaria en mayusculas
                    && ui_leer_campo(win, 12, 22, vehiculo,  22, 0);
        if (!completo) return;

        const char *error = NULL;
        if (strlen(identidad) == 0 || strlen(nombre) == 0 || strlen(placa) == 0) {
            error = "Error: Identidad, Nombre y Placa son obligatorios.";
        } else if (total_clientes >= MAX_CLIENTES) {
            error = "Limite de clientes alcanzado.";
        } else {
            error = validar_unicidad(identidad, placa, -1);
        }
        if (error) {
            if (error_reintentar(win, error)) continue;
            return;
        }

        Cliente *c = &clientes[total_clientes];
        snprintf(c->identidad, sizeof(c->identidad), "%s", identidad);
        snprintf(c->nombre, sizeof(c->nombre), "%s", nombre);
        snprintf(c->telefono, sizeof(c->telefono), "%s", telefono);
        snprintf(c->placa, sizeof(c->placa), "%s", placa);
        snprintf(c->vehiculo, sizeof(c->vehiculo), "%s", vehiculo);
        c->activo = 1;
        total_clientes++;
        guardar_cliente_en_archivo(c);

        char detalle[80];
        snprintf(detalle, sizeof(detalle), "Cliente registrado: %.36s (%s)", nombre, placa);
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
        mvwprintw(win, 10, 5, "Placa     : %s (primaria)", placa);
        mvwprintw(win, 12, 5, "Vehiculo  : %s", strlen(vehiculo) > 0 ? vehiculo : "N/A");

        mvwhline(win, 15, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 16, 3, "[N] Registrar otro cliente   |   [Otra tecla] Volver al listado");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        int seguir = ui_esperar_tecla(win);
        if (seguir != 'n' && seguir != 'N' && seguir != CTRLN) {
            return;
        }
    }
}

// Edicion: la identidad es la clave (la usan suscripciones y pagos) y no se cambia.
static void formulario_editar_cliente(WINDOW *win, int indice) {
    Cliente copia = clientes[indice];   // se trabaja sobre una copia hasta validar

    while (1) {
        dibujar_formulario(win, "EDITAR CLIENTE", "[ENTER] Siguiente campo / Guardar   [ESC] Cancelar");
        mvwprintw(win, 4, 22, "%s  (no editable)", copia.identidad);

        int completo = ui_editar_campo(win, 6,  22, copia.nombre,   32, 0)
                    && ui_editar_campo(win, 8,  22, copia.telefono, 12, 0)
                    && ui_editar_campo(win, 10, 22, copia.placa,    10, 1)
                    && ui_editar_campo(win, 12, 22, copia.vehiculo, 22, 0);
        if (!completo) return;   // ESC: no se guarda nada

        const char *error = NULL;
        if (strlen(copia.nombre) == 0 || strlen(copia.placa) == 0) {
            error = "Error: Nombre y Placa son obligatorios.";
        } else {
            error = validar_unicidad(NULL, copia.placa, indice);
        }
        if (error) {
            if (error_reintentar(win, error)) continue;
            return;
        }
        break;
    }

    char detalle[120];
    snprintf(detalle, sizeof(detalle), "Cliente editado: %s - %.30s (placa %s)", copia.identidad, copia.nombre, copia.placa);
    clientes[indice] = copia;
    guardar_todos_clientes();
    auditoria_registrar(usuario_actual(), detalle);
    ui_mensaje("CLIENTE ACTUALIZADO", "Los cambios se guardaron correctamente.");
}

static void alternar_activo(int indice) {
    Cliente *c = &clientes[indice];
    char titulo[64];
    snprintf(titulo, sizeof(titulo), "%s A %.28s?", c->activo ? "DESACTIVAR" : "REACTIVAR", c->nombre);
    const char *opciones[] = {c->activo ? "Si, desactivar (conserva su historial)" : "Si, reactivar", "No"};
    if (ui_elegir_opcion(titulo, opciones, 2) != 0) return;

    c->activo = !c->activo;
    guardar_todos_clientes();

    char detalle[96];
    snprintf(detalle, sizeof(detalle), "Cliente %s: %s - %.30s", c->activo ? "reactivado" : "desactivado", c->identidad, c->nombre);
    auditoria_registrar(usuario_actual(), detalle);
}

void modulo_clientes(void) {
    cargar_clientes();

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

        if (seleccion >= total_clientes) seleccion = total_clientes > 0 ? total_clientes - 1 : 0;
        if (seleccion < inicio) inicio = seleccion;
        if (seleccion >= inicio + visibles) inicio = seleccion - visibles + 1;

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE CLIENTES - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-14s %-22s %-10s %-16s %s", "IDENTIDAD", "NOMBRE", "PLACA", "VEHICULO", "ESTADO");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total_clientes == 0) {
            mvwprintw(win, 6, 3, "No hay clientes registrados todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total_clientes && mostrados < visibles; i++, mostrados++) {
                char linea[120];
                snprintf(linea, sizeof(linea), "%-14.14s %-22.22s %-10s %-16.16s %s",
                         clientes[i].identidad, clientes[i].nombre, clientes[i].placa,
                         clientes[i].vehiculo, clientes[i].activo ? "Activo" : "INACTIVO");
                attr_t estilo = (i == seleccion) ? UI_SELECCION : (clientes[i].activo ? A_NORMAL : A_DIM);
                wattron(win, estilo);
                mvwprintw(win, 5 + mostrados, 2, "%-*.*s", ancho - 4, ancho - 4, linea);
                wattroff(win, estilo);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo   [E] Editar   [D] Desactivar/Reactivar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registrados: %d   Activos: %d", total_clientes, contar_activos());
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);

        if (tecla == CTRLN) {
            formulario_nuevo_cliente(win);
        } else if ((tecla == 'e' || tecla == 'E') && total_clientes > 0) {
            formulario_editar_cliente(win, seleccion);
        } else if ((tecla == 'd' || tecla == 'D') && total_clientes > 0) {
            alternar_activo(seleccion);
        } else if (tecla == KEY_DOWN) {
            if (seleccion < total_clientes - 1) seleccion++;
        } else if (tecla == KEY_UP) {
            if (seleccion > 0) seleccion--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

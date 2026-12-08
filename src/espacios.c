#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "espacios.h"
#include "configuracion.h"
#include "clientes.h"
#include "suscripciones.h"
#include "pagos.h"
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_ESPACIOS "espacios.dat"

typedef struct {
    int numero;
    int ocupado;
    char placa[12];
    time_t entrada;
    char identidad[20];   // cliente suscriptor; vacio = cliente casual (paga por hora)
} Espacio;

static Espacio espacios[ESPACIOS_MAX];
static int total = 0;
static int cargado = 0;

static void guardar_todos_espacios(void) {
    FILE *f = fopen(ARCHIVO_ESPACIOS, "w");
    if (!f) return;
    for (int i = 0; i < total; i++) {
        fprintf(f, "%d;%d;%s;%ld;%s\n", espacios[i].numero, espacios[i].ocupado,
                espacios[i].placa, (long)espacios[i].entrada, espacios[i].identidad);
    }
    fclose(f);
}

static void limpiar_espacio(Espacio *e) {
    e->ocupado = 0;
    e->placa[0] = '\0';
    e->entrada = 0;
    e->identidad[0] = '\0';
}

// Lee el archivo una sola vez. Se cargan todos los espacios guardados (hasta
// ESPACIOS_MAX) para no perder vehiculos aunque la configuracion haya cambiado.
static void cargar_espacios(void) {
    if (cargado) return;
    cargado = 1;

    for (int i = 0; i < ESPACIOS_MAX; i++) {
        espacios[i].numero = i + 1;
        limpiar_espacio(&espacios[i]);
    }

    FILE *f = fopen(ARCHIVO_ESPACIOS, "r");
    if (!f) return;

    char linea[96];
    while (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = '\0';
        // strtok no sirve aqui: colapsa ";;" y desplazaria los campos vacios.
        char *campos[5] = {0};
        int n = 0;
        char *p = linea;
        while (n < 5) {
            campos[n++] = p;
            char *sep = strchr(p, ';');
            if (!sep) break;
            *sep = '\0';
            p = sep + 1;
        }

        int numero = atoi(campos[0]);
        if (numero < 1 || numero > ESPACIOS_MAX) continue;

        Espacio *e = &espacios[numero - 1];
        e->ocupado = (n > 1) ? atoi(campos[1]) : 0;
        snprintf(e->placa, sizeof(e->placa), "%s", (n > 2) ? campos[2] : "");
        e->entrada = (n > 3) ? (time_t)atol(campos[3]) : 0;
        snprintf(e->identidad, sizeof(e->identidad), "%s", (n > 4) ? campos[4] : ""); // formato anterior: sin identidad
    }
    fclose(f);
}

// Ajusta la cantidad de espacios a la configuracion actual (se aplica en vivo,
// sin reiniciar). Configuracion impide bajar el total por debajo de un espacio ocupado.
static void sincronizar(void) {
    cargar_espacios();
    int nuevo = configuracion_total_espacios();
    if (nuevo > ESPACIOS_MAX) nuevo = ESPACIOS_MAX;
    if (nuevo < 1) nuevo = 1;
    if (nuevo == total) return;

    for (int i = nuevo; i < total; i++) limpiar_espacio(&espacios[i]);
    int primera_vez = (total == 0);
    total = nuevo;
    if (!primera_vez) guardar_todos_espacios();
}

int espacios_total(void) {
    sincronizar();
    return total;
}

int espacios_ocupados(void) {
    sincronizar();
    int n = 0;
    for (int i = 0; i < total; i++) if (espacios[i].ocupado) n++;
    return n;
}

int espacios_libres(void) {
    return espacios_total() - espacios_ocupados();
}

int espacios_ultimo_ocupado(void) {
    cargar_espacios();
    for (int i = ESPACIOS_MAX - 1; i >= 0; i--) {
        if (espacios[i].ocupado) return espacios[i].numero;
    }
    return 0;
}

// Devuelve el indice del espacio donde esta la placa / el cliente, o -1.
static int buscar_placa(const char *placa) {
    for (int i = 0; i < total; i++) {
        if (espacios[i].ocupado && strcmp(espacios[i].placa, placa) == 0) return i;
    }
    return -1;
}

static int buscar_cliente(const char *identidad) {
    for (int i = 0; i < total; i++) {
        if (espacios[i].ocupado && espacios[i].identidad[0] && strcmp(espacios[i].identidad, identidad) == 0) return i;
    }
    return -1;
}

// Buscador de clientes con suscripcion VIGENTE. Devuelve 1 si se eligio uno.
static int elegir_suscriptor(ClienteResumen *cliente, SuscripcionResumen *suscripcion) {
    static ClienteResumen todos[200];
    static ClienteResumen candidatos[200];
    static SuscripcionResumen vigentes[200];
    static char lineas[200][UI_LINEA_MAX];

    int total_clientes = clientes_listar(todos, 200);
    int n = 0;
    for (int i = 0; i < total_clientes; i++) {
        if (suscripciones_buscar_vigente(todos[i].identidad, &vigentes[n])) {
            candidatos[n] = todos[i];
            snprintf(lineas[n], UI_LINEA_MAX, "%-22.22s %-15s %-10s vence %s",
                     candidatos[n].nombre, candidatos[n].identidad,
                     candidatos[n].placa, vigentes[n].fecha_fin);
            n++;
        }
    }

    if (n == 0) {
        ui_mensaje("SIN SUSCRIPTORES", "No hay clientes con suscripcion vigente.");
        return 0;
    }

    int elegido = ui_buscar_en_lista("ENTRADA - BUSCAR CLIENTE CON SUSCRIPCION", lineas, n);
    if (elegido < 0) return 0;

    *cliente = candidatos[elegido];
    *suscripcion = vigentes[elegido];
    return 1;
}

// Marca el espacio como ocupado, guarda y deja la entrada en la bitacora.
static void ocupar_espacio(Espacio *e, const char *placa, const char *identidad, const char *detalle) {
    e->ocupado = 1;
    snprintf(e->placa, sizeof(e->placa), "%s", placa);
    snprintf(e->identidad, sizeof(e->identidad), "%s", identidad);
    e->entrada = time(NULL);
    guardar_todos_espacios();
    auditoria_registrar(usuario_actual(), detalle);
}

static void pantalla_entrada_registrada(WINDOW *win, const Espacio *e, const char *cliente, const char *nota) {
    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "ENTRADA REGISTRADA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 4, 4, "Espacio : %d", e->numero);
    mvwprintw(win, 6, 4, "Cliente : %.40s", cliente);
    mvwprintw(win, 8, 4, "Placa   : %s%s", e->placa, nota);
    mvwhline(win, 13, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 14, 3, "Presiona cualquier tecla para volver al listado...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    ui_esperar_tecla(win);
}

// Avisa si la placa ya esta dentro. Devuelve 1 si esta libre para entrar.
static int placa_disponible(const char *placa) {
    int ocupada = buscar_placa(placa);
    if (ocupada < 0) return 1;
    char aviso[64];
    snprintf(aviso, sizeof(aviso), "La placa %s ya esta en el espacio %d.", placa, espacios[ocupada].numero);
    ui_mensaje("PLACA YA ESTACIONADA", aviso);
    return 0;
}

static void entrada_suscriptor(WINDOW *win, Espacio *e) {
    ClienteResumen cliente;
    SuscripcionResumen suscripcion;
    if (!elegir_suscriptor(&cliente, &suscripcion)) return;

    int ya_dentro = buscar_cliente(cliente.identidad);
    if (ya_dentro >= 0) {
        char aviso[80];
        snprintf(aviso, sizeof(aviso), "%.30s ya ocupa el espacio %d.", cliente.nombre, espacios[ya_dentro].numero);
        ui_mensaje("CLIENTE YA ESTACIONADO", aviso);
        return;
    }

    // Placa precargada con la primaria del cliente; editable si trae otro vehiculo.
    char placa[12];
    snprintf(placa, sizeof(placa), "%s", cliente.placa);

    do {
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "REGISTRAR ENTRADA - SUSCRIPTOR");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4,  "Espacio asignado : %d", e->numero);
        mvwprintw(win, 6, 4,  "Cliente          : %.36s", cliente.nombre);
        mvwprintw(win, 7, 4,  "Identidad        : %s", cliente.identidad);
        mvwprintw(win, 8, 4,  "Suscripcion      : %s (vence %s)", suscripcion.tipo, suscripcion.fecha_fin);
        mvwprintw(win, 10, 4, "Placa            :");
        mvwprintw(win, 11, 4, "(Primaria: %s. Editala si el cliente trae otro vehiculo.)", cliente.placa);

        mvwhline(win, 13, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 14, 3, "[ENTER] Registrar entrada   [ESC] Cancelar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        if (!ui_editar_campo(win, 10, 23, placa, 10, 1) || strlen(placa) == 0) {
            return; // Cancelado
        }
    } while (!placa_disponible(placa));

    int alterna = strcmp(placa, cliente.placa) != 0;
    char detalle[120];
    snprintf(detalle, sizeof(detalle), "Entrada: %s%s - %.30s - espacio %d",
             placa, alterna ? " (placa alterna)" : "", cliente.nombre, e->numero);
    ocupar_espacio(e, placa, cliente.identidad, detalle);
    pantalla_entrada_registrada(win, e, cliente.nombre, alterna ? "  (distinta a la primaria)" : "");
}

// Si la placa es la primaria de un cliente activo con suscripcion vigente que no
// esta estacionado, lo devuelve para ofrecer registrarlo como suscriptor.
static int buscar_suscriptor_por_placa(const char *placa, ClienteResumen *cliente, SuscripcionResumen *suscripcion) {
    static ClienteResumen todos[200];
    int n = clientes_listar(todos, 200);
    for (int i = 0; i < n; i++) {
        if (strcmp(todos[i].placa, placa) != 0) continue;
        if (buscar_cliente(todos[i].identidad) >= 0) return 0;
        if (!suscripciones_buscar_vigente(todos[i].identidad, suscripcion)) return 0;
        *cliente = todos[i];
        return 1;
    }
    return 0;
}

static void entrada_casual(WINDOW *win, Espacio *e) {
    char placa[12];

    do {
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "REGISTRAR ENTRADA - CLIENTE CASUAL");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4, "Espacio asignado : %d", e->numero);
        mvwprintw(win, 6, 4, "Tarifa           : L. %.2f por hora (fraccion = hora completa)",
                  configuracion_tarifa_hora());
        mvwprintw(win, 8, 4, "Placa            :");

        mvwhline(win, 13, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 14, 3, "[ENTER] Registrar entrada   [ESC] Cancelar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        if (!ui_leer_campo(win, 8, 23, placa, 10, 1) || strlen(placa) == 0) {
            return; // Cancelado
        }
    } while (!placa_disponible(placa));

    ClienteResumen cliente;
    SuscripcionResumen suscripcion;
    if (buscar_suscriptor_por_placa(placa, &cliente, &suscripcion)) {
        char titulo[72];
        snprintf(titulo, sizeof(titulo), "%s ES DE UN SUSCRIPTOR VIGENTE", placa);
        char op0[48];
        snprintf(op0, sizeof(op0), "Registrar a %.22s (sin cobro)", cliente.nombre);
        const char *opciones[] = {op0, "Continuar como casual (paga por hora)"};
        int eleccion = ui_elegir_opcion(titulo, opciones, 2);
        if (eleccion < 0) return;
        if (eleccion == 0) {
            char detalle[120];
            snprintf(detalle, sizeof(detalle), "Entrada: %s - %.30s - espacio %d (detectado como suscriptor)",
                     placa, cliente.nombre, e->numero);
            ocupar_espacio(e, placa, cliente.identidad, detalle);
            pantalla_entrada_registrada(win, e, cliente.nombre, "");
            return;
        }
    }

    char detalle[120];
    snprintf(detalle, sizeof(detalle), "Entrada casual: %s - espacio %d", placa, e->numero);
    ocupar_espacio(e, placa, "", detalle);
    pantalla_entrada_registrada(win, e, "Casual (pago por hora)", "");
}

static void formulario_entrada(WINDOW *win) {
    int libre = -1;
    for (int i = 0; i < total; i++) {
        if (!espacios[i].ocupado) { libre = i; break; }
    }
    if (libre == -1) {
        ui_mensaje("SIN ESPACIOS", "No hay espacios libres en este momento.");
        return;
    }

    const char *tipos[] = {"Suscriptor (cubierto por suscripcion)", "Casual (paga por hora)"};
    int tipo = ui_elegir_opcion("TIPO DE ENTRADA", tipos, 2);

    if (tipo == 0)      entrada_suscriptor(win, &espacios[libre]);
    else if (tipo == 1) entrada_casual(win, &espacios[libre]);
}

static void formulario_salida(WINDOW *win, int indice) {
    Espacio *e = &espacios[indice];
    long segundos = (long)difftime(time(NULL), e->entrada);
    if (segundos < 0) segundos = 0;
    long horas = segundos / 3600;
    long minutos = (segundos % 3600) / 60;

    // Casual: toda fraccion de hora se cobra como hora completa (minimo 1).
    int casual = (e->identidad[0] == '\0');
    long horas_cobro = (segundos + 3599) / 3600;
    if (horas_cobro < 1) horas_cobro = 1;
    double tarifa = configuracion_tarifa_hora();
    double monto = horas_cobro * tarifa;

    ClienteResumen cliente;
    int con_cliente = !casual && clientes_buscar(e->identidad, &cliente);
    SuscripcionResumen suscripcion;
    int vigente = con_cliente && suscripciones_buscar_vigente(e->identidad, &suscripcion);

    char desde[24];
    strftime(desde, sizeof(desde), "%d/%m/%Y %H:%M", localtime(&e->entrada));

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "REGISTRAR SALIDA");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);

    mvwprintw(win, 4, 4,  "Espacio      : %d", e->numero);
    mvwprintw(win, 5, 4,  "Placa        : %s", e->placa);
    mvwprintw(win, 6, 4,  "Cliente      : %.40s", casual ? "Casual" : (con_cliente ? cliente.nombre : "(no registrado)"));
    mvwprintw(win, 8, 4,  "Entrada      : %s", desde);
    mvwprintw(win, 9, 4,  "Permanencia  : %ld h %02ld min", horas, minutos);

    if (casual) {
        mvwprintw(win, 10, 4, "Cobro        : %ld h x L. %.2f", horas_cobro, tarifa);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 11, 4, "TOTAL A PAGAR: L. %.2f", monto);
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
    } else if (vigente) {
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 11, 4, "Cubierto por suscripcion %s (vence %s).", suscripcion.tipo, suscripcion.fecha_fin);
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
    } else {
        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 11, 4, "Atencion: el cliente ya no tiene suscripcion vigente.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
    }

    mvwhline(win, 13, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 14, 3, casual ? "[ENTER] Cobrar y confirmar salida   [Otra tecla] Cancelar"
                                 : "[ENTER] Confirmar salida   [Otra tecla] Cancelar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    int tecla = ui_esperar_tecla(win);
    if (tecla != 10 && tecla != 13 && tecla != KEY_ENTER) {
        return;
    }

    char detalle[120];
    if (casual) {
        char nombre[36];
        snprintf(nombre, sizeof(nombre), "Casual %s", e->placa);
        if (!pagos_registrar("-", nombre, "Casual", monto)) {
            ui_mensaje("LIMITE ALCANZADO", "No se pudo registrar el cobro: limite de pagos.");
            return;
        }
        snprintf(detalle, sizeof(detalle), "Salida casual: %s - espacio %d (%ldh %02ldm) - cobro L.%.2f",
                 e->placa, e->numero, horas, minutos, monto);
    } else {
        snprintf(detalle, sizeof(detalle), "Salida: %s - espacio %d (%ldh %02ldm)%s",
                 e->placa, e->numero, horas, minutos, vigente ? "" : " - suscripcion vencida");
    }
    auditoria_registrar(usuario_actual(), detalle);

    limpiar_espacio(e);
    guardar_todos_espacios();

    mvwprintw(win, 14, 3, "%-60s", "");
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 14, 3, "Salida registrada. Presiona una tecla para continuar...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);
    ui_esperar_tecla(win);
}

void modulo_espacios(void) {
    sincronizar();

    int inicio = 0;
    int seleccion = 0;
    int tecla;

    while (1) {
        if (ui_pantalla_insuficiente()) continue;
        if (seleccion >= total) seleccion = total - 1;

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
        mvwprintw(win, 3, 2, "%-8s %-9s %-10s %-22s %s", "ESPACIO", "ESTADO", "PLACA", "CLIENTE", "DESDE");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        int mostrados = 0;
        for (int i = inicio; i < total && mostrados < visibles; i++, mostrados++) {
            char desde[20] = "";
            char nombre[36] = "-";
            if (espacios[i].ocupado) {
                strftime(desde, sizeof(desde), "%d/%m %H:%M", localtime(&espacios[i].entrada));
                ClienteResumen c;
                if (espacios[i].identidad[0] && clientes_buscar(espacios[i].identidad, &c)) {
                    snprintf(nombre, sizeof(nombre), "%s", c.nombre);
                } else {
                    snprintf(nombre, sizeof(nombre), "%s", espacios[i].identidad[0] ? "(no registrado)" : "(casual)");
                }
            }

            char linea[120];
            snprintf(linea, sizeof(linea), "%-8d %-9s %-10s %-22.22s %s",
                     espacios[i].numero, espacios[i].ocupado ? "OCUPADO" : "Libre",
                     espacios[i].ocupado ? espacios[i].placa : "-", nombre, desde);

            if (i == seleccion) {
                wattron(win, UI_SELECCION);
                mvwprintw(win, 5 + mostrados, 2, "%-*.*s", ancho - 4, ancho - 4, linea);
                wattroff(win, UI_SELECCION);
            } else if (espacios[i].ocupado) {
                wattron(win, COLOR_PAIR(3));
                mvwprintw(win, 5 + mostrados, 2, "%.*s", ancho - 4, linea);
                wattroff(win, COLOR_PAIR(3));
            } else {
                mvwprintw(win, 5 + mostrados, 2, "%.*s", ancho - 4, linea);
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nueva entrada   [S] Registrar salida   [Flechas] Mover");
        mvwprintw(win, alto - 2, 3, "Libres: %d   Ocupados: %d   Total: %d   [ESC/Q] Volver",
                  espacios_libres(), espacios_ocupados(), total);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);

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

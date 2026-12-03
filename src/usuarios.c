#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_USUARIOS "usuarios.dat"
#define MAX_USUARIOS     50
#define MAX_INTENTOS     3

typedef struct {
    char nombre[21];
    char clave[21];
    char rol[16];
} Usuario;

static Usuario usuarios[MAX_USUARIOS];
static int total_usuarios = 0;
static int datos_cargados = 0;
static char sesion_activa[21] = "";

static void guardar_usuario_en_archivo(const Usuario *u) {
    FILE *f = fopen(ARCHIVO_USUARIOS, "a");
    if (!f) return;
    fprintf(f, "%s;%s;%s\n", u->nombre, u->clave, u->rol);
    fclose(f);
}

static void cargar_usuarios(void) {
    if (datos_cargados) return;
    datos_cargados = 1;
    total_usuarios = 0;

    FILE *f = fopen(ARCHIVO_USUARIOS, "r");
    if (f) {
        char linea[80];
        while (total_usuarios < MAX_USUARIOS && fgets(linea, sizeof(linea), f)) {
            linea[strcspn(linea, "\n")] = '\0';
            if (linea[0] == '\0') continue;

            Usuario *u = &usuarios[total_usuarios];
            char *p = strtok(linea, ";");
            if (!p) continue;
            strncpy(u->nombre, p, sizeof(u->nombre) - 1);

            p = strtok(NULL, ";");
            strncpy(u->clave, p ? p : "", sizeof(u->clave) - 1);

            p = strtok(NULL, ";");
            strncpy(u->rol, p ? p : "Operador", sizeof(u->rol) - 1);

            total_usuarios++;
        }
        fclose(f);
    }

    // Primera ejecucion: se crea el usuario administrador por defecto.
    if (total_usuarios == 0) {
        Usuario *u = &usuarios[0];
        strcpy(u->nombre, "admin");
        strcpy(u->clave, "admin123");
        strcpy(u->rol, "Administrador");
        total_usuarios = 1;
        guardar_usuario_en_archivo(u);
    }
}

int usuarios_total(void) {
    cargar_usuarios();
    return total_usuarios;
}

const char *usuario_actual(void) {
    return sesion_activa;
}

int login_usuario(void) {
    cargar_usuarios();

    char usuario[21];
    char contrasena[21];
    int intentos = 0;
    int acceso = 0;

    while (ui_pantalla_insuficiente()) { /* esperar a que agranden la ventana */ }
    WINDOW *win = ui_ventana_centrada(13, 50);

    while (intentos < MAX_INTENTOS) {
        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "INICIO DE SESION");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 48);

        mvwprintw(win, 4, 4, "Usuario    :");
        mvwprintw(win, 6, 4, "Contrasena :");

        mvwhline(win, 9, 1, ACS_HLINE, 48);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 10, 3, "[ENTER] Continuar   Intento %d/%d", intentos + 1, MAX_INTENTOS);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        ui_leer_campo(win, 4, 17, usuario, 20, 0);
        ui_leer_campo(win, 6, 17, contrasena, 20, 2);

        int encontrado = 0;
        for (int i = 0; i < total_usuarios; i++) {
            if (strcmp(usuario, usuarios[i].nombre) == 0 && strcmp(contrasena, usuarios[i].clave) == 0) {
                encontrado = 1;
                break;
            }
        }

        if (encontrado) {
            acceso = 1;
            strncpy(sesion_activa, usuario, sizeof(sesion_activa) - 1);
            auditoria_registrar(usuario, "Inicio de sesion exitoso");
            break;
        }

        intentos++;
        auditoria_registrar(usuario, "Intento de acceso fallido");

        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 8, 4, "Usuario o contrasena incorrectos.");
        wattroff(win, COLOR_PAIR(3) | A_BOLD);
        wrefresh(win);
    }

    if (!acceso) {
        auditoria_registrar(usuario, "Acceso denegado - intentos agotados");
    }

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, acceso ? "ACCESO CONCEDIDO" : "ACCESO DENEGADO");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 48);

    if (acceso) {
        mvwprintw(win, 5, 4, "Bienvenido, %s.", usuario);
    } else {
        mvwprintw(win, 5, 4, "Se agotaron los intentos permitidos.");
    }

    mvwhline(win, 9, 1, ACS_HLINE, 48);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 10, 3, "Presiona cualquier tecla para continuar...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    wgetch(win);
    delwin(win);

    return acceso;
}

static void formulario_nuevo_usuario(WINDOW *win) {
    char nombre[21];
    char clave[21];
    char rol[16];

    while (1) {
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "NUEVO USUARIO DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4, "Usuario    :");
        mvwprintw(win, 6, 4, "Contrasena :");
        mvwprintw(win, 8, 4, "Rol        :");

        mvwhline(win, 11, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 12, 3, "[ENTER] Siguiente campo / Guardar   [Usuario vacio] Cancelar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        ui_leer_campo(win, 4, 18, nombre, 20, 0);

        if (strlen(nombre) == 0) {
            break; // El usuario no escribio nada: se cancela el alta.
        }

        int duplicado = 0;
        for (int i = 0; i < total_usuarios; i++) {
            if (strcmp(nombre, usuarios[i].nombre) == 0) {
                duplicado = 1;
                break;
            }
        }

        ui_leer_campo(win, 6, 18, clave, 20, 2);
        ui_leer_campo(win, 8, 18, rol, 15, 0);
        if (strlen(rol) == 0) strcpy(rol, "Operador");

        if (duplicado || strlen(clave) == 0 || total_usuarios >= MAX_USUARIOS) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            if (duplicado) {
                mvwprintw(win, 10, 4, "Ese usuario ya existe. Intenta con otro nombre.");
            } else if (strlen(clave) == 0) {
                mvwprintw(win, 10, 4, "La contrasena es obligatoria.");
            } else {
                mvwprintw(win, 10, 4, "Limite de usuarios alcanzado.");
            }
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 12, 3, "Presiona una tecla para intentar de nuevo...");
            wrefresh(win);
            wgetch(win);
            continue;
        }

        Usuario *u = &usuarios[total_usuarios];
        strcpy(u->nombre, nombre);
        strcpy(u->clave, clave);
        strcpy(u->rol, rol);
        total_usuarios++;
        guardar_usuario_en_archivo(u);

        char detalle[64];
        snprintf(detalle, sizeof(detalle), "Usuario creado: %s (%s)", nombre, rol);
        auditoria_registrar(usuario_actual(), detalle);

        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "USUARIO CREADO CORRECTAMENTE");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);
        mvwprintw(win, 5, 4, "Usuario : %s", nombre);
        mvwprintw(win, 7, 4, "Rol     : %s", rol);
        mvwhline(win, 11, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 12, 3, "Presiona cualquier tecla para volver al listado...");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);
        wgetch(win);
        break;
    }
}

void modulo_usuarios(void) {
    cargar_usuarios();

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
        mvwprintw(win, 1, 3, "MODULO DE USUARIOS - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-20s %-16s %s", "USUARIO", "ROL", "SESION");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        if (total_usuarios == 0) {
            mvwprintw(win, 6, 3, "No hay usuarios registrados todavia.");
        } else {
            int mostrados = 0;
            for (int i = inicio; i < total_usuarios && mostrados < visibles; i++, mostrados++) {
                int activo = strcmp(usuarios[i].nombre, sesion_activa) == 0;
                mvwprintw(win, 5 + mostrados, 2, "%-20s %-16s %s",
                          usuarios[i].nombre, usuarios[i].rol, activo ? "* conectado" : "");
            }
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo usuario   [Flechas] Desplazar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registrados: %d", total_usuarios);
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);

        if (tecla == CTRLN) {
            formulario_nuevo_usuario(win);
        } else if (tecla == KEY_DOWN) {
            if (inicio + visibles < total_usuarios) inicio++;
        } else if (tecla == KEY_UP) {
            if (inicio > 0) inicio--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

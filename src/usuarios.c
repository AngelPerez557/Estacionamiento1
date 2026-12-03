#include <ncurses.h>
#include <string.h>
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define MAX_INTENTOS 3

typedef struct {
    const char *nombre;
    const char *clave;
    const char *rol;
} Usuario;

// El sistema solo maneja estas dos cuentas fijas.
static const Usuario USUARIOS[] = {
    {"admin",    "admin123",    "Administrador"},
    {"empleado", "empleado123", "Operador"},
};
#define TOTAL_USUARIOS ((int)(sizeof(USUARIOS) / sizeof(USUARIOS[0])))

static char sesion_activa[21] = "";

int usuarios_total(void) {
    return TOTAL_USUARIOS;
}

int usuarios_listar(char destino[][21], int max) {
    int n = (TOTAL_USUARIOS < max) ? TOTAL_USUARIOS : max;
    for (int i = 0; i < n; i++) {
        strncpy(destino[i], USUARIOS[i].nombre, 20);
        destino[i][20] = '\0';
    }
    return n;
}

const char *usuario_actual(void) {
    return sesion_activa;
}

int login_usuario(void) {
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
        for (int i = 0; i < TOTAL_USUARIOS; i++) {
            if (strcmp(usuario, USUARIOS[i].nombre) == 0 && strcmp(contrasena, USUARIOS[i].clave) == 0) {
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

void modulo_usuarios(void) {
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
        mvwprintw(win, 1, 3, "MODULO DE USUARIOS - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-20s %-16s %s", "USUARIO", "ROL", "SESION");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        for (int i = 0; i < TOTAL_USUARIOS; i++) {
            int activo = strcmp(USUARIOS[i].nombre, sesion_activa) == 0;
            mvwprintw(win, 5 + i, 2, "%-20s %-16s %s",
                      USUARIOS[i].nombre, USUARIOS[i].rol, activo ? "* conectado" : "");
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "El sistema maneja unicamente estas dos cuentas fijas.");
        mvwprintw(win, alto - 2, 3, "[ESC/Q] Volver al menu");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = wgetch(win);
        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

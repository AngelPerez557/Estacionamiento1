#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "usuarios.h"
#include "auditoria.h"
#include "ui.h"

#define ARCHIVO_USUARIOS "usuarios.dat"
#define MAX_USUARIOS     50
#define MAX_INTENTOS     3

// El sistema solo admite estos dos roles; no es un campo de texto libre.
static const char *ROLES[] = {"Administrador", "Operador"};
#define TOTAL_ROLES ((int)(sizeof(ROLES) / sizeof(ROLES[0])))

typedef struct {
    char nombre[21];
    char clave[21];
    char rol[16];
    int activo;           // 0 = desactivado: no puede iniciar sesion
} Usuario;

static Usuario usuarios[MAX_USUARIOS];
static int total_usuarios = 0;
static int datos_cargados = 0;
static char sesion_activa[21] = "";
static char rol_activo[16] = "";

static void escribir_usuario(FILE *f, const Usuario *u) {
    fprintf(f, "%s;%s;%s;%d\n", u->nombre, u->clave, u->rol, u->activo);
}

static void guardar_usuario_en_archivo(const Usuario *u) {
    FILE *f = fopen(ARCHIVO_USUARIOS, "a");
    if (!f) return;
    escribir_usuario(f, u);
    fclose(f);
}

// Reescribe el archivo completo (necesario al editar o desactivar).
static void guardar_todos_usuarios(void) {
    FILE *f = fopen(ARCHIVO_USUARIOS, "w");
    if (!f) return;
    for (int i = 0; i < total_usuarios; i++) escribir_usuario(f, &usuarios[i]);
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

            char *campos[4];
            int n = ui_dividir_campos(linea, campos, 4);

            Usuario *u = &usuarios[total_usuarios];
            snprintf(u->nombre, sizeof(u->nombre), "%s", campos[0]);
            snprintf(u->clave,  sizeof(u->clave),  "%s", n > 1 ? campos[1] : "");
            snprintf(u->rol,    sizeof(u->rol),    "%s", n > 2 ? campos[2] : ROLES[1]);
            u->activo = (n > 3) ? atoi(campos[3]) : 1;   // formato anterior: activo por defecto

            total_usuarios++;
        }
        fclose(f);
    }

    // Primera ejecucion: se crean las cuentas por defecto.
    if (total_usuarios == 0) {
        Usuario *admin = &usuarios[0];
        strcpy(admin->nombre, "admin");
        strcpy(admin->clave, "admin123");
        strcpy(admin->rol, ROLES[0]);
        admin->activo = 1;

        Usuario *empleado = &usuarios[1];
        strcpy(empleado->nombre, "empleado");
        strcpy(empleado->clave, "empleado123");
        strcpy(empleado->rol, ROLES[1]);
        empleado->activo = 1;

        total_usuarios = 2;
        guardar_usuario_en_archivo(admin);
        guardar_usuario_en_archivo(empleado);
    }
}

int usuarios_total(void) {
    cargar_usuarios();
    return total_usuarios;
}

int usuarios_listar(char destino[][21], int max) {
    cargar_usuarios();
    int n = 0;
    for (int i = 0; i < total_usuarios && n < max; i++) {
        if (usuarios[i].activo) snprintf(destino[n++], 21, "%s", usuarios[i].nombre);
    }
    return n;
}

const char *usuario_actual(void) {
    return sesion_activa;
}

const char *usuario_rol_actual(void) {
    return rol_activo;
}

int usuario_es_admin(void) {
    return strcmp(rol_activo, ROLES[0]) == 0;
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

        int encontrado = -1;
        int desactivado = 0;
        for (int i = 0; i < total_usuarios; i++) {
            if (strcmp(usuario, usuarios[i].nombre) == 0 && strcmp(contrasena, usuarios[i].clave) == 0) {
                if (usuarios[i].activo) encontrado = i;
                else desactivado = 1;
                break;
            }
        }

        if (encontrado >= 0) {
            acceso = 1;
            strncpy(sesion_activa, usuario, sizeof(sesion_activa) - 1);
            strncpy(rol_activo, usuarios[encontrado].rol, sizeof(rol_activo) - 1);
            auditoria_registrar(usuario, "Inicio de sesion exitoso");
            break;
        }

        intentos++;
        auditoria_registrar(usuario, desactivado ? "Intento de acceso con usuario desactivado"
                                                 : "Intento de acceso fallido");

        wattron(win, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(win, 8, 4, "%-44s", desactivado ? "Usuario desactivado. Consulta al administrador."
                                                  : "Usuario o contrasena incorrectos.");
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
        mvwprintw(win, 6, 4, "Rol: %s", rol_activo);
    } else {
        mvwprintw(win, 5, 4, "Se agotaron los intentos permitidos.");
    }

    mvwhline(win, 9, 1, ACS_HLINE, 48);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 10, 3, "Presiona cualquier tecla para continuar...");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    ui_esperar_tecla(win);
    delwin(win);

    return acceso;
}

// Ventana emergente para elegir uno de los dos roles posibles (no es texto libre).
// Devuelve 1 si se confirmo una seleccion, 0 si se cancelo con ESC.
static int elegir_rol(char *resultado, int max_len) {
    int sel = 0;
    int tecla;
    int confirmado = 0;

    while (1) {
        WINDOW *pop = ui_ventana_centrada(TOTAL_ROLES + 5, 34);

        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "SELECCIONA EL ROL");
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 32);

        for (int i = 0; i < TOTAL_ROLES; i++) {
            if (i == sel) {
                wattron(pop, UI_SELECCION);
                mvwprintw(pop, 3 + i, 2, " %-28s ", ROLES[i]);
                wattroff(pop, UI_SELECCION);
            } else {
                mvwprintw(pop, 3 + i, 2, " %-28s ", ROLES[i]);
            }
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, TOTAL_ROLES + 3, 2, "[ENTER] Elegir   [ESC] Cancelar");
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        tecla = ui_esperar_tecla(pop);
        delwin(pop);

        if (tecla == KEY_UP) {
            sel = (sel == 0) ? TOTAL_ROLES - 1 : sel - 1;
        } else if (tecla == KEY_DOWN) {
            sel = (sel == TOTAL_ROLES - 1) ? 0 : sel + 1;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            confirmado = 1;
            break;
        } else if (tecla == TECLA_ESC) {
            confirmado = 0;
            break;
        }
    }

    if (confirmado) {
        strncpy(resultado, ROLES[sel], max_len - 1);
        resultado[max_len - 1] = '\0';
    }
    return confirmado;
}

static void formulario_nuevo_usuario(WINDOW *win) {
    char nombre[21];
    char clave[21];

    while (1) {
        werase(win);
        box(win, 0, 0);
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "NUEVO USUARIO DEL SISTEMA");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, 66);

        mvwprintw(win, 4, 4, "Usuario    :");
        mvwprintw(win, 6, 4, "Contrasena :");

        mvwhline(win, 11, 1, ACS_HLINE, 66);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 12, 3, "[ENTER] Siguiente campo   [ESC] Cancelar");
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        if (!ui_leer_campo(win, 4, 18, nombre, 20, 0) || strlen(nombre) == 0) {
            break; // ESC o usuario vacio: se cancela el alta.
        }

        int duplicado = 0;
        for (int i = 0; i < total_usuarios; i++) {
            if (strcmp(nombre, usuarios[i].nombre) == 0) {
                duplicado = 1;
                break;
            }
        }

        if (!ui_leer_campo(win, 6, 18, clave, 20, 2)) {
            break; // ESC en la contrasena: se cancela el alta.
        }

        if (duplicado || strlen(clave) == 0 || total_usuarios >= MAX_USUARIOS) {
            wattron(win, COLOR_PAIR(3) | A_BOLD);
            if (duplicado) {
                mvwprintw(win, 9, 4, "Ese usuario ya existe. Intenta con otro nombre.");
            } else if (strlen(clave) == 0) {
                mvwprintw(win, 9, 4, "La contrasena es obligatoria.");
            } else {
                mvwprintw(win, 9, 4, "Limite de usuarios alcanzado.");
            }
            wattroff(win, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(win, 12, 3, "Presiona una tecla para intentar de nuevo...");
            wrefresh(win);
            ui_esperar_tecla(win);
            continue;
        }

        char rol[16];
        if (!elegir_rol(rol, sizeof(rol))) {
            break; // Se cancelo la seleccion de rol: se cancela el alta.
        }

        Usuario *u = &usuarios[total_usuarios];
        strcpy(u->nombre, nombre);
        strcpy(u->clave, clave);
        strcpy(u->rol, rol);
        u->activo = 1;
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
        ui_esperar_tecla(win);
        break;
    }
}

// Cantidad de administradores activos (para no dejar el sistema sin ninguno).
static int admins_activos(void) {
    int n = 0;
    for (int i = 0; i < total_usuarios; i++) {
        if (usuarios[i].activo && strcmp(usuarios[i].rol, ROLES[0]) == 0) n++;
    }
    return n;
}

// Edicion: el nombre de usuario no cambia (lo usan Horario y la bitacora).
// Se puede cambiar la contrasena (vacia = mantener) y el rol.
static void formulario_editar_usuario(WINDOW *win, int indice) {
    Usuario *u = &usuarios[indice];
    int es_propio = strcmp(u->nombre, sesion_activa) == 0;
    char clave[21];

    werase(win);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 3, "EDITAR USUARIO");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    mvwhline(win, 2, 1, ACS_HLINE, 66);
    mvwprintw(win, 4, 4, "Usuario         : %s  (no editable)", u->nombre);
    mvwprintw(win, 6, 4, "Nueva contrasena:");
    mvwprintw(win, 8, 4, "Rol actual      : %s", u->rol);
    mvwhline(win, 11, 1, ACS_HLINE, 66);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, 12, 3, "Vacio = mantener contrasena   [ESC] Cancelar");
    wattroff(win, COLOR_PAIR(3));
    wrefresh(win);

    if (!ui_leer_campo(win, 6, 22, clave, 20, 2)) return;

    char rol[16];
    snprintf(rol, sizeof(rol), "%s", u->rol);
    if (es_propio) {
        // Evita que un administrador se quite a si mismo el acceso por error.
        mvwprintw(win, 9, 4, "(No puedes cambiar tu propio rol.)");
        wrefresh(win);
    } else if (!elegir_rol(rol, sizeof(rol))) {
        return;
    }

    if (strcmp(u->rol, ROLES[0]) == 0 && strcmp(rol, ROLES[0]) != 0 && u->activo && admins_activos() <= 1) {
        ui_mensaje("NO PERMITIDO", "Debe quedar al menos un Administrador activo.");
        return;
    }

    int cambio_clave = strlen(clave) > 0;
    int cambio_rol = strcmp(rol, u->rol) != 0;
    if (!cambio_clave && !cambio_rol) {
        ui_mensaje("SIN CAMBIOS", "No se modifico ningun dato.");
        return;
    }

    if (cambio_clave) snprintf(u->clave, sizeof(u->clave), "%s", clave);
    if (cambio_rol)   snprintf(u->rol, sizeof(u->rol), "%s", rol);
    guardar_todos_usuarios();

    char detalle[96];
    snprintf(detalle, sizeof(detalle), "Usuario editado: %s%s%s", u->nombre,
             cambio_clave ? " (contrasena)" : "", cambio_rol ? " (rol)" : "");
    if (cambio_rol) {
        size_t len = strlen(detalle);
        snprintf(detalle + len, sizeof(detalle) - len, " -> %s", rol);
    }
    auditoria_registrar(usuario_actual(), detalle);
    ui_mensaje("USUARIO ACTUALIZADO", "Los cambios se guardaron correctamente.");
}

static void alternar_activo(int indice) {
    Usuario *u = &usuarios[indice];

    if (strcmp(u->nombre, sesion_activa) == 0) {
        ui_mensaje("NO PERMITIDO", "No puedes desactivar tu propio usuario.");
        return;
    }
    if (u->activo && strcmp(u->rol, ROLES[0]) == 0 && admins_activos() <= 1) {
        ui_mensaje("NO PERMITIDO", "Debe quedar al menos un Administrador activo.");
        return;
    }

    char titulo[48];
    snprintf(titulo, sizeof(titulo), "%s A %s?", u->activo ? "DESACTIVAR" : "REACTIVAR", u->nombre);
    const char *opciones[] = {u->activo ? "Si, desactivar (ya no podra entrar)" : "Si, reactivar", "No"};
    if (ui_elegir_opcion(titulo, opciones, 2) != 0) return;

    u->activo = !u->activo;
    guardar_todos_usuarios();

    char detalle[64];
    snprintf(detalle, sizeof(detalle), "Usuario %s: %s", u->activo ? "reactivado" : "desactivado", u->nombre);
    auditoria_registrar(usuario_actual(), detalle);
}

void modulo_usuarios(void) {
    cargar_usuarios();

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

        if (seleccion >= total_usuarios) seleccion = total_usuarios - 1;
        if (seleccion < inicio) inicio = seleccion;
        if (seleccion >= inicio + visibles) inicio = seleccion - visibles + 1;

        werase(win);
        box(win, 0, 0);

        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(win, 1, 3, "MODULO DE USUARIOS - LISTADO");
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
        mvwhline(win, 2, 1, ACS_HLINE, ancho - 2);

        wattron(win, A_BOLD);
        mvwprintw(win, 3, 2, "%-20s %-16s %-10s %s", "USUARIO", "ROL", "ESTADO", "SESION");
        wattroff(win, A_BOLD);
        mvwhline(win, 4, 1, ACS_HLINE, ancho - 2);

        int mostrados = 0;
        for (int i = inicio; i < total_usuarios && mostrados < visibles; i++, mostrados++) {
            int conectado = strcmp(usuarios[i].nombre, sesion_activa) == 0;
            char linea[96];
            snprintf(linea, sizeof(linea), "%-20s %-16s %-10s %s", usuarios[i].nombre, usuarios[i].rol,
                     usuarios[i].activo ? "Activo" : "INACTIVO", conectado ? "* conectado" : "");
            attr_t estilo = (i == seleccion) ? UI_SELECCION : (usuarios[i].activo ? A_NORMAL : A_DIM);
            wattron(win, estilo);
            mvwprintw(win, 5 + mostrados, 2, "%-*.*s", ancho - 4, ancho - 4, linea);
            wattroff(win, estilo);
        }

        mvwhline(win, alto - 4, 1, ACS_HLINE, ancho - 2);
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, alto - 3, 3, "[Ctrl+N] Nuevo   [E] Editar   [D] Desactivar/Reactivar   [ESC/Q] Volver");
        mvwprintw(win, alto - 2, 3, "Total registrados: %d   Administradores activos: %d", total_usuarios, admins_activos());
        wattroff(win, COLOR_PAIR(3));
        wrefresh(win);

        tecla = ui_leer_tecla(win);

        if (tecla == CTRLN) {
            formulario_nuevo_usuario(win);
        } else if (tecla == 'e' || tecla == 'E') {
            formulario_editar_usuario(win, seleccion);
        } else if (tecla == 'd' || tecla == 'D') {
            alternar_activo(seleccion);
        } else if (tecla == KEY_DOWN) {
            if (seleccion < total_usuarios - 1) seleccion++;
        } else if (tecla == KEY_UP) {
            if (seleccion > 0) seleccion--;
        }

        delwin(win);

        if (tecla == TECLA_ESC || tecla == 'q' || tecla == 'Q') {
            break;
        }
    }
}

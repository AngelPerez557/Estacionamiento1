#include <ncurses.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "ui.h"

#ifdef _WIN32
#include <windows.h>
#endif

int ui_ajustar_tamano(void) {
#ifdef _WIN32
    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(consola, &info)) return 0;

    // Tamanio VISIBLE de la ventana (no el del buffer, que puede ser mas grande).
    int filas    = info.srWindow.Bottom - info.srWindow.Top + 1;
    int columnas = info.srWindow.Right  - info.srWindow.Left + 1;

    // Buffer = ventana: sin barras de desplazamiento ni lineas que se "envuelven"
    // a la fila siguiente (eso es lo que deformaba todo en diagonal).
    if (info.dwSize.X != columnas || info.dwSize.Y != filas) {
        COORD tamanio = {(SHORT)columnas, (SHORT)filas};
        SetConsoleScreenBufferSize(consola, tamanio);
    }

    if (filas == LINES && columnas == COLS) return 0;
    resize_term(filas, columnas);
    clear();
    refresh();
    return 1;
#else
    return 0; // En Linux ncurses recibe SIGWINCH y entrega KEY_RESIZE por su cuenta.
#endif
}

void ui_dimensiones(int *filas, int *columnas) {
    ui_ajustar_tamano();
    getmaxyx(stdscr, *filas, *columnas);
}

int ui_leer_tecla(WINDOW *win) {
    int tecla;
    wtimeout(win, 250);              // revisa el tamanio 4 veces por segundo
    while (1) {
        tecla = wgetch(win);
        if (tecla != ERR) break;
        if (ui_ajustar_tamano()) { tecla = KEY_RESIZE; break; }
    }
    wtimeout(win, -1);               // vuelve a lectura bloqueante normal

    if (tecla == KEY_RESIZE) {       // Linux: limpia restos del tamanio anterior
        clear();
        refresh();
    }
    return tecla;
}

int ui_pantalla_insuficiente(void) {
    int filas, columnas;
    ui_dimensiones(&filas, &columnas);
    if (filas >= UI_FILAS_MIN && columnas >= UI_COLUMNAS_MIN) {
        return 0;
    }

    clear();
    attron(COLOR_PAIR(3) | A_BOLD);
    mvprintw(1, 1, "Ventana demasiado pequenia (%dx%d).", columnas, filas);
    mvprintw(2, 1, "Se necesitan al menos %dx%d. Agranda la ventana...", UI_COLUMNAS_MIN, UI_FILAS_MIN);
    mvprintw(3, 1, "Presiona cualquier tecla para reintentar.");
    attroff(COLOR_PAIR(3) | A_BOLD);
    refresh();
    timeout(500);
    getch();
    timeout(-1);
    return 1;
}

// Mueve una ventana ya dibujada al centro de la pantalla actual y la repinta.
static void recentrar(WINDOW *win) {
    int alto, ancho;
    getmaxyx(win, alto, ancho);
    int y = (LINES - alto) / 2;
    int x = (COLS - ancho) / 2;
    if (y < 0) y = 0;
    if (x < 0) x = 0;
    mvwin(win, y, x);
    touchwin(win);       // marca todo el contenido para volver a pintarlo
    wrefresh(win);
}

int ui_esperar_tecla(WINDOW *win) {
    while (1) {
        int tecla = ui_leer_tecla(win);
        if (tecla != KEY_RESIZE) return tecla;
        recentrar(win);
    }
}

WINDOW *ui_ventana_centrada(int alto, int ancho) {
    int filas, columnas;
    ui_dimensiones(&filas, &columnas);

    if (alto > filas) alto = filas;
    if (ancho > columnas) ancho = columnas;

    int y = (filas - alto) / 2;
    int x = (columnas - ancho) / 2;
    if (y < 0) y = 0;
    if (x < 0) x = 0;

    WINDOW *win = newwin(alto, ancho, y, x);
    keypad(win, TRUE);
    return win;
}

// Nucleo comun de ui_leer_campo / ui_editar_campo.
// "conservar" = 1 mantiene el texto que ya trae el buffer.
static int leer_campo_interno(WINDOW *win, int y, int x, char *buffer, int max_len, int modo, int conservar) {
    int pos = 0;
    int ch;
    int confirmado = 0;

    if (conservar) {
        buffer[max_len] = '\0';           // recorta si el valor precargado es mas largo
        pos = (int)strlen(buffer);
    } else {
        memset(buffer, 0, max_len + 1);
    }
    curs_set(1);

    // Dibuja la caja del campo y el valor inicial (si lo hay).
    wattron(win, COLOR_PAIR(2));
    for (int i = 0; i < max_len; i++) {
        char c = (i < pos) ? (modo == 2 ? '*' : buffer[i]) : ' ';
        mvwaddch(win, y, x + i, c);
    }
    wmove(win, y, x + pos);
    wrefresh(win);

    while (1) {
        ch = ui_leer_tecla(win);

        if (ch == KEY_RESIZE) {          // la ventana cambio de tamanio: recentrar
            recentrar(win);
            wmove(win, y, x + pos);
            wrefresh(win);
            continue;
        } else if (ch == 10 || ch == 13 || ch == KEY_ENTER) {
            confirmado = 1;
            break;
        } else if (ch == TECLA_ESC) {
            buffer[0] = '\0';
            confirmado = 0;
            break;
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                mvwaddch(win, y, x + pos, ' ');
                wmove(win, y, x + pos);
                wrefresh(win);
            }
        } else if (ch == ';') {
            continue; // separador de los .dat: nunca se guarda en un campo
        } else if (isprint(ch) && pos < max_len) {
            char c = (modo == 1) ? (char)toupper(ch) : (char)ch;
            buffer[pos++] = c;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos - 1, modo == 2 ? '*' : c);
            wrefresh(win);
        }
    }

    wattroff(win, COLOR_PAIR(2));
    curs_set(0);
    return confirmado;
}

int ui_leer_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo) {
    return leer_campo_interno(win, y, x, buffer, max_len, modo, 0);
}

int ui_editar_campo(WINDOW *win, int y, int x, char *buffer, int max_len, int modo) {
    return leer_campo_interno(win, y, x, buffer, max_len, modo, 1);
}

int ui_buscar_en_lista(const char *titulo, char (*lineas)[UI_LINEA_MAX], int total) {
    enum { VISIBLES = 10, ANCHO = 70 };
    static int indices[1000];
    if (total > 1000) total = 1000;

    char filtro[32] = "";
    int sel = 0;          // posicion dentro de la lista filtrada
    int inicio = 0;       // primera fila visible (desplazamiento)
    int resultado = -1;

    while (1) {
        int filtrados = 0;
        for (int i = 0; i < total; i++) {
            if (ui_texto_contiene(lineas[i], filtro)) indices[filtrados++] = i;
        }
        if (sel >= filtrados) sel = (filtrados > 0) ? filtrados - 1 : 0;
        if (sel < inicio) inicio = sel;
        if (sel >= inicio + VISIBLES) inicio = sel - VISIBLES + 1;

        WINDOW *pop = ui_ventana_centrada(VISIBLES + 7, ANCHO);
        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "%s", titulo);
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, ANCHO - 2);
        mvwprintw(pop, 3, 2, "Buscar: %s_", filtro);

        if (filtrados == 0) {
            mvwprintw(pop, 5, 2, "Sin coincidencias.");
        }
        for (int i = 0; i < VISIBLES && inicio + i < filtrados; i++) {
            int fila = inicio + i;
            if (fila == sel) wattron(pop, UI_SELECCION);
            mvwprintw(pop, 5 + i, 2, "%-*.*s", ANCHO - 4, ANCHO - 4, lineas[indices[fila]]);
            if (fila == sel) wattroff(pop, UI_SELECCION);
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, VISIBLES + 5, 2, "[Flechas] Mover  [ENTER] Elegir  [ESC] Cancelar  (%d/%d)",
                  filtrados, total);
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        int tecla = ui_esperar_tecla(pop);
        delwin(pop);

        if (tecla == KEY_UP) {
            if (sel > 0) sel--;
        } else if (tecla == KEY_DOWN) {
            if (sel < filtrados - 1) sel++;
        } else if (tecla == KEY_BACKSPACE || tecla == 127 || tecla == 8) {
            size_t len = strlen(filtro);
            if (len > 0) filtro[len - 1] = '\0';
            sel = inicio = 0;
        } else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) {
            if (filtrados > 0) resultado = indices[sel];
            break;
        } else if (tecla == TECLA_ESC) {
            break;
        } else if (tecla != ';' && isprint(tecla) && strlen(filtro) < sizeof(filtro) - 1) {
            size_t len = strlen(filtro);
            filtro[len] = (char)tecla;
            filtro[len + 1] = '\0';
            sel = inicio = 0;
        }
    }

    return resultado;
}

int ui_elegir_opcion(const char *titulo, const char *opciones[], int total) {
    int sel = 0;
    while (1) {
        WINDOW *pop = ui_ventana_centrada(total + 6, 48);
        werase(pop);
        box(pop, 0, 0);
        wattron(pop, COLOR_PAIR(1) | A_BOLD);
        mvwprintw(pop, 1, 2, "%s", titulo);
        wattroff(pop, COLOR_PAIR(1) | A_BOLD);
        mvwhline(pop, 2, 1, ACS_HLINE, 46);

        for (int i = 0; i < total; i++) {
            if (i == sel) wattron(pop, UI_SELECCION);
            mvwprintw(pop, 3 + i, 2, " %-42.42s ", opciones[i]);
            if (i == sel) wattroff(pop, UI_SELECCION);
        }

        wattron(pop, COLOR_PAIR(3));
        mvwprintw(pop, total + 4, 2, "[ENTER] Elegir   [ESC] Cancelar");
        wattroff(pop, COLOR_PAIR(3));
        wrefresh(pop);

        int tecla = ui_esperar_tecla(pop);
        delwin(pop);

        if (tecla == KEY_UP)                                   sel = (sel == 0) ? total - 1 : sel - 1;
        else if (tecla == KEY_DOWN)                            sel = (sel == total - 1) ? 0 : sel + 1;
        else if (tecla == 10 || tecla == 13 || tecla == KEY_ENTER) return sel;
        else if (tecla == TECLA_ESC)                           return -1;
    }
}

void ui_mensaje(const char *titulo, const char *texto) {
    int ancho = (int)strlen(texto) + 8;
    if (ancho < 46) ancho = 46;
    if (ancho > 76) ancho = 76;

    WINDOW *pop = ui_ventana_centrada(8, ancho);
    werase(pop);
    box(pop, 0, 0);
    wattron(pop, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(pop, 1, 3, "%s", titulo);
    wattroff(pop, COLOR_PAIR(1) | A_BOLD);
    mvwhline(pop, 2, 1, ACS_HLINE, ancho - 2);
    wattron(pop, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(pop, 4, 3, "%.*s", ancho - 6, texto);
    wattroff(pop, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(pop, 6, 3, "Presiona cualquier tecla para continuar...");
    wrefresh(pop);
    ui_esperar_tecla(pop);
    delwin(pop);
}

int ui_texto_contiene(const char *texto, const char *buscado) {
    if (buscado[0] == '\0') return 1;

    char t[UI_LINEA_MAX], b[UI_LINEA_MAX];
    int i;
    for (i = 0; texto[i] && i < UI_LINEA_MAX - 1; i++) t[i] = (char)tolower((unsigned char)texto[i]);
    t[i] = '\0';
    for (i = 0; buscado[i] && i < UI_LINEA_MAX - 1; i++) b[i] = (char)tolower((unsigned char)buscado[i]);
    b[i] = '\0';

    return strstr(t, b) != NULL;
}

int ui_dividir_campos(char *linea, char **campos, int max) {
    int n = 0;
    char *p = linea;
    while (n < max) {
        campos[n++] = p;
        char *sep = strchr(p, ';');
        if (!sep) break;
        *sep = '\0';
        p = sep + 1;
    }
    return n;
}

void ui_fecha_hoy(char *destino) {
    time_t ahora = time(NULL);
    strftime(destino, 11, "%Y-%m-%d", localtime(&ahora));
}

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <locale.h>
#include "menu.h"
#include "usuarios.h"
#include "auditoria.h"

#ifdef _WIN32
#include <windows.h>

// Permite ejecutar el .exe por doble clic en Windows sin depender de MSYS2:
// fija TERM y TERMINFO usando una base de datos minima ubicada junto al ejecutable.
static void configurar_terminal_windows(void) {
    char ruta[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, ruta, MAX_PATH);

    if (len > 0 && len < MAX_PATH) {
        char *barra = strrchr(ruta, '\\');
        if (barra) *barra = '\0';

        if (!getenv("TERMINFO")) {
            char terminfo[MAX_PATH + 16];
            snprintf(terminfo, sizeof(terminfo), "%s\\terminfo", ruta);
            _putenv_s("TERMINFO", terminfo);
        }
    }

    if (!getenv("TERM")) {
        _putenv_s("TERM", "xterm-256color");
    }
}
#endif

int main(void) {
#ifdef _WIN32
    configurar_terminal_windows();
#endif

    setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
#ifdef NCURSES_VERSION
    set_escdelay(25); // ESC responde al instante (por defecto ncurses espera ~1 s)
#endif

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);
        // Seleccion: letra negra sobre fondo claro. Si la terminal tiene 16+
        // colores se usa el cian brillante (COLOR_CYAN + 8) para mas contraste.
        init_pair(2, COLOR_BLACK, (COLORS >= 16) ? COLOR_CYAN + 8 : COLOR_CYAN);
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    }

    if (login_usuario()) {
        mostrar_menu();
        auditoria_registrar(usuario_actual(), "Cierre de sesion");
    }

    endwin();
    return 0;
}

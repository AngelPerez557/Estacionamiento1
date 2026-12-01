#include <ncurses.h>
#include "menu.h"
#include "usuarios.h"

int main(void) {
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);
        init_pair(2, COLOR_BLACK, COLOR_CYAN);
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    }

    if (login_usuario()) {
        mostrar_menu();
    }

    endwin();
    return 0;
}

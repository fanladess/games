/* Терминальный фронтенд: POSIX (termios) и Windows (conio). */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../core/game.h"
#ifdef _WIN32
#include <windows.h>
#include <conio.h>
static void term_init(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); DWORD m;
    GetConsoleMode(h, &m); SetConsoleMode(h, m | 4 /* VT */); SetConsoleOutputCP(65001);
}
static int key(void) { return _kbhit() ? _getch() : -1; }
static void pause_ms(int ms) { Sleep(ms); }
#else
#include <termios.h>
#include <unistd.h>
#include <signal.h>
static struct termios old;
static void restore(void) { tcsetattr(0, TCSANOW, &old); printf("\033[?25h\033[0m\n"); }
static void on_signal(int s) { (void)s; exit(0); }
static void term_init(void) {
    tcgetattr(0, &old);
    struct termios t = old;
    t.c_lflag &= ~(ICANON | ECHO); t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &t);
    atexit(restore); signal(SIGINT, on_signal); signal(SIGTERM, on_signal);
}
static int key(void) { unsigned char c; return read(0, &c, 1) == 1 ? c : -1; }
static void pause_ms(int ms) { usleep(ms * 1000); }
#endif

static void draw(Game *g) {
    static const int fg[] = { 30, 97, 94, 95 };
    printf("\033[H");
    for (int y = 0; y < SIDE; y += 2) {
        for (int x = 0; x < SIDE; x++)
            printf("\033[%d;%dm\xe2\x96\x80", fg[game_pixel(g, x, y)], fg[game_pixel(g, x, y + 1)] + 10);
        printf("\033[0m\n");
    }
    printf("%2d : %-2d  %s  %s\033[K\n", game_get(g, "sl"), game_get(g, "sr"),
           game_get(g, "handball") ? "HANDBALL" : "PONG",
           game_get(g, "over?") ? "GAME OVER (r)" : "");
    printf("W/S, I/K - ракетки; 1-6 размер; H режим; R заново; Q выход\033[K\n");
    fflush(stdout);
}
int main(void) {
    Game g;
    if (game_init(&g, (uint32_t)time(0))) return fputs("ошибка скрипта\n", stderr), 1;
    term_init();
    printf("\033[2J\033[?25l");
    for (;;) {
        for (int c; (c = key()) != -1;) {
            int p0 = game_get(&g, "p0"), p1 = game_get(&g, "p1");
            if (c == 'q') return 0;
            if (c == 'w') game_pad(&g, 0, p0 - 2);
            if (c == 's') game_pad(&g, 0, p0 + 2);
            if (c == 'i') game_pad(&g, 1, p1 - 2);
            if (c == 'k') game_pad(&g, 1, p1 + 2);
            if (c >= '1' && c <= '6') game_set(&g, "size", c - '1');
            if (c == 'h') game_set(&g, "handball", !game_get(&g, "handball"));
            if (c == 'r') vm_run(&g.vm, "init");
        }
        if (game_tick(&g)) return 1;
        if (g.vm.beep) { putchar('\a'); g.vm.beep = 0; }
        draw(&g);
        pause_ms(70);
    }
}

#include "game.h"
#include <cstdio>
#include <stdexcept>
#include "pong_lua.h" // генерируется из logic/pong.lua

template <class F> static int guard(F f) {
    try { f(); return 0; }
    catch (const std::exception &e) { std::fprintf(stderr, "script: %s\n", e.what()); return -1; }
}
int game_init(Game *g, uint32_t seed) {
    g->script.seed = seed;
    return guard([&] {
        g->script.load(std::string((const char *)logic_pong_lua, sizeof logic_pong_lua));
        g->script.call("init");
    });
}
int game_restart(Game *g) { return guard([&] { g->script.call("init"); }); }
int game_tick(Game *g) { return guard([&] { g->script.call("step"); }); }
bool game_beep(Game *g) { bool b = g->script.beep; g->script.beep = false; return b; }
int game_get(Game *g, const char *n) { return g->script.get(n); }
void game_set(Game *g, const char *n, int v) { g->script.set(n, v); }
void game_pad(Game *g, int player, int y) {
    int max = 39 - game_get(g, "size");
    game_set(g, player ? "p1" : "p0", y < 0 ? 0 : y > max ? max : y);
}
int game_pixel(Game *g, int x, int y) {
    int size = game_get(g, "size"), hb = game_get(g, "handball");
    if (x == game_get(g, "bx") && y == game_get(g, "by")) return C_BALL;
    if (x == 0 || (x == SIDE - 1 && !hb)) {
        int p = game_get(g, x ? "p1" : "p0");
        return y >= p && y <= p + size ? C_PAD : C_BLACK;
    }
    if (x == SIDE - 1) return C_WALL;
    return y == 0 || y == SIDE - 1 ? C_WALL : C_BLACK;
}

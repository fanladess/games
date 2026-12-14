#include "game.h"
#include "pong_fs.h" /* генерируется из logic/pong.fs */

int game_get(Game *g, const char *n) { int32_t *p = vm_var(&g->vm, n); return p ? *p : 0; }
void game_set(Game *g, const char *n, int v) { int32_t *p = vm_var(&g->vm, n); if (p) *p = v; }

int game_init(Game *g, uint32_t seed) {
    static char src[sizeof logic_pong_fs + 1];
    for (unsigned i = 0; i < sizeof logic_pong_fs; i++) src[i] = (char)logic_pong_fs[i];
    if (vm_load(&g->vm, src)) return -1;
    g->vm.seed = seed;
    game_set(g, "size", 3);
    return vm_run(&g->vm, "init");
}
int game_tick(Game *g) { return vm_run(&g->vm, "step"); }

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

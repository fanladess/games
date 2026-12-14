/* WASM-фронтенд: экспортирует ядро в JavaScript. */
#include <emscripten.h>
#include "../core/game.h"
static Game g;
EMSCRIPTEN_KEEPALIVE int web_init(unsigned seed) { return game_init(&g, seed); }
EMSCRIPTEN_KEEPALIVE int web_tick(void) { g.vm.beep = 0; game_tick(&g); return g.vm.beep; }
EMSCRIPTEN_KEEPALIVE int web_pixel(int x, int y) { return game_pixel(&g, x, y); }
EMSCRIPTEN_KEEPALIVE int web_get(const char *n) { return game_get(&g, n); }
EMSCRIPTEN_KEEPALIVE void web_set(const char *n, int v) { game_set(&g, n, v); }
EMSCRIPTEN_KEEPALIVE void web_pad(int p, int y) { game_pad(&g, p, y); }

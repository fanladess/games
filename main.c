/* Ядро: окно, ввод, звук (SDL3) и запуск игровой логики на Lua. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define LOGICAL_W 40  /* поле 40x40 и 8 строк под счёт */
#define LOGICAL_H 48
#define STEP (1.0 / 60.0) /* фиксированный шаг логики */

static SDL_Renderer *renderer;
static SDL_AudioStream *audio;
static bool lua_failed; /* код возврата программы */
static lua_State *L;
static bool running;
static Uint64 last;
static double acc;

/* key("w") -> true, если клавиша нажата (физическая клавиша, раскладка не важна) */
static int l_key(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    SDL_Scancode sc = SDL_GetScancodeFromName(name);
    if (sc == SDL_SCANCODE_UNKNOWN) return luaL_error(L, "unknown key '%s'", name);
    lua_pushboolean(L, SDL_GetKeyboardState(NULL)[sc]);
    return 1;
}
static int l_rect(lua_State *L) {
    SDL_FRect r = {(float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2),
                   (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)};
    SDL_RenderFillRect(renderer, &r);
    return 0;
}
static int l_color(lua_State *L) {
    SDL_SetRenderDrawColor(renderer, (Uint8)luaL_checkinteger(L, 1),
                           (Uint8)luaL_checkinteger(L, 2), (Uint8)luaL_checkinteger(L, 3), 255);
    return 0;
}
static int l_beep(lua_State *L) { /* короткий меандр 500 Гц */
    Sint16 wave[1323];
    (void)L;
    if (!audio) return 0;
    for (int i = 0; i < 1323; i++) wave[i] = (i / 44) % 2 ? 2500 : -2500;
    SDL_PutAudioStreamData(audio, wave, sizeof wave);
    return 0;
}

/* Вызов функции Lua; false при ошибке (сообщение выводится). Отсутствующая функция - не ошибка. */
static bool call(const char *fn, int nargs, double a, double b) {
    lua_getglobal(L, fn);
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return true; }
    if (nargs > 0) lua_pushnumber(L, a);
    if (nargs > 1) lua_pushnumber(L, b);
    if (lua_pcall(L, nargs, 0, 0) != LUA_OK) {
        fprintf(stderr, "Lua: %s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
        lua_failed = true;
        return false;
    }
    return true;
}

/* Один кадр: ввод, шаги логики, рисование. */
static void frame(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) running = false;
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE) running = false;
        if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            float wx = e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.x : e.button.x;
            float wy = e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.y : e.button.y, x, y;
            SDL_RenderCoordinatesFromWindow(renderer, wx, wy, &x, &y); /* мышь и касание */
            running = running && call("mouse", 2, x, y);
        }
    }
    Uint64 now = SDL_GetTicks();
    acc += (double)(now - last) / 1000.0;
    last = now;
    if (acc > 0.25) acc = 0.25; /* после долгой паузы не догоняем */
    for (; acc >= STEP && running; acc -= STEP) running = call("update", 1, STEP, 0);

    SDL_SetRenderDrawColor(renderer, 25, 25, 25, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    running = running && call("draw", 0, 0, 0);
    SDL_RenderPresent(renderer);
}

int main(int argc, char **argv) {
    char path[1024];
    const char *base = SDL_GetBasePath();
    snprintf(path, sizeof path, "%sgame.lua", base ? base : "");
    if (argc > 1) snprintf(path, sizeof path, "%s", argv[1]);

    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Window *window = SDL_CreateWindow("PONG", 600, 720, SDL_WINDOW_RESIZABLE);
    renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    if (!renderer) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_SetRenderLogicalPresentation(renderer, LOGICAL_W, LOGICAL_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(renderer, 1);
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) { /* без звука игра тоже работает */
        SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, 44100};
        audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
        if (audio) SDL_ResumeAudioStreamDevice(audio);
    }

    L = luaL_newstate();
    luaL_openlibs(L);
    lua_register(L, "rect", l_rect); /* функции регистрируются до загрузки скрипта */
    lua_register(L, "color", l_color);
    lua_register(L, "key", l_key);
    lua_register(L, "beep", l_beep);
    running = luaL_dofile(L, path) == LUA_OK || luaL_dofile(L, "game.lua") == LUA_OK;
    if (!running) { fprintf(stderr, "Lua: %s\n", lua_tostring(L, -1)); lua_failed = true; }
    last = SDL_GetTicks();

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame, 0, 1); /* в браузере цикл ведёт сам браузер */
#else
    while (running) { frame(); SDL_Delay(1); }
#endif
    lua_close(L);
    if (audio) SDL_DestroyAudioStream(audio);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return lua_failed ? 1 : 0;
}

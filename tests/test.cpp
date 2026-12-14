#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include "../core/game.h"

static bool fails(const char *code) {
    Script s;
    try { s.load(code); } catch (const std::runtime_error &) { return true; }
    return false;
}
static void unit_script() {
    Script s;
    s.load("x = 2 + 3 * 4  y = -7 // 2  z = -7 % 2 "
           "function f(n) if n <= 1 then return 1 end return n * f(n - 1) end "
           "r = f(5)  i = 0 while i < 10 do i = i + 1 end");
    assert(s.get("x") == 14 && s.get("y") == -4 && s.get("z") == 1);
    assert(s.get("r") == 120 && s.get("i") == 10);
    assert(fails("x = ") && fails("x = nope") && fails("x = 1 // 0"));
    assert(fails("x = 1 + true") && fails("while true do end"));
    assert(fails("function f() f() end f()"));
}
static void integration(void) {
    static Game g;
    assert(!game_init(&g, 1));
    game_set(&g, "bx", 1); game_set(&g, "by", 18); game_set(&g, "vy", 0);
    assert(!game_tick(&g) && game_get(&g, "dx") == 1 && game_get(&g, "sr") == 0);
    assert(!game_init(&g, 1));
    game_set(&g, "bx", 1); game_set(&g, "by", 5); game_set(&g, "vy", 0);
    assert(!game_tick(&g) && game_get(&g, "sr") == 1);
}
/* Тестирование свойств: случайные действия не нарушают инварианты. */
static void properties(void) {
    static Game g;
    for (unsigned seed = 1; seed <= 300; seed++) {
        srand(seed);
        assert(!game_init(&g, seed));
        game_set(&g, "size", rand() % 6);
        game_set(&g, "handball", rand() % 2);
        for (int i = 0; i < 1000; i++) {
            game_pad(&g, rand() % 2, rand() % 100 - 30);
            if (rand() % 50 == 0) game_set(&g, "size", rand() % 6);
            int before = game_get(&g, "sl") + game_get(&g, "sr");
            assert(!game_tick(&g));
            int bx = game_get(&g, "bx"), by = game_get(&g, "by");
            int sl = game_get(&g, "sl"), sr = game_get(&g, "sr");
            assert(bx >= 1 && bx <= 38 && by >= 0 && by <= 39);
            assert(sl <= 15 && sr <= 15 && sl + sr - before >= 0 && sl + sr - before <= 1);
            for (const char *p = "01"; *p; p++) {
                int y = game_get(&g, *p == '0' ? "p0" : "p1");
                assert(y >= 0 && y <= 39 - game_get(&g, "size"));
            }
        }
    }
}
int main(void) {
    unit_script(); integration(); properties();
    puts("OK");
    return 0;
}

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../core/game.h"

static void unit_vm(void) {
    static VM vm;
    assert(!vm_load(&vm, "var x : f 2 3 + 4 * x ! ;") && !vm_run(&vm, "f"));
    assert(*vm_var(&vm, "x") == 20);
    assert(!vm_load(&vm, "var x : f 0 if 1 else 2 then x ! ;") && !vm_run(&vm, "f"));
    assert(*vm_var(&vm, "x") == 2);
    assert(vm_load(&vm, ": f nope ;") == -1);
    assert(vm_load(&vm, ": f 1 if ;") == -1);
    assert(!vm_load(&vm, ": f drop ;") && vm_run(&vm, "f") == -1);
    assert(!vm_load(&vm, ": f f ;") && vm_run(&vm, "f") == -1);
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
            assert(!game_tick(&g) && g.vm.sp == 0);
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
    unit_vm(); integration(); properties();
    puts("OK");
    return 0;
}

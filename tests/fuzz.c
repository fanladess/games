/* libFuzzer: произвольный скрипт не должен ронять ВМ. */
#include <stdlib.h>
#include <string.h>
#include "../core/vm.h"
int LLVMFuzzerTestOneInput(const uint8_t *d, size_t n) {
    static VM vm;
    char *s = malloc(n + 1);
    if (!s) return 0;
    memcpy(s, d, n); s[n] = 0;
    if (!vm_load(&vm, s)) vm_run(&vm, "f");
    free(s);
    return 0;
}

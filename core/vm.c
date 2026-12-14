/* Мини-Forth: компиляция в шитый код и стековый интерпретатор. */
#include <stdlib.h>
#include <string.h>
#include "vm.h"

enum { LIT, CALL, JZ, JMP, RET, ADD, SUB, MUL, DIV, MOD, EQ, LT, GT, AND, OR,
       DUP, DROP, SWAP, OVER, FETCH, STORE, RND, BEEP, NPRIM };
static const char *prim[NPRIM] = { 0, 0, 0, 0, 0, "+", "-", "*", "/", "mod", "=",
    "<", ">", "and", "or", "dup", "drop", "swap", "over", "@", "!", "rnd", "beep" };

static Word *find(VM *vm, const char *n) {
    for (int i = 0; i < vm->nwords; i++)
        if (!strcmp(vm->words[i].name, n)) return &vm->words[i];
    return 0;
}
static int emit(VM *vm, int32_t x) {
    if (vm->here >= VM_CODE) return -1;
    vm->code[vm->here++] = x;
    return 0;
}
static int token(const char **s, char *out) { /* 1 - слово, 0 - конец, -1 - длинное */
    int n = 0;
    for (;;) {
        while (**s && (unsigned char)**s <= ' ') (*s)++;
        if (**s != '\\') break;
        while (**s && **s != '\n') (*s)++;
    }
    while ((unsigned char)**s > ' ') {
        if (n >= 15) return -1;
        out[n++] = *(*s)++;
    }
    out[n] = 0;
    return n > 0;
}
int vm_load(VM *vm, const char *src) {
    char t[16];
    int r, def = 0, depth = 0, fix[16];
    memset(vm, 0, sizeof *vm);
    vm->seed = 1;
    while ((r = token(&src, t)) > 0) {
        Word *w = find(vm, t);
        char *end;
        long num = strtol(t, &end, 10);
        int p = 0;
        for (int i = ADD; i < NPRIM; i++) if (!strcmp(t, prim[i])) p = i;
        if (!strcmp(t, "var") || !strcmp(t, ":")) {
            int is_var = t[0] == 'v';
            if (def || token(&src, t) != 1 || vm->nwords >= VM_WORDS) return -1;
            w = &vm->words[vm->nwords++];
            strcpy(w->name, t);
            w->is_var = is_var;
            w->addr = is_var ? vm->nwords - 1 : vm->here;
            def = !is_var;
        } else if (!def) return -1;
        else if (!strcmp(t, ";")) { if (depth || emit(vm, RET)) return -1; def = 0; }
        else if (!strcmp(t, "if")) {
            if (depth >= 16 || emit(vm, JZ)) return -1;
            fix[depth++] = vm->here;
            if (emit(vm, 0)) return -1;
        } else if (!strcmp(t, "else")) {
            if (!depth || emit(vm, JMP) || emit(vm, 0)) return -1;
            vm->code[fix[depth - 1]] = vm->here;
            fix[depth - 1] = vm->here - 1;
        } else if (!strcmp(t, "then")) {
            if (!depth) return -1;
            vm->code[fix[--depth]] = vm->here;
        } else if (p) { if (emit(vm, p)) return -1; }
        else if (w) { if (emit(vm, w->is_var ? LIT : CALL) || emit(vm, w->addr)) return -1; }
        else if (!*end) { if (emit(vm, LIT) || emit(vm, (int32_t)num)) return -1; }
        else return -1;
    }
    return r < 0 || def ? -1 : 0;
}
static uint32_t next(VM *vm) { /* xorshift32: одинаков на всех платформах */
    uint32_t x = vm->seed ? vm->seed : 1;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return vm->seed = x;
}
#define NEED(n) if (vm->sp < (n)) return -1
#define PUSH(v) do { int32_t v_ = (v); if (vm->sp >= VM_STACK) return -1; vm->st[vm->sp++] = v_; } while (0)
#define BIN(e) do { NEED(2); b = vm->st[--vm->sp]; a = vm->st[vm->sp - 1]; vm->st[vm->sp - 1] = (e); } while (0)
#define U (uint32_t)
int vm_run(VM *vm, const char *word) {
    Word *w = find(vm, word);
    if (!w || w->is_var) return -1;
    int ip = w->addr;
    int32_t a, b;
    vm->sp = vm->rp = 0;
    for (int steps = 0; steps < 100000; steps++) {
        if (ip < 0 || ip >= vm->here) return -1;
        switch (vm->code[ip++]) {
        case LIT: PUSH(vm->code[ip++]); break;
        case CALL: if (vm->rp >= VM_STACK) return -1; vm->rs[vm->rp++] = ip + 1; ip = vm->code[ip]; break;
        case JZ: NEED(1); ip = vm->st[--vm->sp] ? ip + 1 : vm->code[ip]; break;
        case JMP: ip = vm->code[ip]; break;
        case RET: if (!vm->rp) return 0; ip = vm->rs[--vm->rp]; break;
        case ADD: BIN((int32_t)(U a + U b)); break;
        case SUB: BIN((int32_t)(U a - U b)); break;
        case MUL: BIN((int32_t)(U a * U b)); break;
        case DIV: BIN(b == 0 ? 0 : b == -1 ? (int32_t)(0u - U a) : a / b); break;
        case MOD: BIN(b == 0 || b == -1 ? 0 : a % b); break;
        case EQ: BIN(a == b); break;
        case LT: BIN(a < b); break;
        case GT: BIN(a > b); break;
        case AND: BIN(a && b); break;
        case OR: BIN(a || b); break;
        case DUP: NEED(1); PUSH(vm->st[vm->sp - 1]); break;
        case DROP: NEED(1); vm->sp--; break;
        case SWAP: NEED(2); a = vm->st[vm->sp - 1]; vm->st[vm->sp - 1] = vm->st[vm->sp - 2]; vm->st[vm->sp - 2] = a; break;
        case OVER: NEED(2); PUSH(vm->st[vm->sp - 2]); break;
        case FETCH: NEED(1); a = vm->st[vm->sp - 1]; if (a < 0 || a >= VM_WORDS) return -1; vm->st[vm->sp - 1] = vm->data[a]; break;
        case STORE: NEED(2); a = vm->st[--vm->sp]; b = vm->st[--vm->sp]; if (a < 0 || a >= VM_WORDS) return -1; vm->data[a] = b; break;
        case RND: NEED(1); a = vm->st[vm->sp - 1]; vm->st[vm->sp - 1] = a > 0 ? (int32_t)(next(vm) % U a) : 0; break;
        case BEEP: vm->beep = 1; break;
        default: return -1;
        }
    }
    return -1;
}
int32_t *vm_var(VM *vm, const char *name) {
    Word *w = find(vm, name);
    return w && w->is_var ? &vm->data[w->addr] : 0;
}

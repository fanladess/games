#ifndef VM_H
#define VM_H
#include <stdint.h>
#define VM_CODE 2048
#define VM_WORDS 96
#define VM_STACK 64
typedef struct { char name[16]; int32_t addr, is_var; } Word;
typedef struct {
    int32_t code[VM_CODE], data[VM_WORDS], st[VM_STACK], rs[VM_STACK];
    Word words[VM_WORDS];
    int here, nwords, sp, rp, beep;
    uint32_t seed;
} VM;
/* Все функции возвращают 0 при успехе, -1 при ошибке. */
int vm_load(VM *vm, const char *src);
int vm_run(VM *vm, const char *word);
int32_t *vm_var(VM *vm, const char *name);
#endif

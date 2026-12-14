#ifndef GAME_H
#define GAME_H
#include "vm.h"
#define SIDE 40
enum { C_BLACK, C_BALL, C_PAD, C_WALL };
typedef struct { VM vm; } Game;
int game_init(Game *g, uint32_t seed);      /* новая партия */
int game_tick(Game *g);                     /* один шаг логики */
void game_pad(Game *g, int player, int y);  /* положение ракетки */
int game_get(Game *g, const char *var);
void game_set(Game *g, const char *var, int value);
int game_pixel(Game *g, int x, int y);      /* цвет точки поля 40x40 */
#endif

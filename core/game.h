// Интерфейс игры, общий для всех платформ.
#pragma once
#include "script.hpp"
#define SIDE 40
enum { C_BLACK, C_BALL, C_PAD, C_WALL };
struct Game { Script script; };
int game_init(Game *g, uint32_t seed);      // 0 - успех
int game_restart(Game *g);
int game_tick(Game *g);
bool game_beep(Game *g);                    // был ли звук (сбрасывает флаг)
void game_pad(Game *g, int player, int y);
int game_get(Game *g, const char *var);
void game_set(Game *g, const char *var, int value);
int game_pixel(Game *g, int x, int y);

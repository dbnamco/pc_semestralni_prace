#ifndef BOARD_H
#define BOARD_H
#include "common.h"

int board_is_dark(int row, int col);
int piece_color(int piece);
int piece_is_dame(int piece);
void board_init(Game *g, int n);
int board_count(const Game *g, Color who);
void board_print(const Game *g);
void board_print_marked(const Game *game, const char marks[MAX_N][MAX_N]);

#endif
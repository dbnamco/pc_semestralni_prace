#ifndef MINIMAX_H
#define MINIMAX_H
#include "common.h"

/* ohodnoceni vyhry a prohy, vetsi nez jakekoli ohodnoceni
podle poctu kamenu, aby hra byla vzdy lepsi a prohra vzdy horsi nez jakykoli nekoncovy stav*/
#define MINIMAX_WIN_SCORE 1000000

/* eval = (kameny soupere) - (kameny maximalizujiciho hrace)
   pocitaji se kameny i damy
*/
int minimax_evaluate(const Game *game, Color max_player);

/* vybere tah pro hrace, ktery je ve hre na tahu, vraci 1 a vyplni *best_move nebo 0 pokud nema legalni tah*/
int minimax_choose(const Game *game, Move *best_move);

#endif
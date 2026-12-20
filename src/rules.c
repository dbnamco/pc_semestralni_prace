#ifndef RULES_H
#define RULES_H
#include "common.h"

/* vygeneruje vsechny legalni tahy hrace na tahu
   vraci jejich pocet, zahrnuje povinne brani a prednost brani damou*/
int rules_generate_moves(const Game *game, Move *moves);

/*
   najde mezi legalnimi tahy ten, ktery hrac zadal, vraci 1 a doplni *full
   (vcetne brani), jinak 0
*/
int rules_find_legal(const Game *game, const Move *wanted, Move *full);

/* provede uz overeny tah (presun, brani, promena, pocitadlo, stridani hracu)*/
void rules_apply_move(Game *game, const Move *move);

/* vyhodnoti zda hra skoncila a kdo vyhral*/
Result rules_result(const Game *game);

#endif
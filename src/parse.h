#ifndef PARSE_H
#define PARSE_H
#include "common.h"

/* vsechny parse_* vraci 0= OK, nenulovy = chyba */

/* "8" -> *n = 8. povolney je jen sude cislo */
int parse_size(const char *text, int *n);

/* "human" | "minimax" | "minimax,4" -> *p. hloubka >= 0, vychozi = 3 */
int parse_player(const char *text, Player *p);

/* "c3-b4" (i " C3 - B4 ") -> *m (interni indexy podle common.h)
kontroluje jen format a rozsah desky n, NE legalitu tahu*/
int parse_move(const char *text, int n, Move *m);

/* opak parse_move: tah -> "c3-b4". buf musi mit alespon 16 znaku */
void move_to_str(const Move *m, int n, char *buf);

#endif
#include <stdlib.h>
#include "board.h"
#include "rules.h"

#define DIRECTION_COUNT 4

/* limit tahu bez pokroku podle zadani*/
#define NO_PROGRESS_LIMIT(size) (2 * (size) * (size))

static const int DIRECTIONS[DIRECTION_COUNT][2] = {
   { -1, -1}, { -1, 1}, { 1, -1}, { 1, 1}
};

/* ------ RAZENI TAHU ------*/

/*
   bily: shora dolu a zleva do prava
   cerny: presne opacne
   zdroje a cile pro cerneho sestupne
*/
static Color sort_color = WHITE;

static int compare_moves(const void *first, const void *second){
   const Move *a = (const Move *)first;
   const Move *b = (const Move *)second;
   int direction_sign = (sort_color == WHITE) ? 1 : -1;

   if (a->r1 != b->r1) return direction_sign * (a->r1 - b->r1);
   if (a->c1 != b->c1) return direction_sign * (a->c1 - b->c1);
   if (a->r2 != b->r2) return direction_sign * (a->r2 - b->r2);
   return direction_sign * (a->c2 - b->c2);
}

/* ------ POMOCNE FUNKCE ------*/

static Color opponent_of(Color color){
   return (color == WHITE) ? BLACK : WHITE;
}

/* zmena radku pri pohybu vpred - bily nahoru, cerny dolu*/
static int forward_row_step(Color color){
   return (color == WHITE) ? -1 : 1;
}


static int in_bounds(const Game *game, int row, int col){
   return row >= 0 && row < game->n && col >= 0 && col < game->n;
}

static int is_empty(const Game *game, int row, int col){
   return in_bounds(game, row, col) && game->board[row][col] == EMPTY;
}
/* na poli stoji figurka soupere*/
static int is_enemy(const Game *game, int row, int col){
   return in_bounds(game, row, col) && piece_color(game->board[row][col]) == (int)opponent_of(game->turn);
}

/* prida tah do pole, pri preteceni zahodi tah*/
static void add_move(Move *moves, int *count, int from_row, int from_col, int to_row,
                     int to_col, int is_capture, int captured_row, int captured_col){
                        Move *move;
                        if (*count >= MAX_MOVES) return;
                        move = &moves[*count];
                        move->r1 = from_row;
                        move->c1 = from_col;
                        move->r2 = to_row;
                        move->c2 = to_col;
                        move->is_capture = is_capture;
                        move->cap_r = captured_row;
                        move->cap_c = captured_col;
                        (*count)++;
                     }

/* ------ TAHY BEZ BRANI ------*/   

/* bezny kamen: o jedno pole diagonalne vpred, pokud je prazdno*/
static void add_man_steps(const Game *game, Move *moves, int *count, int row, int col){
   int row_step = forward_row_step(game->turn);
   int col_step;

   for (col_step = -1; col_step <= 1; col_step += 2){
      int to_row = row + row_step;
      int to_col = col + col_step;

      if (is_empty(game, to_row, to_col)){
         add_move(moves, count, row, col, to_row, to_col, 0, -1, -1);
      }
   }
}
/* dama: po kazde diagonale na libovolne pole, dokud jsou pole prazdna*/
static void add_dame_steps(const Game *game, Move *moves, int *count, int row, int col){
   int direction;

   for (direction = 0; direction <DIRECTION_COUNT; direction++){
      int row_step = DIRECTIONS[direction][0];
      int col_step= DIRECTIONS[direction][1];
      int to_row = row + row_step;
      int to_col = col + col_step;

      while(is_empty(game, to_row, to_col)){
         add_move(moves,count, row, col, to_row, to_col, 0, -1, -1);
         to_row += row_step;
         to_col += col_step;
      }
   }
}

/* ------ BRANI ------*/

/* bezny kamen: souper na sousednim poli a hned za nim volno
   kamen pristane vzdy primo za branym kamenem
   bezny kamen jen vpred a pozadu jen dama*/
static void add_man_captures(const Game *game, Move *moves, int *count, int row, int col){
   int direction;

   for (direction = 0; direction < DIRECTION_COUNT; direction++){
      int row_step = DIRECTIONS[direction][0];
      int col_step = DIRECTIONS[direction][1];
      int enemy_row = row + row_step;
      int enemy_col = col + col_step;
      int landing_row = row + 2 * row_step;
      int landing_col = col + 2 * col_step;

      if (row_step != forward_row_step(game->turn)) continue;

      if (is_enemy(game, enemy_row, enemy_col) &&
          is_empty(game,landing_row, landing_col)){
            add_move(moves, count, row, col, landing_row, landing_col, 1, enemy_row, enemy_col);
          }
   }
}

/* dama: podiagonale preskoci prazdna pole, narazili na kamen/damu soupere a za tim je volno, muze na jakomkoliv volnem poli za nim
(az po prvni prekazku)*/
static void add_dame_captures(const Game *game, Move *moves, int *count, int row, int col){
   int direction;
   for (direction = 0; direction < DIRECTION_COUNT; direction++){
      int row_step = DIRECTIONS[direction][0];
      int col_step = DIRECTIONS[direction][1];
      int scan_row = row + row_step;
      int scan_col = col + col_step;
      int landing_row, landing_col;

      /* preckoceni przadneho pole mezi damou a prvni figurkou*/
      while (is_empty(game, scan_row, scan_col)) {
         scan_row += row_step;
         scan_col += col_step;
      }
      /* okraj nebo vlsatni*/
      if (!is_enemy(game, scan_row, scan_col)) continue;

      landing_row = scan_row + row_step;
      landing_col = scan_col + col_step;
      while(is_empty(game, landing_row, landing_col)){
         add_move(moves, count, row, col, landing_row, landing_col, 1, scan_row, scan_col);
         landing_row += row_step;
         landing_col += col_step;
      }
   }
}
/* ------ POVINNE BRANI ------*/

/*
   pokud existuje brani damou, tak zustane jen brani damou
   pokud jakekoliv brani, tak pouze brani
   jinak vsechny tahy
*/
static int keep_only_mandatory_captures(const Game *game, Move *moves, int count){
   int has_capture = 0;
   int has_dame_capture = 0;
   int index, kept = 0;

   for (index = 0; index < count; index++) {
      if (!moves[index].is_capture) continue;
      has_capture = 1;
      if (piece_is_dame(game->board[moves[index].r1][moves[index].c1])){
         has_dame_capture = 1;
      }
   }
   if (!has_capture) return count;

   for (index = 0; index < count; index++){
      int by_dame = piece_is_dame(game->board[moves[index].r1][moves[index].c1]);
      int keep = moves[index].is_capture && (!has_dame_capture || by_dame);

      if (keep) moves[kept++] = moves[index];
   }
   return kept;
}

/* ------ VEREJNE FUNKCE ------ */

int rules_generate_moves(const Game *game, Move *moves){
   int count = 0;
   int row, col;

   for (row = 0; row < game->n; row++){
      for (col = 0; col < game->n; col++){
         int piece = game->board[row][col];

         if (piece == EMPTY || piece_color(piece) != (int)game->turn) continue;

         if (piece_is_dame(piece)) {
            add_dame_steps(game, moves, &count, row, col);
            add_dame_captures(game, moves, &count, row, col);
         } else {
            add_man_steps(game, moves, &count, row, col);
            add_man_captures(game, moves, &count, row, col);
         }
      }
   }
   count = keep_only_mandatory_captures(game, moves, count);

   sort_color = game->turn;
   qsort(moves, (size_t)count, sizeof(Move), compare_moves);
   return count;
}

int rules_find_legal(const Game *game, const Move *wanted, Move *full){
   Move moves[MAX_MOVES];
   int count = rules_generate_moves(game, moves);
   int index;

   for (index = 0; index < count; index++){
      if (moves[index].r1 == wanted->r1 && moves[index].c1 == wanted->c1 &&
          moves[index].r2 == wanted->r2 && moves[index].c2 == wanted->c2) {
            *full = moves[index];
            return 1;
          }
   }
   return 0;
}

void rules_apply_move(Game *game, const Move *move){
   int piece = game->board[move->r1][move->c1];
   int made_progress = 0;

   game->board[move->r1][move->c1] = EMPTY;

   if (move->is_capture){
      game->board[move->cap_r][move->cap_c] = EMPTY;
      made_progress = 1;
   }

   /* promena na damu */
   if (piece == W_MAN && move->r2 == 0){
      piece = W_DAME;
      made_progress = 1;
   } else if (piece == B_MAN && move->r2 == game->n - 1) {
      piece = B_DAME;
      made_progress = 1;
   }
   game->board[move->r2][move->c2] = piece;

   /* pokrok = brani nebo promena*/
   if (made_progress){
      game->no_progress = 0;
   } else {
      game->no_progress++;
   }
   game->turn = opponent_of(game->turn);
}

Result rules_result(const Game *game){
   Move moves[MAX_MOVES];

   /* kdo nema kamen nebo legalni tah vyhrava */
   if(board_count(game, WHITE) == 0) return RES_WHITE_WINS;
   if(board_count(game, BLACK) == 0) return RES_BLACK_WINS;
   if(rules_generate_moves(game, moves) == 0){
      return (game->turn == WHITE) ? RES_WHITE_WINS : RES_BLACK_WINS;
   }

   if (game->no_progress >= NO_PROGRESS_LIMIT(game->n)) return RES_DRAW;
   return RES_NONE;
}
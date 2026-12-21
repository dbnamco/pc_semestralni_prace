#include "board.h"
#include "rules.h"
#include "minimax.h"

/* hodnoty vetsi nez jakekoli vetsi mozne skore, slouzi jako
pocatecni "nejhorsi mozno" hodnoty pri hledani max a min */
#define SCORE_BELOW_ANY (-MINIMAX_WIN_SCORE - 1)
#define SCORE_ABOVE_ANY ( MINIMAX_WIN_SCORE + 1)

/* ------ POMOCNE FUNKCE ------ */
static Color opponent_of(Color color){
    return (color == WHITE) ? BLACK : WHITE;
}

/* skore koncove pozice z pohledu max_player
   vyhra = +MINIMAX_WIN_SCORE, prohra = -MINIMAX_WIN_SCORE remiza = 0*/
static int terminal_score(Result result, Color max_player){
    Color winner;

    if (result == RES_DRAW) return 0;
    winner = (result == RES_WHITE_WINS) ? WHITE : BLACK;
    return (winner == max_player) ? MINIMAX_WIN_SCORE : -MINIMAX_WIN_SCORE;
}

/* ------ OHODNOCENI POZICE ------ */
int minimax_evaluate (const Game *game, Color max_player) {
    Color min_player = opponent_of(max_player);

    /* eval(s) = minstones(s) - maxstones(s)*/
    return board_count(game, min_player) - board_count(game, max_player);
}

/* ------ SAMOTNE PROHLEDAVANI ------*/

/* vrati hodnotu pozice 'game' z pohledu max_player, kdyz se diva na 'detph' tahu dopredu

   poradi:
    koncova pozice
    dosla hloubka
    vyzkouseni vsech tahu
*/
static int search(const Game *game, int depth, Color max_player){
    Result result = rules_result(game);
    Move moves[MAX_MOVES];
    int count, index;
    int best_score;

    if (result != RES_NONE) return terminal_score(result, max_player);
    if (depth == 0) return minimax_evaluate(game,max_player);

    count = rules_generate_moves(game, moves);

    if (game->turn == max_player) {
        /* na tahu je max_player: hleda se nejvetsi hodnota*/
        best_score = SCORE_BELOW_ANY;
        for (index = 0; index < count; index++){
            Game child = *game; /* kopie */
            int score;

            rules_apply_move(&child, &moves[index]);
            score = search(&child, depth - 1, max_player);
            if (score > best_score) best_score = score;
        }
    } else {
        /* na tahu je minimax, vybira nejhorsi hodnotu pro max_player*/
        best_score = SCORE_ABOVE_ANY;
        for (index = 0; index < count; index++){
            Game child = *game;
            int score;

            rules_apply_move(&child, &moves[index]);
            score = search(&child, depth - 1, max_player);
            if (score < best_score) best_score = score;
        }
    }
    return best_score;
}

/* ------ VEREJNA FUNKCE ------ */

int minimax_choose(const Game *game, Move *best_move) {
    Move moves[MAX_MOVES];
    int count = rules_generate_moves(game, moves);
    int depth = game->player[game->turn].depth;
    Color max_player = game->turn;
    int best_index = 0;
    int best_score = SCORE_BELOW_ANY;
    int index;

    if (count == 0) return 0;   /* hrac nema tah */

    /* hloubka 0: veme prvni tah v definovanem poradi*/
    if (depth > 0) {
        for (index = 0; index < count; index++){
            Game child = *game;
            int score;

            rules_apply_move(&child, &moves[index]);
            score = search(&child, depth - 1, max_player);

            /* prisne vetsi - pri shode zustane prvni tah v poradi*/
            if (score > best_score) {
                best_score = score;
                best_index = index;
            }
        }
    }
    *best_move = moves[best_index];
    return 1;
}
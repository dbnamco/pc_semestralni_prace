#ifndef COMMON_H
#define COMMON_H

#define MAX_N 26 /* nejvetsi deska je 26 * 26 */
#define MAX_MOVES 512 /* horni pocet tahu v jedne pozici */
#define MAX_LINE 256 /* max delka jednoho radku textu, velikost bufferu */

/* navratovy kody programu*/
#define RC_OK           0
#define RC_BAD_PLAYER   1
#define RC_BAD_SIZE     2
#define RC_BAD_OUTPUT   3
#define RC_BAD_INPUT    4
#define RC_BAD_MOVE     10

/* co muze obsahovat pole */
enum {
    EMPTY = 0,
    W_MAN,
    W_DAME,
    B_MAN,
    B_DAME
};

typedef enum { WHITE = 0, BLACK = 1} Color; /* barvy */
typedef enum { P_HUMAN, P_MINIMAX } PlayerType; /* typ hrace */
typedef enum { RES_NONE, RES_WHITE_WINS, RES_BLACK_WINS, RES_DRAW } Result; /* vysledek*/

typedef struct {
    PlayerType type;
    int depth;          /* hloubka minimaxu, u cloveka ignorovana */
} Player;

typedef struct {
    int r1, c1, r2, c2;     /* odkud -> kam (interni indexy)*/
    int is_capture;         /* 1 = brani */
    int cap_r, cap_c;       /* pole braneho kamene (plati jen pri is_capture)*/
} Move;

typedef struct {
    int n;              /* rozmer desky */
    int board[MAX_N][MAX_N];
    Color turn;         /* kdo je na tahu*/
    int no_progress;    /* pocitadlo tahu bez pokroku */
    Player player[2];   /* dva hraci WHITE a BLACK */
} Game;

#endif
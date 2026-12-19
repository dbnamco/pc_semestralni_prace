#include <stdio.h>
#include "board.h"

/* 
*   je pole tmavé? kameny stojí jen na tmavých polích
*/
int board_is_dark(int row, int col){
    return ((row + col) % 2) == 1;
}

/* čí je figurka na poli
*  vrací WHITE, BLACK nebo -1 pro prázdné pole
*/
int piece_color(int p){
    if (p == W_MAN || p == W_DAME) return WHITE;
    if (p == B_MAN || p == B_DAME) return BLACK;
    return -1;
}

/* jestli je to dama */
int piece_is_dame(int p){
    return p == W_DAME || p == B_DAME;
}

/* pocatecni pozice pro desku n * n a bileho jako prvni na tahu
 celek (minimax,), takze nechceme v nepouzitych bunkach nahodna data
*/
 void board_init(Game *g, int n){
    int r, c;
    
    g->n = n;
    g->turn = WHITE;
    g->no_progress = 0;

    for (r = 0; r < MAX_N; r++) {
        for (c = 0; c < MAX_N; c++){
            g->board[r][c] = EMPTY;
        }
    }

    for (r = 0; r< n; r++){
        for (c = 0; c < n; c++){
            if (!board_is_dark(r, c)) continue; /* svetla pole zustanou prazdna*/


            /* nahore n/2-1 rad cernych, dole n/2 - 1 rad bilych 
            *  dve prostredni rady zustanou prazdne
            */
            if ( r< n / 2 - 1){
                g->board[r][c] = B_MAN;
            } else if (r > n / 2) {
                g->board[r][c] = W_MAN;
            }
        }
    }
}

/* spocita vsechny figurky dane barvy (kameny i damy dohromady)
* pretypovani (int)who kvuli porovnani s navratovou hodnotou piece_color
 kreta je int (muze byt -1) */
int board_count(const Game *g, Color who){
    int r, c, cnt = 0;

    for (r = 0; r < g->n; r++){
        for (c = 0; c < g->n; c++){
            if (piece_color(g->board[r][c]) == (int)who){
                cnt++;
            }
        }
    }
    return cnt;
}

/* PRO ULEHČENÍ PRINTU DESKY  */

static void print_separator(int n){
    int c;

    printf("   +");
    for (c = 0; c < n; c++){
        printf("---+");
    }
    printf("\n");
}

static void print_letters(int n){
    int c;

    printf("    ");
    for (c = 0; c < n; c++){
        printf("  %c ", 'a' + c);
    }
    printf("\n");
}

/* vypise desku do konzole: nahore radek N, dole radek 1, pod ni pismena sloucu
   o/O je bily kamen/dama, x/X cerny kamen/dama, . prazdne tmave pole, mezera svelte pole
*/
void board_print(const Game *g){
    int r, c;
    char ch;

    printf("\n");
    print_letters(g->n);
    print_separator(g->n);
    for (r = 0; r < g->n; r++){
        printf("%2d |", g->n - r);       /* cislo radku v zapisu hrace*/
        for (c = 0; c < g->n; c++) {
            switch (g->board[r][c]) {
                case W_MAN: ch = 'o'; break;
                case W_DAME: ch = 'O'; break;
                case B_MAN: ch = 'b'; break;
                case B_DAME: ch = 'B'; break;
                default: ch = board_is_dark(r, c) ? '.' : ' '; break;    
            }
            printf(" %c |", ch);
        }
        printf(" %d\n", g->n - r);
        print_separator(g->n);
    }
    print_letters(g->n);
    printf("\n");
}
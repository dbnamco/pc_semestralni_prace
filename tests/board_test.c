/* board_test.c - samostatny test modulu board (bez rules, io, main) */
#include <stdio.h>
#include "../src/board.h"

static int failures = 0;

static void check(const char *name, int got, int want)
{
    if (got == want) printf("OK    %s\n", name);
    else { printf("FAIL  %s (je %d, ma byt %d)\n", name, got, want); failures++; }
}

int main(void)
{
    Game g;
    int sizes[4];
    int i;

    sizes[0] = 4; sizes[1] = 6; sizes[2] = 8; sizes[3] = 26;

    /* a1 je tmave pole: interne radek n-1, sloupec 0 */
    check("a1 je tmave (N=8)", board_is_dark(7, 0), 1);
    check("a2 je svetle (N=8)", board_is_dark(6, 0), 0);

    for (i = 0; i < 4; i++) {
        int n = sizes[i];
        int each = (n - 2) * n / 4;
        char name[64];

        board_init(&g, n);
        sprintf(name, "N=%d bili maji %d", n, each);
        check(name, board_count(&g, WHITE), each);
        sprintf(name, "N=%d cerni maji %d", n, each);
        check(name, board_count(&g, BLACK), each);
        sprintf(name, "N=%d na tahu je bily", n);
        check(name, g.turn, WHITE);
    }

    /* a1 ma byt obsazeno bilym kamenem (N=8: radek 7, sloupec 0) */
    board_init(&g, 8);
    check("a1 = bily kamen", g.board[7][0], W_MAN);
    check("h8 = cerny kamen", g.board[0][7], B_MAN);
    check("g8 je svetle = prazdne", g.board[0][6], EMPTY);
    check("b8 = cerny kamen", g.board[0][1], B_MAN);
    check("a8 je svetle = prazdne", g.board[0][0], EMPTY);
    check("a5 je prazdne (prostredni rada)", g.board[3][0], EMPTY);

    printf("\nVizualni kontrola (N=4, N=8):\n");
    board_init(&g, 4); board_print(&g);
    board_init(&g, 8); board_print(&g);

    return failures ? 1 : 0;
}
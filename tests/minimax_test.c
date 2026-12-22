/* minimax_test.c - test modulu minimax.
 * Preklad (z korene projektu):
 *   gcc -std=c89 -pedantic -Wall -Wextra -g -o minimax_test tests/minimax_test.c \
 *       src/minimax.c src/rules.c src/board.c
 * Spusteni: ./minimax_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../src/board.h"
#include "../src/rules.h"
#include "../src/minimax.h"

static int failures = 0;

static void check(const char *name, int got, int want)
{
    if (got == want) printf("OK    %s\n", name);
    else { printf("FAIL  %s (je %d, ma byt %d)\n", name, got, want); failures++; }
}

static void check_text(const char *name, const char *got, const char *want)
{
    if (strcmp(got, want) == 0) printf("OK    %s\n", name);
    else { printf("FAIL  %s (je \"%s\", ma byt \"%s\")\n", name, got, want); failures++; }
}

/* ---------- pomocne funkce pro stavbu pozic (stejne jako v rules_test) ---------- */

static void clear_game(Game *game, int size, Color turn)
{
    int row, col;

    board_init(game, size);
    for (row = 0; row < MAX_N; row++)
        for (col = 0; col < MAX_N; col++)
            game->board[row][col] = EMPTY;
    game->turn = turn;
    game->no_progress = 0;
    game->player[WHITE].type = P_MINIMAX;
    game->player[BLACK].type = P_MINIMAX;
    game->player[WHITE].depth = 0;
    game->player[BLACK].depth = 0;
}

static void put(Game *game, const char *square, int piece)
{
    game->board[game->n - atoi(square + 1)][square[0] - 'a'] = piece;
}

static void move_to_text(const Game *game, const Move *move, char *text)
{
    sprintf(text, "%c%d-%c%d", 'a' + move->c1, game->n - move->r1,
            'a' + move->c2, game->n - move->r2);
}

/* Vybere tah a vrati ho jako text, nebo "-" kdyz zadny neexistuje. */
static void choose_text(const Game *game, char *text)
{
    Move best;

    if (minimax_choose(game, &best)) move_to_text(game, &best, text);
    else strcpy(text, "-");
}

static void expect_choice(const char *name, const Game *game, const char *expected)
{
    char text[16];

    choose_text(game, text);
    check_text(name, text, expected);
}

static unsigned long seed = 4242UL;

static int random_below(int limit)
{
    seed = seed * 1103515245UL + 12345UL;
    return (int)((seed >> 16) % (unsigned long)limit);
}

int main(void)
{
    Game game;
    Game before;
    char text[16];
    int depth;

    /* ===== ohodnoceni pozice ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "e3", W_MAN);
    put(&game, "d6", B_MAN);
    check("eval: 2 bili, 1 cerny, max = bily", minimax_evaluate(&game, WHITE), -1);
    check("eval: 2 bili, 1 cerny, max = cerny", minimax_evaluate(&game, BLACK), 1);
    put(&game, "g3", W_DAME);
    check("eval: dama se pocita jako kamen", minimax_evaluate(&game, WHITE), -2);

    board_init(&game, 8);
    check("eval: zacatek hry je vyrovnany", minimax_evaluate(&game, WHITE), 0);

    /* ===== hloubka 0: prvni tah v poradi ===== */
    board_init(&game, 8);
    game.player[WHITE].type = P_MINIMAX;
    game.player[WHITE].depth = 0;
    expect_choice("d=0, bily, zacatek 8x8", &game, "a3-b4");

    board_init(&game, 4);
    game.player[WHITE].type = P_MINIMAX;
    game.player[WHITE].depth = 0;
    expect_choice("d=0, bily, zacatek 4x4", &game, "a1-b2");

    board_init(&game, 8);
    game.turn = BLACK;
    game.player[BLACK].type = P_MINIMAX;
    game.player[BLACK].depth = 0;
    expect_choice("d=0, cerny (opacne poradi)", &game, "h6-g5");

    /* ===== obrazek 2 ze zadani: d=1 na 4x4, vsechna ohodnoceni 0 ===== */
    board_init(&game, 4);
    game.player[WHITE].type = P_MINIMAX;
    game.player[WHITE].depth = 1;
    expect_choice("obrazek 2 (d=1, 4x4): a1-b2", &game, "a1-b2");

    /* ===== hloubka 2: hledani vyhry obetovanim kamene ===== */
    /* Bily c3 ma tahy c3-b4 a c3-d4. Po c3-d4 musi cerny e5 brat a bily
     * prijde o posledni kamen, tedy VYHRAJE. Bez prohledavani by vybral c3-b4. */
    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "e5", B_MAN);
    game.player[WHITE].depth = 0;
    expect_choice("d=0 vezme prvni tah (c3-b4)", &game, "c3-b4");
    game.player[WHITE].depth = 1;
    expect_choice("d=1 jeste nevidi odpoved cerneho (c3-b4)", &game, "c3-b4");
    game.player[WHITE].depth = 2;
    expect_choice("d=2 najde vyhru obetovanim: c3-d4", &game, "c3-d4");
    game.player[WHITE].depth = 3;
    expect_choice("d=3 taky c3-d4", &game, "c3-d4");

    /* ===== zadny legalni tah ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_MAN);
    put(&game, "b2", B_MAN);
    put(&game, "c3", B_MAN);
    expect_choice("zadny tah -> funkce vraci 0", &game, "-");

    /* ===== funkce nesmi menit puvodni hru ===== */
    board_init(&game, 8);
    game.player[WHITE].type = P_MINIMAX;
    game.player[WHITE].depth = 3;
    before = game;
    choose_text(&game, text);
    check("hra se po minimax_choose nezmenila (deska)",
          memcmp(before.board, game.board, sizeof(game.board)), 0);
    check("hra se nezmenila (hrac na tahu)", before.turn, game.turn);
    check("hra se nezmenila (pocitadlo)", before.no_progress, game.no_progress);

    /* ===== vybrany tah je vzdy legalni (nahodne pozice, ruzne hloubky) ===== */
    {
        int bad = 0, tested = 0, game_index;

        for (game_index = 0; game_index < 60; game_index++) {
            Game g;
            int ply;

            board_init(&g, (game_index % 3 == 0) ? 4 : (game_index % 3 == 1) ? 6 : 8);
            for (ply = 0; ply < 60; ply++) {
                Move moves[MAX_MOVES], best, legal;
                int count;

                if (rules_result(&g) != RES_NONE) break;
                count = rules_generate_moves(&g, moves);
                depth = ply % 4;
                g.player[g.turn].type = P_MINIMAX;
                g.player[g.turn].depth = depth;
                if (!minimax_choose(&g, &best)) { bad++; break; }
                tested++;
                if (!rules_find_legal(&g, &best, &legal)) bad++;
                /* dalsi tah v partii je nahodny, ať se pozice ruzni */
                rules_apply_move(&g, &moves[random_below(count)]);
            }
        }
        check("nahodne pozice: vybrany tah je vzdy legalni", bad, 0);
        printf("      (zkontrolovano %d vyberu tahu)\n", tested);
    }

    /* ===== cela partie dvou minimaxu dohraje ke konci ===== */
    {
        static const int sizes[3] = { 4, 6, 8 };
        int size_index, unfinished = 0, illegal = 0;

        for (size_index = 0; size_index < 3; size_index++) {
            Game g;
            int ply, ended = 0;

            board_init(&g, sizes[size_index]);
            g.player[WHITE].type = P_MINIMAX;  g.player[WHITE].depth = 2;
            g.player[BLACK].type = P_MINIMAX;  g.player[BLACK].depth = 3;
            for (ply = 0; ply < 100000; ply++) {
                Move best, legal;

                if (rules_result(&g) != RES_NONE) { ended = 1; break; }
                if (!minimax_choose(&g, &best)) { illegal++; break; }
                if (!rules_find_legal(&g, &best, &legal)) { illegal++; break; }
                rules_apply_move(&g, &legal);
            }
            if (!ended) unfinished++;
        }
        check("partie minimax(2) vs minimax(3): vsechny skonci", unfinished, 0);
        check("partie minimax: zadny nelegalni tah", illegal, 0);
    }

    /* ===== rychlost ===== */
    {
        clock_t start;
        double seconds;

        board_init(&game, 8);
        game.player[WHITE].type = P_MINIMAX;
        game.player[WHITE].depth = 5;
        start = clock();
        choose_text(&game, text);
        seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
        printf("      (d=5 na desce 8x8 z pocatku: %s, %.2f s)\n", text, seconds);
    }

    printf("\n%s\n", failures ? "NEKTERE TESTY SELHALY" : "VSE V PORADKU");
    return failures ? 1 : 0;
}
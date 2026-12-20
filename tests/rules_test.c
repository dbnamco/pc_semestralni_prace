/* rules_test.c - test modulu rules na rucne poskladanych pozicich.
 * Preklad (z korene projektu):
 *   gcc -std=c89 -pedantic -Wall -Wextra -g -o rules_test tests/rules_test.c src/rules.c src/board.c
 * Spusteni: ./rules_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/board.h"
#include "../src/rules.h"

static int failures = 0;

static void check(const char *name, int got, int want)
{
    if (got == want) printf("OK    %s\n", name);
    else { printf("FAIL  %s (je %d, ma byt %d)\n", name, got, want); failures++; }
}

/* ---------- pomocne funkce pro stavbu pozic ---------- */

/* Prazdna deska size x size, na tahu je 'turn'. */
static void clear_game(Game *game, int size, Color turn)
{
    int row, col;

    board_init(game, size);
    for (row = 0; row < MAX_N; row++)
        for (col = 0; col < MAX_N; col++)
            game->board[row][col] = EMPTY;
    game->turn = turn;
    game->no_progress = 0;
}

/* put(game, "c3", W_MAN): polozi figurku na pole zapsane jako ve hre. */
static void put(Game *game, const char *square, int piece)
{
    int col = square[0] - 'a';
    int rank = atoi(square + 1);

    game->board[game->n - rank][col] = piece;
}

/* Vsechny legalni tahy jako text oddeleny mezerou, v poradi podle zadani. */
static void moves_to_text(const Game *game, char *text)
{
    Move moves[MAX_MOVES];
    int count = rules_generate_moves(game, moves);
    int index;

    text[0] = '\0';
    for (index = 0; index < count; index++) {
        char one[16];
        sprintf(one, "%s%c%d-%c%d", index ? " " : "",
                'a' + moves[index].c1, game->n - moves[index].r1,
                'a' + moves[index].c2, game->n - moves[index].r2);
        strcat(text, one);
    }
}

static void expect_moves(const char *name, const Game *game, const char *expected)
{
    char text[4096];

    moves_to_text(game, text);
    if (strcmp(text, expected) == 0) printf("OK    %s\n", name);
    else {
        printf("FAIL  %s\n        je:      \"%s\"\n        ma byt:  \"%s\"\n", name, text, expected);
        failures++;
    }
}

static Move make_move(const Game *game, const char *from, const char *to)
{
    Move move;

    move.c1 = from[0] - 'a';  move.r1 = game->n - atoi(from + 1);
    move.c2 = to[0] - 'a';    move.r2 = game->n - atoi(to + 1);
    move.is_capture = 0;  move.cap_r = -1;  move.cap_c = -1;
    return move;
}

/* Zahraje tah pres rules_find_legal + rules_apply_move; vraci 1 = byl legalni. */
static int play(Game *game, const char *from, const char *to)
{
    Move wanted = make_move(game, from, to);
    Move full;

    if (!rules_find_legal(game, &wanted, &full)) return 0;
    rules_apply_move(game, &full);
    return 1;
}

/* ---------- nahodne partie ---------- */

static unsigned long seed = 12345UL;

static int random_below(int limit)
{
    seed = seed * 1103515245UL + 12345UL;
    return (int)((seed >> 16) % (unsigned long)limit);
}

static int total_pieces(const Game *game)
{
    return board_count(game, WHITE) + board_count(game, BLACK);
}

static int only_on_dark_squares(const Game *game)
{
    int row, col;

    for (row = 0; row < game->n; row++)
        for (col = 0; col < game->n; col++)
            if (game->board[row][col] != EMPTY && !board_is_dark(row, col)) return 0;
    return 1;
}

static void random_games(void)
{
    static const int sizes[4] = { 4, 6, 8, 10 };
    int size_index, game_index;
    int broken = 0, never_ended = 0, finished = 0, draws = 0;

    for (size_index = 0; size_index < 4; size_index++) {
        for (game_index = 0; game_index < 100; game_index++) {
            Game game;
            Move moves[MAX_MOVES];
            Move chosen;
            int ply, ended = 0;

            board_init(&game, sizes[size_index]);
            for (ply = 0; ply < 100000; ply++) {
                Result result = rules_result(&game);
                int count, before, after;

                if (result != RES_NONE) {
                    ended = 1;
                    finished++;
                    if (result == RES_DRAW) draws++;
                    break;
                }
                count = rules_generate_moves(&game, moves);
                if (count <= 0) { broken++; break; }
                chosen = moves[random_below(count)];
                before = total_pieces(&game);
                rules_apply_move(&game, &chosen);
                after = total_pieces(&game);
                if (after != before - (chosen.is_capture ? 1 : 0)) broken++;
                if (!only_on_dark_squares(&game)) broken++;
            }
            if (!ended) never_ended++;
        }
    }
    check("nahodne partie: zadna chyba invariantu", broken, 0);
    check("nahodne partie: vsechny skoncily", never_ended, 0);
    printf("      (dohráno %d partií, z toho %d remíz)\n", finished, draws);
}

int main(void)
{
    Game game;

    /* ===== pocatecni pozice ===== */
    board_init(&game, 8);
    expect_moves("zacatek 8x8, bily", &game, "a3-b4 c3-b4 c3-d4 e3-d4 e3-f4 g3-f4 g3-h4");
    board_init(&game, 4);
    expect_moves("zacatek 4x4 (obrazek 2 ze zadani)", &game, "a1-b2 c1-b2 c1-d2");

    /* ===== kameny bez braní ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    expect_moves("bily kamen c3", &game, "c3-b4 c3-d4");

    clear_game(&game, 8, BLACK);
    put(&game, "c6", B_MAN);
    expect_moves("cerny kamen c6 (opacne razeni)", &game, "c6-d5 c6-b5");

    clear_game(&game, 8, WHITE);
    put(&game, "a3", W_MAN);
    expect_moves("kamen na kraji a3", &game, "a3-b4");

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "b4", W_MAN);
    expect_moves("vlastni kamen blokuje b4", &game, "b4-a5 b4-c5 c3-d4");

    /* ===== braní kamenem ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "d4", B_MAN);
    expect_moves("povinne brani: jen c3-e5", &game, "c3-e5");

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "d4", B_MAN);
    put(&game, "e5", B_MAN);
    expect_moves("brani blokovano (e5 obsazeno)", &game, "c3-b4");

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "d4", W_MAN);
    put(&game, "e5", EMPTY);
    expect_moves("vlastniho kamene neprebiraji", &game, "d4-c5 d4-e5 c3-b4");

    clear_game(&game, 8, BLACK);
    put(&game, "c6", B_MAN);
    put(&game, "d5", W_MAN);
    expect_moves("cerny bere dolu: c6-e4", &game, "c6-e4");

    clear_game(&game, 8, WHITE);
    put(&game, "e5", W_MAN);
    put(&game, "d4", B_MAN);
    expect_moves("bily kamen nebere dozadu", &game, "e5-d6 e5-f6");

    clear_game(&game, 8, BLACK);
    put(&game, "e5", B_MAN);
    put(&game, "d6", W_MAN);
    expect_moves("cerny kamen nebere dozadu", &game, "e5-f4 e5-d4");

    clear_game(&game, 8, WHITE);
    put(&game, "e5", W_MAN);
    put(&game, "f6", B_MAN);
    expect_moves("bily kamen bere vpred doprava: e5-g7", &game, "e5-g7");

    /* ===== dama ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    expect_moves("dama a1 na prazdne desce", &game, "a1-h8 a1-g7 a1-f6 a1-e5 a1-d4 a1-c3 a1-b2");

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", W_MAN);
    expect_moves("dama blokovana vlastnim kamenem", &game, "c3-b4 c3-d4 a1-b2");

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", B_MAN);
    expect_moves("dama bere: pristani kdekoli za kamenem", &game, "a1-h8 a1-g7 a1-f6 a1-e5 a1-d4");

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", B_MAN);
    put(&game, "d4", B_MAN);
    expect_moves("dama: dva kameny za sebou = zadne brani", &game, "a1-b2");

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", B_MAN);
    put(&game, "f6", B_MAN);
    expect_moves("dama: pristani konci pred dalsim kamenem", &game, "a1-e5 a1-d4");

    clear_game(&game, 8, WHITE);
    put(&game, "d4", W_DAME);
    put(&game, "f6", B_MAN);
    expect_moves("dama bere dozadu i vpred (d4 -> g7,h8)", &game, "d4-h8 d4-g7");

    clear_game(&game, 8, WHITE);
    put(&game, "e5", W_DAME);
    put(&game, "c3", B_MAN);
    expect_moves("dama bere dozadu (e5 -> b2,a1)", &game, "e5-b2 e5-a1");

    /* ===== prednost braní damou ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", B_MAN);
    put(&game, "e3", W_MAN);
    put(&game, "f4", B_MAN);
    expect_moves("prednost: bere jen dama, ne kamen e3-g5", &game, "a1-h8 a1-g7 a1-f6 a1-e5 a1-d4");

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_DAME);
    put(&game, "c3", W_MAN);
    put(&game, "e3", W_MAN);
    put(&game, "f4", B_MAN);
    expect_moves("dama nema braní: bere kamen e3-g5", &game, "e3-g5");

    /* ===== provedeni tahu ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "b7", W_MAN);
    put(&game, "h1", B_MAN);
    game.no_progress = 5;
    check("promena: tah b7-a8 legalni", play(&game, "b7", "a8"), 1);
    check("promena: z kamene je dama", game.board[0][0], W_DAME);
    check("promena: pocitadlo vynulovano", game.no_progress, 0);
    check("tah prepnul hrace", game.turn, BLACK);

    clear_game(&game, 8, BLACK);
    put(&game, "b2", B_MAN);
    put(&game, "h8", W_MAN);
    check("cerna promena: b2-a1", play(&game, "b2", "a1"), 1);
    check("cerna promena: dama", game.board[7][0], B_DAME);

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "d4", B_MAN);
    put(&game, "h8", B_MAN);
    game.no_progress = 7;
    check("brani: c3-e5 legalni", play(&game, "c3", "e5"), 1);
    check("brani: kamen d4 zmizel", game.board[4][3], EMPTY);
    check("brani: kamen je na e5", game.board[3][4], W_MAN);
    check("brani: pocitadlo vynulovano", game.no_progress, 0);

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "h8", B_MAN);
    play(&game, "c3", "b4");
    check("obycejny tah: pocitadlo +1", game.no_progress, 1);

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "d4", B_MAN);
    check("nelegalni tah (obejiti brani) je odmitnut", play(&game, "c3", "b4"), 0);
    check("nelegalni tah: deska beze zmeny", game.board[5][2], W_MAN);

    /* ===== konec hry ===== */
    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    check("cerny nema kameny: vyhrava cerny", rules_result(&game), RES_BLACK_WINS);

    clear_game(&game, 8, WHITE);
    put(&game, "c3", B_MAN);
    check("bily nema kameny: vyhrava bily", rules_result(&game), RES_WHITE_WINS);

    clear_game(&game, 8, WHITE);
    put(&game, "a1", W_MAN);
    put(&game, "b2", B_MAN);
    put(&game, "c3", B_MAN);
    check("bily nema tah: vyhrava bily", rules_result(&game), RES_WHITE_WINS);

    clear_game(&game, 8, WHITE);
    put(&game, "c3", W_MAN);
    put(&game, "h8", B_MAN);
    game.no_progress = 2 * 8 * 8 - 1;
    check("limit - 1: hra pokracuje", rules_result(&game), RES_NONE);
    game.no_progress = 2 * 8 * 8;
    check("limit 2N^2: remiza", rules_result(&game), RES_DRAW);

    board_init(&game, 8);
    check("zacatek hry: hra pokracuje", rules_result(&game), RES_NONE);

    /* ===== dohra z listingu 2 (c3-d4, b6-c5, d4-b6, a7-c5, e3-d4, c5-e3) ===== */
    board_init(&game, 8);
    check("listing: c3-d4", play(&game, "c3", "d4"), 1);
    check("listing: b6-c5", play(&game, "b6", "c5"), 1);
    check("listing: d4-b6 (brani)", play(&game, "d4", "b6"), 1);
    check("listing: a7-c5 (brani)", play(&game, "a7", "c5"), 1);
    check("listing: e3-d4", play(&game, "e3", "d4"), 1);
    check("listing: c5-e3 (brani)", play(&game, "c5", "e3"), 1);

    /* ===== listing 1, interaktivni cast: c3-b4, d6-c5 po nem b4-c5 je neplatny ===== */
    board_init(&game, 8);
    play(&game, "c3", "b4");
    check("listing 1: cerny b4-c5 je neplatny (neni jeho kamen)", play(&game, "b4", "c5"), 0);
    check("listing 1: d6-c5 ok", play(&game, "d6", "c5"), 1);
    check("listing 1: e3-d4 neplatne (je povinne brani b4xd6)", play(&game, "e3", "d4"), 0);
    check("listing 1: b4-d6 (brani)", play(&game, "b4", "d6"), 1);
    check("listing 1: e7-c5 (brani)", play(&game, "e7", "c5"), 1);

    random_games();

    printf("\n%s\n", failures ? "NEKTERE TESTY SELHALY" : "VSE V PORADKU");
    return failures ? 1 : 0;
}
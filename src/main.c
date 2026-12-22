#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "board.h"
#include "rules.h"
#include "minimax.h"
#include "str.h"
#include "parse.h"
#include "history.h"
#include "gamefile.h"

#define DEFAULT_SIZE 8

/* nastaveni z prikazove radky*/
typedef struct {
    Player white, black;
    int has_white, has_black, has_size; /* jestli byl zadanej prepinac */
    int size;
    const char *output_path;    /* "" nezadano*/
    const char *input_path;     /* "" nezadano*/
} Options;

/* vse co patri k rozehrane hre */
typedef struct {
    Game game;
    History history;
    const char *output_path;
} Session;

/* vysledek po zpracovani jednoho radku*/
typedef enum {
    LINE_OK,
    LINE_QUIT,
    LINE_BAD_MOVE,
    LINE_SAVE_FAILED,
    LINE_GAME_OVER
} LineResult;

/* ------ VYPISY ------ */

static const char *color_name(Color color){
    return (color == WHITE) ? "white" : "black";
}

static void print_result(Result result){
    if(result == RES_WHITE_WINS) {
        printf("Game over: white wins!\n");
    } else if (result == RES_BLACK_WINS){
        printf("Game over: black wins!\n");
    } else if(result == RES_DRAW) {
        printf("Game over: draw.\n");
    }
}

/* ------- UKLADANI A KONEC HRY -------*/

/* prikaz save: ulozi hru do -o souboru, kdyz soubor neni zadan nebo nejde
   zapsat vypise hlasku*/
static int save_game(const Session *session){
    if (session->output_path[0]== '\0' ||
        file_save(session->output_path, &session->game, &session->history) != 0) {
            printf("Invalid output file destination!\n");
            return -1;
        }
        return 0;
}


/* skoncila hra a vypise se hraci deska a vysledek*/
static int game_is_over(const Session *session){
    Result result = rules_result(&session->game);

    if(result == RES_NONE) return 0;

    board_print(&session->game);
    print_result(result);
    if (session->output_path[0] != '\0') save_game(session);
    return 1;
}

/* ------ ZPRACOVANI JEDNOHO RADKU ------*/

/* zpracuje jeden vstupni radek: prikaz quit, save nebo tah*/
static LineResult process_line(Session *session, char *line){
    Move wanted, legal;
    char *command;

    str_to_lower(line);
    command = str_trim(line);

    if (strcmp(command, "quit") == 0) {
        return LINE_QUIT;
    }
    if (strcmp(command, "save") == 0){
        return (save_game(session) == 0) ? LINE_OK : LINE_SAVE_FAILED;
    }

    if (parse_move(command, session->game.n, &wanted) != 0 ||
        !rules_find_legal(&session->game, &wanted, &legal)) {
            printf("Invalid move!\n");
            return LINE_BAD_MOVE;
    }
    
    rules_apply_move(&session->game, &legal);
    history_push(&session->history, &legal);
    return game_is_over(session) ? LINE_GAME_OVER : LINE_OK;
}

/* ------ PREPINACE ------*/
/* zpracuje argumenty prikazove radky do struktury Options
   vraci RC_OK nebo kod chyby*/
static int parse_arguments(int argc, char *argv[], Options *options){
    int index;

    options->white.type = P_HUMAN;
    options->white.depth = 3;

    options->black.type = P_HUMAN;
    options->black.depth = 3;

    options->has_white = options->has_black = options->has_size = 0;
    options->size = DEFAULT_SIZE;
    options->output_path = "";
    options->input_path = "";

    for (index = 1; index < argc; index++) {
        const char *name = argv[index];
        const char *value = (index + 1 < argc) ? argv[index + 1] : NULL;

        if (strcmp(name, "-pw") == 0){
            if (value == NULL || parse_player(value, &options->white) != 0){
                printf("Invalid player description!\n");
                return RC_BAD_PLAYER;
            }
            options->has_white = 1;
            index++;
        } else if (strcmp(name, "-pb") == 0){
            if (value == NULL || parse_player(value, &options->black) != 0){
                printf("Invalid player description!\n");
                return RC_BAD_PLAYER;
            }
            options->has_black = 1;
            index++;
        } else if (strcmp(name, "-size") == 0) {
            if (value == NULL ||parse_size(value, &options->size) != 0) {
                printf("Invalid board size!\n");
                return RC_BAD_SIZE;
            }
            options->has_size = 1;
            index++;
        } else if (strcmp(name, "-o") == 0) {
            if (value == NULL) {
                printf("Invalid output file destination!\n");
                return RC_BAD_OUTPUT;
            }
            options->output_path = value;
            index++;
        } else if (strcmp(name, "-i") == 0) {
            if (value == NULL) {
                printf("Invalid input file!\n");
                return RC_BAD_INPUT;
            }
            options->input_path = value;
            index++;
        }
        /* neznamy uz se ignoruji */
    }
    return RC_OK;
}

/* zda jde zapisovat, soubor se po zkousce smaze*/
static int output_is_writable(const char *path){
    FILE *file = fopen(path, "r");
    int existed = (file != NULL);

    if (file != NULL) fclose(file);

    file = fopen(path, "a");
    if (file == NULL) return 0;
    fclose(file);
    if (!existed) remove(path);
    return 1;
}

/* nacte vstupni soubor */
static int load_input_file(const char *path, FileData *data){
    int status = file_load(path, data);

    if (status == FILE_OK) return RC_OK;
    if (status == FILE_BAD_PLAYER) {
        printf("Invadlid player description!\n");
        return RC_BAD_PLAYER;
    }
    if (status == FILE_BAD_SIZE) {
        printf("Invalid board size!\n");
        return RC_BAD_SIZE;
    }
    printf("Invalid input file!\n");
    return RC_BAD_INPUT;
}

/* hodnoty ze souboru se pouziji jen tam, kde prepinac nebly zadan*/
static void apply_file_settings(Options *options, const FileData *data){
    if(data->has_pw && !options->has_white){
        options->white = data->pw;
    }
    if(data->has_pb && !options->has_black){
        options->black = data->pb;
    }
    if(data->has_size && !options->has_size){
        options->size = data->size;
    }
}

/* ------ BEH HRY ------ */

/* davkove zpracovani radku za [game], vraci 1 pokud se ma ukoncit a do *exit_code
zapise navratovy kod, vraci 0, pokud se ma pokracovat interaktivne */
static int run_batch(Session *session, const FileData *data, int *exit_code){
    int line_index;

    for (line_index = 0; line_index < data->nlines; line_index++){
        char line[MAX_LINE];
        LineResult result;

        /* pracuje se kopii, protoze process_line meni text*/
        strncpy(line, data->lines[line_index], sizeof(line)- 1);
        line[sizeof(line) - 1] = '\0';

        result = process_line(session, line);
        if (result == LINE_BAD_MOVE) {
            *exit_code = RC_BAD_MOVE;
            return 1;
        }
        if (result == LINE_SAVE_FAILED) {
            *exit_code = RC_BAD_OUTPUT; 
            return 1;
        }
        if (result == LINE_QUIT || result == LINE_GAME_OVER) {
            *exit_code = RC_OK;
            return 1;
        }        
    }
    return 0;
}

/* tah pocitace: minimax vybere tah a program ho provede*/
static int play_minimax_turn(Session *session){
    Game *game = &session->game;
    Move move;
    char text[16];

    if (!minimax_choose(game, &move)) return 0;

    move_to_str(&move, game->n, text);
    printf("(%s : minimax) > %s\n", color_name(game->turn), text);
    rules_apply_move(game, &move);
    history_push(&session->history, &move);
    return 1;
}

static void print_board_for_human(const Game *game){
    Move moves[MAX_MOVES];
    char marks[MAX_N][MAX_N];
    int count, index, row, col;

    for (row = 0; row < MAX_N; row++){
        for (col = 0; col < MAX_N; col++){
            marks[row][col] = 0;
        }
    }

    count = rules_generate_moves(game, moves);
    if (count == 0 || !moves[0].is_capture){
        board_print(game);
        return;
    }

    for (index = 0; index <count; index++) {
        marks[moves[index].r1][moves[index].c1] = 1;
    }
    board_print_marked(game, (const char (*)[MAX_N])marks);

    printf("Capture is mandatory:");
    for (index = 0; index < count; index++){
        printf(" %c%d-%c%d",
               'a' + moves[index].c1, game->n - moves[index].r1,
               'a' + moves[index].c2, game->n - moves[index].r2);
    }
    printf("\n");
}


/*interaktivni rezim: opakuje vypis desky a tah hrace dokud hra neskonci
nebo hrac nezada quit*/
static void run_interactive(Session *session){
    Game *game = &session->game;

    for(;;) {
        char line[MAX_LINE];
        LineResult result;

        if (game_is_over(session)) return;
        if (game->player[game->turn].type == P_HUMAN) {
            print_board_for_human(game);
        } else {
            board_print(game);
        }

        if(game->player[game->turn].type == P_MINIMAX){
            if (!play_minimax_turn(session)) return;
            continue;
        }

        printf("(%s : human) > ", color_name(game->turn));
        fflush(stdout);
        if (fgets(line,sizeof(line), stdin) == NULL) return;

        result = process_line(session, line);
        if (result == LINE_QUIT || result == LINE_GAME_OVER) return;
    }
}

int main (int argc, char *argv[]){
    Options options;
    Session session;
    FileData data;
    int has_input_file = 0;
    int exit_code;

    exit_code = parse_arguments(argc, argv, &options);
    if (exit_code != RC_OK) return exit_code;

    if (options.output_path[0] != '\0' && !output_is_writable(options.output_path)){
        printf("Invadlid file destination\n");
        return RC_BAD_OUTPUT;
    }

    if (options.input_path[0] != '\0') {
        exit_code = load_input_file(options.input_path, &data);
        if (exit_code != RC_OK) return exit_code;
        has_input_file = 1;
        apply_file_settings(&options, &data);
    }

    board_init(&session.game, options.size);
    session.game.player[WHITE] = options.white;
    session.game.player[BLACK] = options.black;
    session.output_path = options.output_path;
    history_init(&session.history);
    
    if (!has_input_file || !run_batch(&session, &data, &exit_code)) {
        run_interactive(&session);
        exit_code = RC_OK;
    }

    if (has_input_file) file_free(&data);
    history_free(&session.history);
    return exit_code;
}
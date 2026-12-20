#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gamefile.h"
#include "parse.h"
#include "str.h"

#ifndef MAX_LINE
#define MAX_LINE 256
#endif

/*
kopie retezce na halde, funce strdup patri do POSIXu, ne do ANSI C
vraci null pokud dojde pamet
*/
static char *dup_str(const char *source){
    char *copy = (char *)malloc(strlen(source)+1);
    if (copy) strcpy(copy, source);
    return copy;
}

/*
prida radek do pole radku za [game]
pole se zdvojnasobuje
*/
static int add_line(FileData *data, const char *line){
    if (data->nlines == data->cap) {
        int new_cap = data->cap ? data->cap * 2 : 64;
        char **new_arr = (char **)realloc(data->lines, (size_t)new_cap * sizeof(char *));
        if (!new_arr) return -1;
        data->lines = new_arr;
        data->cap = new_cap;
    }
    data->lines[data->nlines] = dup_str(line);
    if (!data->lines[data->nlines]) return -1;
    data->nlines++;
    return 0;
}

/*
zpracuje jeden radek pred [game]
*/
static int parse_header(char *line, FileData *data, int *in_game){
    char key[16], value[64];
    int parts_read;
    size_t length = strlen(line);

    /* radek musi byt cely v hranatych zavorkach */
    if(line[0] != '[' || line[length -1] != ']') return FILE_BAD_FORMAT;

    line[length - 1] = '\0';    /* odstrani se zaivrazi zavorka*/
    line = str_trim(line + 1);  /* preskoci [ a trimne mezery */
    str_to_lower(line);

    /* rozdeli klic a hodnotu: prvni slovo a zbytek radku
       "%63[^\n]" cte vsechno az do konce radku vcetne mezer
    */
    value[0] = '\0';
    parts_read = sscanf(line, "%15s %63[^\n]", key, value);
    if (parts_read < 1) return FILE_BAD_FORMAT;

    if (strcmp(key, "game") == 0) { *in_game = 1; return FILE_OK; }
    if (strcmp(key, "pw") == 0) {
        if (parts_read < 2 ||parse_player(str_trim(value), &data->pw) != 0) return FILE_BAD_PLAYER;
        data->has_pw = 1;
        return FILE_OK;
    }
    if (strcmp(key, "pb") == 0) {
        if (parts_read < 2 || parse_player(str_trim(value), &data->pb) != 0) return FILE_BAD_PLAYER;
        data->has_pb = 1;
        return FILE_OK;
    }
    if (strcmp(key, "size") == 0) {
        if (parts_read < 2 ||parse_size(str_trim(value), &data->size) != 0) return FILE_BAD_SIZE;
        data->has_size = 1;
        return FILE_OK;
    }
    return FILE_OK;     /* neznamy blok se tise ignoruje*/
}

/*
   nacte soubor
   vraci FILE_OK nebo FILE_CANNOT_OPEN / FILE_BAD_PLAYER / FILE_BAD_SIZE / FILE_BAD_FORMAT
   pri chybe je pamet uvolnena
*/
int file_load(const char *path, FileData *data){
    FILE *file;
    char raw_line[MAX_LINE];
    int in_game = 0;    /* 0 = cte se nastaveni, 1 = tahy*/

    memset(data, 0, sizeof(*data));
    file = fopen(path, "r");
    if (!file) return FILE_CANNOT_OPEN;

    while (fgets(raw_line,sizeof(raw_line), file)) {
        char *line = str_trim(raw_line);
        if(*line == '\0') continue;

        if (!in_game) {
            int result = parse_header(line, data, &in_game);
            if (result != FILE_OK) {
                fclose(file);
                file_free(data);
                return result;
            } else if (add_line(data, line) != 0) {
                fclose(file);
                file_free(data);
                return FILE_BAD_FORMAT;
            }
        }
        fclose(file);
        return FILE_OK;
    }
}

/* uvolni vsechny radky nactene file_load */
void file_free(FileData *data){
    int line_index;
    for (line_index = 0; line_index <data ->nlines; line_index++){
        free(data->lines[line_index]);
    }
    free(data->lines);
    data->lines = NULL;
    data->nlines = 0;
    data->cap = 0;
}

/* popis hrace do textu */
static void player_to_str(const Player *player, char *text){
    if (player->type == P_HUMAN) strcpy(text, "human");
    else sprintf(text, "minimax,%d", player->depth);
}

/* ulozi hru do souboru
    vystup ma vzd vsechny tri bloky a [game]
    tahy z historie
    save a quit se nezapisuji protoze v historii nejsou
*/
int file_save(const char *path, const Game *game, const History *history){
    FILE *file = fopen(path, "w");
    char text[32];
    int move_index;

    if (!file) return -1;
    player_to_str(&game->player[WHITE], text);
    fprintf(file,"[pw %s]\n", text);
    player_to_str(&game->player[BLACK], text);
    fprintf(file, "[pb %s]\n", text);
    fprintf(file, "[size %d]\n", game->n);
    fprintf(file, "[game]\n");
    for (move_index = 0; move_index < history->count; move_index++){
        move_to_str(&history->items[move_index], game->n, text);
        fprintf(file, "%s\n", text);
    }
    return fclose(file) == 0 ? 0 : -1;
}
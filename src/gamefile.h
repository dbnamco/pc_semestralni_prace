#ifndef GAMEFILE_H
#define GAMEFILE_H
#include "common.h"
#include "history.h"

/* obsah nacteneho vstupniho souboru */
typedef struct {
    int has_pw, has_pb, has_size;   /* byl dany blok v souboru? */
    Player pw, pb;
    int size;
    char **lines;       /* radky za [game]: tahy a prikazy */
    int nlines;
    int cap;
} FileData;

/* navratove hodnoty file_load */
#define FILE_OK 0
#define FILE_CANNOT_OPEN -1
#define FILE_BAD_PLAYER -2
#define FILE_BAD_SIZE -3
#define FILE_BAD_FORMAT -4

int file_load(const char *path, FileData *data);
void file_free(FileData *data);

/* Zapise [pw ..] [pb ..] [size ..] [game] a tahy z historie
vraci 0 = OK, -1 = soubor nelze zapsat */
int file_save(const char *path, const Game *game, const History *history);

#endif
#include <stdlib.h>
#include "history.h"

void history_init(History *h){
    h->items = NULL;
    h->count = 0;
    h->capacity = 0;
}

/* prida tah na konec. vraci 0 = OK, -1 = nedostatek pameti */
int history_push(History *h, const Move *m) {

    if (h->count == h->capacity){
        /*
            pole je plne: zvetsi se (2x)
        */
        int ncap = h->capacity ? h->capacity * 2 : 64;

        /*
           vysledek realloc se dava do pomocne promenne
           kdyby selhal a zapsal se hned do h->items, ztratil
           by se ukazatel na puvodni pamet a neslo by ji uvolnit
        */
        Move *p = (Move *)realloc(h->items, (size_t)ncap * sizeof(Move));
        if(!p) return -1;   /* puvodni platne*/
        h->items = p;
        h->capacity = ncap;
    }
    h->items[h->count++] = *m;  /* zkopiruje celou strukturu Move */
    return 0;
}

/* uvolni pamet a vrati historii do vychoziho prazdneho stavu*/
void history_free(History *h){
    free(h->items);
    history_init(h);
}
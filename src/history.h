#ifndef HISTORY_H
#define HISTORY_H
#include "common.h"

/* seznam provedenych tahu, slouzi k ulozeni hry */

typedef struct {
    Move *items;
    int count;
    int capacity;
} History;

void history_init(History *h);
int history_push(History *h, const Move *m);
void history_free(History *h);

#endif
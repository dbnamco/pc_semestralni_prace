#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parse.h"
#include "str.h"

#ifndef MAX_LINE
#define MAX_LINE 256
#endif

#define DEFAULT_DEPTH 3

/* velikost deky: "8" -> *n = 8 
    povolena jsou jen suda cisla 4 az 26*/
int parse_size(const char *text, int *n){
    char *end;
    long v = strtol(text, &end, 10);    /* end ukaze za posledni nactenou cislici*/

    /* prazdny text, nebo za cislem neco zbylo*/
    if(*text == '\0' || *end != '\0') return -1;
    if (v< 4 ||v > 26 || v % 2 != 0) return -1;
    *n = (int)v;
    return 0;


}

/* popis hrace: "human", "minimax" nebo "minimax,4"
velikost pismen se nerozlisuje
u minimaxu je hloubka za carou, default = 3*/
int parse_player(const char *text, Player *p){
    char buf[64];
    char *comma, *end;
    long d = DEFAULT_DEPTH;
    int has_depth = 0;

    /* pracuje se s kopii */
    if (strlen(text) >= sizeof(buf)) return -1;
    strcpy(buf, text);
    str_to_lower(buf);

    /* rozdeleni na jmeno a hloubku
       carka se nahrazuje '\0', takze
       buf obsahuje jen jmeno
       a comma + 1 ukazuje text hloubky*/
    comma = strchr(buf, ',');
    if (comma) { *comma = '\0'; has_depth = 1; }

    if (strcmp(buf, "human") == 0){
        p->type = P_HUMAN;
        p->depth = DEFAULT_DEPTH;

        return 0;
    }
    if(strcmp(buf, "minimax") == 0){
        if (has_depth) {
            d = strtol(comma+1, &end, 10);
            if(comma[1]=='\0' || *end != '\0' ||d < 0 || d > 1000) return -1;
        }
        p->type = P_MINIMAX;
        p->depth = (int)d;
        return 0;
    }
    return -1;
}


/* tah v zapisu hrace
   kontrolje se jen format a rozsah desky
       - jestli je tah legalni*/
int parse_move(const char *text, int n, Move *m) {
    char buf[MAX_LINE];
    char a, b;
    int ra, rb, used = 0, i, j = 0;

    /* zkopiruje se text bez mezer a s malymi pismeny */
    for (i = 0; text[i] && j < (int)sizeof(buf) - 1; i++){
        if (!isspace((unsigned char)text[i])){
            buf[j++] = (char)tolower((unsigned char)text[i]);
        }
    }
    buf[j] = '\0';

    /* pokud byl vstup prilis dlouhy*/
    if (text[i] != '\0') return -1;

    /* 
       rozbor formatu: pismeno, cislo, pomlcka, pismeno, cislo
       %n ulozi do 'used' pocet dosud zpracovanych znaku a do navratove
       hodnoty se nepocita (proto cekame 4, ne 5)
    */
    if (sscanf(buf, "%c%d-%c%d%n", &a, &ra, &b, &rb, &used) != 4) return -1;
    if (buf[used] != '\0') return -1;

    /*
       kontrola rozsahu: pismena a.. (a+n-1), cisla 1..n
    */
    if (a < 'a' ||a >= 'a'+ n || b < 'a' ||b >= 'a' + n) return -1;
    if (ra < 1 || ra > n ||rb < 1 ||rb > n) return -1;

    /*
       prevod z vnejsi indexace (a1 dole vlevo) na vnitrni (radek 0 nahore)
       radek 1 je dole, tedy vnitrni radek n - 1: row = n - rank
    */
    m->r1 = n - ra; m->c1 = a - 'a';
    m->r2 = n -rb; m->c2 = b - 'a';
    m->is_capture = 0;      /* rozhoduje rules.c*/
    m->cap_r = -1;
    m->cap_c = -1;
    return 0;
}

/*
   opak parse_move: tah -> text 
*/
void move_to_str(const Move *m, int n, char *buf){
    sprintf(buf, "%c%d-%c%d", 'a' + m->c1, n - m->r1, 'a' + m->c2, n - m->r2);
}
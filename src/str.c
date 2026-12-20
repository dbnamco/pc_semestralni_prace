#include <ctype.h>
#include <string.h>
#include "str.h"

/* prevedeni vsech velkych pismen v retezci na mala, meni se primo s*/
void str_to_lower(char *text){
    /* dokud *s neni '\0' */
    for (; *text; text++){
        *text = (char)tolower((unsigned char)*text);
    }
}

/* odstrani bile znaky (mezera, tab, '\n', '\r') ze zacatku i z konce
vraci ukazatel dovnitr puvodniho retezce
preskoci posunem ukazatele, konec se urizne zaposem '\0'*/
char *str_trim(char *text){
    char *end;

    while (*text && isspace((unsigned char)*text))    /* zacatek */
    {
        text++;    
    }
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) { /* konec */
        end--;
    }
    /* zkraceni retezce na nove misto konce*/
    *end = '\0';
    return text;
    
}
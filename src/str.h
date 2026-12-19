#ifndef STR_H
#define STR_H

/* prevede retezec na mala pismena */
void str_to_lower(char *s);

/* orizne bile znaky na zacatku i na konci (vcetne '\n' a '\r')
    meni s a vrazi ukazatel dovnitr s */
char *str_trim(char *s);

#endif
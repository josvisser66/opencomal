/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Lex support routines */

#define PDCPARS

#include "pdcglob.h"

#undef PDCPARS

#include "pdclexs.h"
#include "pdcid.h"
#include "pdcmisc.h"
#include "pdcstr.h"
#include "pdcparss.h"

#ifdef OS_MSDOS
#include "pdcpars.h"
#else

#include "pdcpars.tab.h"

#endif

#include <stdlib.h>
#include <string.h>

extern char *yytext;
//extern YYSTYPE yylval;

PUBLIC int lex_string_flatten() {
    PRIVATE char finalstring[255];

    char *src = yytext + 1;    /* skip past initial " */
    char *dest = finalstring;

    while (*src) {
        if (*src == '\\' && *(src + 1)) {
            src++;
            switch (*src) {
                case '"':
                    *dest = '"';
                    break;

                case 'r':
                    *dest = '\r';
                    break;

                case 'n':
                    *dest = '\n';
                    break;

                case 't':
                    *dest = '\t';
                    break;

                case '\b':
                    *dest = (char) 7;
                    break;

                default:
                    *dest = *src;
            }

            src++;
        } else if (*src == '"')
            if (!*(src + 1))
                break;
            else if (*(src + 1) == '"') {
                src += 2;
                *dest = '"';
            } else {
                src++;
                *dest = '"';
            }
        else if (*src == '\r' || *src == '\n') {
            src++;
            dest--;    /* to compensate for the coming dest++ */
        } else {
            *dest = *src;
            src++;
        }

        dest++;
    }

    *dest = 0;
    yylval.str = str_make(PARSE_POOL, finalstring, 0);

    return stringSYM;
}


PUBLIC int lex_floatnum() {
    char *endptr;

    yylval.dubbel.val = strtod(yytext, &endptr);
    yylval.dubbel.text = yytext;

    if (*endptr)
        pars_error("Error converting numeric value %s", yytext);

    return floatnumSYM;
}


PUBLIC int lex_intnum() {
    char *c = yytext;

    yylval.num = 0L;

    while (*c) {
        int digit = *c++ - '0';
        if (yylval.num > (LONG_MAX - digit) / 10)
            return lex_floatnum();
        yylval.num = yylval.num * 10 + digit;
    }

    return intnumSYM;
}


PUBLIC int lex_id(int sym) {
    int token;
    strupr(yytext);
    token = lex_keyword(yytext, &yylval.inum);
    if (token)
        return token;
    yylval.id = id_search(yytext);
    return sym;
}


PUBLIC int lex_rem() {
    remove_trailing(yytext, "\r\n", "\n");
    yylval.str = str_make(PARSE_POOL, yytext + 2, 0);

    return remSYM;
}

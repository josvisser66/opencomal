/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Lexer.h"
#include "Parser.h"
#include "ParserTab.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/*
 *
 */
extern int lex_pos();
extern int yyparse();

namespace opencomal {

/*
 *
 */
static int pars_error_happened = 0;
static char *pars_errtxt=0;

/*
 *
 */
MemoryPool *parse_pool=new MemoryPool();

/*
 *
 */
ParseItem *Parser::parse_item=0;

/*
 *
 */
void Parser::pars_error(const char *s, ...) {
	va_list ap;
	
	if (pars_error_happened)
		return;

	if (pars_errtxt)
		::free(pars_errtxt);

	pars_error_happened = lex_pos();
	va_start(ap, s);
	asprintf(&pars_errtxt, s, ap);
	va_end(ap);
}

/*
 *
 */
int Parser::parse(const char *line) {
	Lexer::setLine(line);
	return ::yyparse();
}

}  // namespace opencomal

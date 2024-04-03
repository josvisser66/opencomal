/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_LEXER
#define HEADER_LEXER

/*
 *
 */
extern int yylex();

namespace opencomal {

/*
 *
 */
class Lexer {
	static int initialized;

	static void enter(int sym, const char *token);
	static void init();
public:
	static const char *getToken(int sym);
	static int getSym(const char *token);
	static int flattenString();
	static int floatNum();
	static int intNum();
	static int id(int sym);
	static int rem();
	static void setLine(const char *s);
};

}  // namespace opencomal

#endif


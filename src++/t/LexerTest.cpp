/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <assert.h>
#include <string.h>
#include <stdio.h>

#include "gtest/gtest.h"

#include "System.h"
#include "CString.h"
#include "Lexer.h"
#include "Identifier.h"
#include "ParserTab.h"

extern void lex_setinput(const char *);

namespace comal {

TEST(LexerTest, BasicSymbol) {
	EXPECT_EQ(Lexer::getSym("DIV"), divSYM);
	EXPECT_EQ(strcmp("DIV", Lexer::getToken(divSYM)), 0);
}

TEST(LexerTest, ParseLineOne) {
	lex_setinput("10 a#:=100.5");

	EXPECT_EQ(yylex(), intnumSYM);
	EXPECT_EQ(yylval.num, 10);
	EXPECT_EQ(yylex(), intidSYM);
	EXPECT_EQ(yylval.id, Identifier::search("a#"));
	EXPECT_EQ(yylex(), becomesSYM);
	EXPECT_EQ(yylex(), floatnumSYM);
	EXPECT_EQ(yylval.dubbel.num, 100.5);
}

TEST(LexerTest, ParseLineTwo) {
	lex_setinput("20 a$:+\"Hallo Wereld\"");

	EXPECT_EQ(yylex(), intnumSYM);
	EXPECT_EQ(yylval.num, 20);
	EXPECT_EQ(yylex(), stringidSYM);
	EXPECT_EQ(yylval.id, Identifier::search("a$"));
	EXPECT_EQ(yylex(), becplusSYM);
	EXPECT_EQ(yylex(), stringSYM);
	EXPECT_EQ(strcmp(yylval.str->getValue(), "Hallo Wereld"), 0);
}

}  // namespace comal

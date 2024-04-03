%{
/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */


/********** LEXICAL ANALYSIS for OpenComal **********/

#include <string.h>

#include "Global.h"
#include "Identifier.h"
#include "Parser.h"
#include "Lexer.h"
#include "System.h"
#include "ParserTab.h"

/* #define PDCLEX_DEBUG 1 */

int pdc_input();	/* Definition for FLEX */

#ifdef FLEX
#undef YY_INPUT
#define YY_INPUT(buf,result,maxsize) { *buf=pdc_input(); result=1; }
#endif

#ifdef PC_LEX
#undef input
#define input() pdc_input()
#endif

#undef unput
#define YY_NO_UNPUT

#define UNPUTMAXSTACKSIZE 	(MAX_LINELEN)

char curline[MAX_LINELEN];
int lineptr=0;

char unputstack[UNPUTMAXSTACKSIZE];
int unputsp=0;

using namespace opencomal;

#ifdef PDCLEX_DEBUG
#define RETURN(x) { int i=x; printf("FLEX RETURNS:%d (%s)\n",i,yytext); return i; }
#else
#define RETURN(x) return x;
#endif

%}

A			[Aa]
B			[Bb]
C			[Cc]
D			[Dd]
E			[Ee]
F			[Ff]
G			[Gg]
H			[Hh]
I			[Ii]
J			[Jj]
K			[Kk]
L			[Ll]
M			[Mm]
N			[Nn]
O			[Oo]
P			[Pp]
Q			[Qq]
R			[Rr]
S			[Ss]
T			[Tt]
U			[Uu]
V			[Vv]
W			[Ww]
X			[Xx]
Y			[Yy]

number			[0-9]
letter			[A-Za-z'_]
netter			[A-Za-z'_0-9]
exp			[Ee][\-\+]?{number}+

%%
[ \t]+						;
\r?\n						RETURN(eolnSYM);
{R}{E}{A}{D}[ \t]+{O}{N}{L}{Y}			RETURN(read_onlySYM);
{S}{E}{L}{E}{C}{T}[ \t]+{O}{U}{T}{P}{U}{T}	RETURN(select_outputSYM);
{S}{E}{L}{E}{C}{T}[ \t]+{I}{N}{P}{U}{T}		RETURN(select_inputSYM);
{A}{N}{D}[ \t]+{T}{H}{E}{N}			RETURN(andthenSYM);
{O}{R}[ \t]+{T}{H}{E}{N}			RETURN(orthenSYM);
\-						RETURN(minusSYM);
\*						RETURN(timesSYM);
\+						RETURN(plusSYM);
\/						RETURN(divideSYM);
\^						RETURN(powerSYM);
\(						RETURN(lparenSYM);
\)						RETURN(rparenSYM);
\?						RETURN(printSYM);
\=						RETURN(eqlSYM);
\:=						RETURN(becomesSYM);
\:\+						RETURN(becplusSYM);
\:\-						RETURN(becminusSYM);
\<						RETURN(lssSYM);
\<=						RETURN(leqSYM);
\<>						RETURN(neqSYM);
!=						RETURN(neqSYM);
\>						RETURN(gtrSYM);
\>=						RETURN(geqSYM);
\:						RETURN(colonSYM);
\;						RETURN(semicolonSYM);
\,						RETURN(commaSYM);
\#						RETURN(fileSYM);
\/\/[^\r\n]*					RETURN(Lexer::rem());
\"(\"\"|\\\"|[^\"\n])*\"?			RETURN(Lexer::flattenString());
{letter}{netter}*				RETURN(Lexer::id(idSYM));
{letter}{netter}*\#				RETURN(Lexer::id(intidSYM));
{letter}{netter}*\$				RETURN(Lexer::id(stringidSYM));
{number}+					RETURN(Lexer::intNum());
{number}+{exp}					RETURN(Lexer::floatNum());
{number}+\.{number}+({exp})?			RETURN(Lexer::floatNum());
.						Parser::pars_error("Unexpected character 0x%02x",*yytext);
%%


/*
 *
 */
int yywrap() {
	return 1;
}

/*
 *
 */
void pdc_unput(char c) {
	#ifdef PDCLEX_DEBUG
		printf("PDCLEX UNPUT:%c\n",c);
	#endif

	if (unputsp==UNPUTMAXSTACKSIZE)
		opencomal::system->fatal("UNPUT buffer overflow");

	unputstack[unputsp++]=c;
}


int pdc_input2() {
	if (unputsp>0) return unputstack[--unputsp];
	
	if (curline[lineptr]=='\0') return '\n';
		
	return curline[lineptr++];
}


int pdc_input() {
	char c=pdc_input2();

	#ifdef PDCLEX_DEBUG
		printf("PDCLEX INPUT:%c(%d)\n",c,(int)c);
	#endif

	return c;
}

int lex_pos() {
	return lineptr-unputsp-1+3-yyleng;
}


void lex_setinput(const char *line) {
	#ifdef FLEX
		yyrestart(NULL);
	#endif

	strcpy(curline,line);
	lineptr=0;
}
		
	
void lex_unput(char c) {
	pdc_unput(c);
}


int lex_leng() {
	return yyleng;
}

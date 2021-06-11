/* A Bison parser, made by GNU Bison 2.7.  */

/* Bison interface for Yacc-like parsers in C
   
      Copyright (C) 1984, 1989-1990, 2000-2012 Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.
   
   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

#ifndef YY_YY_PDCPARS_TAB_H_INCLUDED
# define YY_YY_PDCPARS_TAB_H_INCLUDED
/* Enabling traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     andSYM = 258,
     andthenSYM = 259,
     appendSYM = 260,
     autoSYM = 261,
     becomesSYM = 262,
     becplusSYM = 263,
     becminusSYM = 264,
     caseSYM = 265,
     chdirSYM = 266,
     closedSYM = 267,
     closeSYM = 268,
     colonSYM = 269,
     commaSYM = 270,
     compileSYM = 271,
     contSYM = 272,
     cursorSYM = 273,
     dataSYM = 274,
     delSYM = 275,
     dimSYM = 276,
     dirSYM = 277,
     divideSYM = 278,
     divSYM = 279,
     doSYM = 280,
     downtoSYM = 281,
     dynamicSYM = 282,
     editSYM = 283,
     elifSYM = 284,
     elseSYM = 285,
     endcaseSYM = 286,
     endforSYM = 287,
     endfuncSYM = 288,
     endifSYM = 289,
     endloopSYM = 290,
     endprocSYM = 291,
     endSYM = 292,
     endmoduleSYM = 293,
     endtrapSYM = 294,
     endwhileSYM = 295,
     envSYM = 296,
     enterSYM = 297,
     eolnSYM = 298,
     eorSYM = 299,
     eqlSYM = 300,
     escSYM = 301,
     execSYM = 302,
     exitSYM = 303,
     exportSYM = 304,
     externalSYM = 305,
     fileSYM = 306,
     forSYM = 307,
     funcSYM = 308,
     geqSYM = 309,
     getSYM = 310,
     gtrSYM = 311,
     handlerSYM = 312,
     ifSYM = 313,
     importSYM = 314,
     inputSYM = 315,
     inSYM = 316,
     leqSYM = 317,
     listSYM = 318,
     localSYM = 319,
     loadSYM = 320,
     loopSYM = 321,
     lparenSYM = 322,
     lssSYM = 323,
     minusSYM = 324,
     mkdirSYM = 325,
     modSYM = 326,
     moduleSYM = 327,
     nameSYM = 328,
     neqSYM = 329,
     newSYM = 330,
     nullSYM = 331,
     ofSYM = 332,
     openSYM = 333,
     orSYM = 334,
     orthenSYM = 335,
     osSYM = 336,
     otherwiseSYM = 337,
     pageSYM = 338,
     plusSYM = 339,
     powerSYM = 340,
     printSYM = 341,
     procSYM = 342,
     quitSYM = 343,
     randomSYM = 344,
     readSYM = 345,
     read_onlySYM = 346,
     refSYM = 347,
     renumberSYM = 348,
     repeatSYM = 349,
     restoreSYM = 350,
     retrySYM = 351,
     returnSYM = 352,
     rmdirSYM = 353,
     rndSYM = 354,
     rparenSYM = 355,
     runSYM = 356,
     saveSYM = 357,
     scanSYM = 358,
     select_inputSYM = 359,
     select_outputSYM = 360,
     semicolonSYM = 361,
     staticSYM = 362,
     stepSYM = 363,
     stopSYM = 364,
     sysSYM = 365,
     syssSYM = 366,
     thenSYM = 367,
     timesSYM = 368,
     toSYM = 369,
     traceSYM = 370,
     trapSYM = 371,
     unitSYM = 372,
     untilSYM = 373,
     useSYM = 374,
     usingSYM = 375,
     whenSYM = 376,
     whileSYM = 377,
     writeSYM = 378,
     rnSYM = 379,
     rsSYM = 380,
     tnrnSYM = 381,
     tnrsSYM = 382,
     tsrnSYM = 383,
     tonrsSYM = 384,
     tsrsSYM = 385,
     floatnumSYM = 386,
     idSYM = 387,
     intidSYM = 388,
     stringidSYM = 389,
     intnumSYM = 390,
     remSYM = 391,
     stringSYM = 392,
     USIGN = 393
   };
#endif


#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{
/* Line 2058 of yacc.c  */
#line 38 "pdcpars.y"

		long num;
		int inum;
		struct string *str;
		struct id_rec *id;
		struct id_list *id_root;
		struct dubbel dubbel;
		struct expression *exp;
		struct { struct id_rec *id; int array; } oneparm;
		struct two_num twonum;
		struct two_exp twoexp;
		struct two_exp *twoexpp;
		struct comal_line cl;
		struct comal_line *pcl;
		struct exp_list *expptr;
		struct ext_rec *extptr;
		struct dim_list *dimptr;
		struct dim_ension *dimensionptr;
		struct parm_list *parmptr;
		struct print_list *printptr;
		struct import_list *importptr;
		struct input_modifier *imod;
		struct when_list *whenptr;
		struct assign_list *assignptr;
		struct open_rec openrec;
	

/* Line 2058 of yacc.c  */
#line 223 "pdcpars.tab.h"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif

extern YYSTYPE yylval;

#ifdef YYPARSE_PARAM
#if defined __STDC__ || defined __cplusplus
int yyparse (void *YYPARSE_PARAM);
#else
int yyparse ();
#endif
#else /* ! YYPARSE_PARAM */
#if defined __STDC__ || defined __cplusplus
int yyparse (void);
#else
int yyparse ();
#endif
#endif /* ! YYPARSE_PARAM */

#endif /* !YY_YY_PDCPARS_TAB_H_INCLUDED  */

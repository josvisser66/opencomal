/* A Bison parser, made by GNU Bison 2.7.  */

/* Bison implementation for Yacc-like parsers in C
   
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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output.  */
#define YYBISON 1

/* Bison version.  */
#define YYBISON_VERSION "2.7"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* Copy the first part of user declarations.  */
/* Line 371 of yacc.c  */
#line 1 "pdcpars.y"

#define YYDEBUG 1

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2002 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */


/* The OpenComal parser */

#define PDCPARS

#include "pdcglob.h"
#include "pdcparss.h"
#include "pdcmisc.h"
#include "pdcid.h"
#include "pdcprog.h"

#include <string.h>

#define yyunion(x,y)	( (*(x)) = (*(y)) )

PUBLIC struct comal_line c_line;

PRIVATE void p_error(char *msg);

extern int yylex();


/* Line 371 of yacc.c  */
#line 104 "pdcpars.tab.c"

# ifndef YY_NULL
#  if defined __cplusplus && 201103L <= __cplusplus
#   define YY_NULL nullptr
#  else
#   define YY_NULL 0
#  endif
# endif

/* Enabling verbose error messages.  */
#ifdef YYERROR_VERBOSE
# undef YYERROR_VERBOSE
# define YYERROR_VERBOSE 1
#else
# define YYERROR_VERBOSE 0
#endif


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
/* Line 387 of yacc.c  */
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
	

/* Line 387 of yacc.c  */
#line 310 "pdcpars.tab.c"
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



/* Copy the second part of user declarations.  */

/* Line 390 of yacc.c  */
#line 338 "pdcpars.tab.c"

#ifdef short
# undef short
#endif

#ifdef YYTYPE_UINT8
typedef YYTYPE_UINT8 yytype_uint8;
#else
typedef unsigned char yytype_uint8;
#endif

#ifdef YYTYPE_INT8
typedef YYTYPE_INT8 yytype_int8;
#elif (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
typedef signed char yytype_int8;
#else
typedef short int yytype_int8;
#endif

#ifdef YYTYPE_UINT16
typedef YYTYPE_UINT16 yytype_uint16;
#else
typedef unsigned short int yytype_uint16;
#endif

#ifdef YYTYPE_INT16
typedef YYTYPE_INT16 yytype_int16;
#else
typedef short int yytype_int16;
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif ! defined YYSIZE_T && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned int
# endif
#endif

#define YYSIZE_MAXIMUM ((YYSIZE_T) -1)

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YYUSE(E) ((void) (E))
#else
# define YYUSE(E) /* empty */
#endif

/* Identity function, used to suppress warnings about constant conditions.  */
#ifndef lint
# define YYID(N) (N)
#else
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static int
YYID (int yyi)
#else
static int
YYID (yyi)
    int yyi;
#endif
{
  return yyi;
}
#endif

#if ! defined yyoverflow || YYERROR_VERBOSE

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's `empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (YYID (0))
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
	     && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* ! defined yyoverflow || YYERROR_VERBOSE */


#if (! defined yyoverflow \
     && (! defined __cplusplus \
	 || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yytype_int16 yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (sizeof (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (sizeof (yytype_int16) + sizeof (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)				\
    do									\
      {									\
	YYSIZE_T yynewbytes;						\
	YYCOPY (&yyptr->Stack_alloc, Stack, yysize);			\
	Stack = &yyptr->Stack_alloc;					\
	yynewbytes = yystacksize * sizeof (*Stack) + YYSTACK_GAP_MAXIMUM; \
	yyptr += yynewbytes / sizeof (*yyptr);				\
      }									\
    while (YYID (0))

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, (Count) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYSIZE_T yyi;                         \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (YYID (0))
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  254
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   1665

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  139
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  134
/* YYNRULES -- Number of rules.  */
#define YYNRULES  381
/* YYNRULES -- Number of states.  */
#define YYNSTATES  601

/* YYTRANSLATE(YYLEX) -- Bison symbol number corresponding to YYLEX.  */
#define YYUNDEFTOK  2
#define YYMAXUTOK   393

#define YYTRANSLATE(YYX)						\
  ((unsigned int) (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)

/* YYTRANSLATE[YYLEX] -- Bison symbol number corresponding to YYLEX.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138
};

#if YYDEBUG
/* YYPRHS[YYN] -- Index of the first RHS symbol of rule number YYN in
   YYRHS.  */
static const yytype_uint16 yyprhs[] =
{
       0,     0,     3,     6,     9,    11,    15,    17,    19,    21,
      22,    24,    26,    29,    32,    35,    38,    40,    43,    45,
      47,    50,    52,    55,    58,    61,    64,    67,    72,    75,
      80,    81,    83,    86,    89,    93,    95,    99,   102,   103,
     105,   109,   112,   113,   115,   117,   118,   120,   122,   124,
     126,   128,   130,   132,   134,   136,   138,   140,   142,   144,
     146,   148,   150,   152,   154,   156,   158,   160,   162,   164,
     166,   168,   170,   172,   174,   176,   178,   180,   182,   184,
     186,   188,   190,   192,   194,   196,   198,   200,   202,   204,
     206,   208,   210,   212,   214,   216,   218,   221,   223,   225,
     227,   230,   232,   235,   237,   239,   241,   243,   245,   248,
     250,   252,   254,   256,   258,   262,   265,   268,   272,   274,
     278,   283,   286,   289,   292,   295,   298,   301,   304,   307,
     310,   314,   316,   319,   321,   325,   330,   333,   336,   340,
     342,   345,   349,   354,   357,   359,   361,   363,   364,   368,
     372,   374,   376,   380,   384,   388,   392,   394,   396,   399,
     409,   411,   413,   416,   417,   423,   428,   433,   436,   440,
     442,   446,   448,   451,   452,   460,   462,   464,   466,   470,
     473,   475,   479,   486,   490,   492,   494,   498,   500,   504,
     506,   508,   510,   512,   513,   519,   523,   526,   529,   532,
     535,   538,   541,   544,   547,   550,   554,   556,   558,   561,
     563,   565,   569,   571,   574,   576,   580,   582,   585,   587,
     590,   592,   594,   596,   598,   600,   602,   607,   612,   616,
     618,   622,   624,   628,   632,   634,   636,   638,   640,   642,
     644,   646,   648,   651,   653,   658,   663,   665,   667,   669,
     673,   677,   681,   685,   689,   693,   697,   701,   705,   709,
     713,   717,   721,   725,   729,   733,   737,   741,   745,   749,
     753,   757,   761,   765,   769,   772,   775,   777,   779,   781,
     786,   791,   793,   798,   805,   807,   812,   816,   818,   822,
     824,   828,   830,   831,   833,   836,   841,   846,   848,   851,
     853,   858,   862,   869,   873,   874,   878,   882,   885,   888,
     892,   895,   899,   901,   902,   904,   905,   907,   908,   910,
     911,   913,   914,   916,   917,   921,   923,   925,   927,   929,
     931,   933,   938,   943,   945,   947,   952,   955,   961,   966,
     970,   976,   979,   983,   987,   988,   992,   993,   997,   999,
    1001,  1004,  1007,  1010,  1013,  1015,  1020,  1022,  1024,  1026,
    1028,  1032,  1034,  1038,  1040,  1043,  1044,  1048,  1050,  1052,
    1053,  1055,  1056,  1058,  1059,  1061,  1062,  1064,  1065,  1067,
    1068,  1070
};

/* YYRHS -- A `-1'-separated list of the rules' RHS.  */
static const yytype_int16 yyrhs[] =
{
     140,     0,    -1,   141,    43,    -1,     1,    43,    -1,   143,
      -1,   135,   148,   142,    -1,   150,    -1,   142,    -1,   136,
      -1,    -1,    88,    -1,   144,    -1,   102,   267,    -1,    65,
     267,    -1,    42,   137,    -1,    41,   245,    -1,   101,    -1,
      16,   137,    -1,    75,    -1,   103,    -1,     6,   147,    -1,
      17,    -1,    20,   145,    -1,    28,   145,    -1,    93,   146,
      -1,    63,   145,    -1,    63,   137,    -1,    63,   145,    15,
     137,    -1,    63,   260,    -1,    63,   260,    15,   137,    -1,
      -1,   135,    -1,    69,   135,    -1,   135,    69,    -1,   135,
      69,   135,    -1,   135,    -1,   135,    15,   135,    -1,    15,
     135,    -1,    -1,   135,    -1,   135,    15,   135,    -1,    15,
     135,    -1,    -1,   149,    -1,   150,    -1,    -1,   156,    -1,
     162,    -1,   178,    -1,   179,    -1,   182,    -1,   185,    -1,
     186,    -1,   200,    -1,   153,    -1,   209,    -1,   213,    -1,
     220,    -1,   221,    -1,   230,    -1,   151,    -1,   157,    -1,
     159,    -1,   158,    -1,   163,    -1,   170,    -1,   164,    -1,
     167,    -1,   166,    -1,   181,    -1,   155,    -1,   187,    -1,
     189,    -1,   161,    -1,   191,    -1,   193,    -1,   194,    -1,
     201,    -1,   202,    -1,   203,    -1,   160,    -1,   204,    -1,
     205,    -1,   206,    -1,   207,    -1,   208,    -1,   210,    -1,
     211,    -1,   165,    -1,   154,    -1,   222,    -1,   231,    -1,
     223,    -1,   152,    -1,    30,    -1,    31,    -1,    33,   244,
      -1,    34,    -1,    66,    -1,    35,    -1,    36,   245,    -1,
      40,    -1,    32,   242,    -1,    82,    -1,    94,    -1,   116,
      -1,    57,    -1,    39,    -1,    38,   245,    -1,    76,    -1,
      37,    -1,    48,    -1,    83,    -1,    96,    -1,    72,   132,
     255,    -1,   119,   263,    -1,    49,   262,    -1,    10,   232,
     268,    -1,    13,    -1,    13,   247,   265,    -1,    18,   233,
      15,   233,    -1,    11,   235,    -1,    98,   235,    -1,    70,
     235,    -1,    19,   265,    -1,    20,   235,    -1,    22,   237,
      -1,   117,   235,    -1,   107,   168,    -1,    64,   168,    -1,
     168,    15,   169,    -1,   169,    -1,   261,   174,    -1,   134,
      -1,   134,    77,   233,    -1,   134,   175,   173,   233,    -1,
     134,   175,    -1,    21,   171,    -1,   171,    15,   172,    -1,
     172,    -1,   261,   175,    -1,   134,    77,   233,    -1,   134,
     175,   173,   233,    -1,   134,   175,    -1,    77,    -1,   113,
      -1,   175,    -1,    -1,    67,   176,   100,    -1,   176,    15,
     177,    -1,   177,    -1,   233,    -1,   233,    14,   233,    -1,
     233,     9,   233,    -1,    29,   233,   270,    -1,    48,   180,
     233,    -1,    58,    -1,   121,    -1,    47,   231,    -1,    52,
     250,   228,   233,   183,   233,   184,   269,   266,    -1,   114,
      -1,    26,    -1,   108,   233,    -1,    -1,    53,   260,   256,
     272,   255,    -1,    58,   233,   270,   266,    -1,    59,   260,
      14,   188,    -1,    59,   188,    -1,   188,    15,   259,    -1,
     259,    -1,    60,   190,   248,    -1,   254,    -1,   137,    14,
      -1,    -1,    78,    51,   233,    15,   235,    15,   192,    -1,
      90,    -1,   123,    -1,     5,    -1,    89,   233,   271,    -1,
      81,   235,    -1,   195,    -1,   195,   197,   199,    -1,   195,
     120,   235,    14,   196,   199,    -1,   195,   254,   197,    -1,
      86,    -1,   106,    -1,   196,   198,   233,    -1,   233,    -1,
     197,   198,   232,    -1,   232,    -1,    15,    -1,   106,    -1,
     198,    -1,    -1,    87,   132,   256,   272,   255,    -1,    90,
     246,   248,    -1,    95,   245,    -1,    97,   243,    -1,   101,
     235,    -1,   105,   235,    -1,   104,   235,    -1,   109,   243,
      -1,   110,   265,    -1,   118,   233,    -1,   115,   233,    -1,
     116,    46,   212,    -1,    84,    -1,    69,    -1,   121,   214,
      -1,   215,    -1,   217,    -1,   215,    15,   216,    -1,   216,
      -1,   219,   233,    -1,   233,    -1,   217,    15,   218,    -1,
     218,    -1,   219,   235,    -1,   235,    -1,    61,   235,    -1,
      56,    -1,    68,    -1,    45,    -1,    74,    -1,    54,    -1,
      62,    -1,   122,   233,   269,   266,    -1,    94,   150,   118,
     233,    -1,   123,   254,   265,    -1,   224,    -1,   224,   106,
     225,    -1,   225,    -1,   250,   226,   233,    -1,   252,   227,
     235,    -1,   228,    -1,   229,    -1,   228,    -1,     8,    -1,
      45,    -1,     7,    -1,     8,    -1,     9,    -1,   132,    14,
      -1,   132,    -1,   132,    67,   265,   100,    -1,   132,    67,
     264,   100,    -1,   233,    -1,   235,    -1,   234,    -1,   234,
      45,   234,    -1,   234,    74,   234,    -1,   234,    68,   234,
      -1,   234,    56,   234,    -1,   234,    62,   234,    -1,   234,
      54,   234,    -1,   234,     3,   234,    -1,   234,     4,   234,
      -1,   234,    79,   234,    -1,   234,    80,   234,    -1,   234,
      44,   234,    -1,   234,    84,   234,    -1,   234,    69,   234,
      -1,   234,   113,   234,    -1,   234,    23,   234,    -1,   234,
      85,   234,    -1,   234,    24,   234,    -1,   234,    71,   234,
      -1,   236,    45,   236,    -1,   236,    74,   236,    -1,   236,
      68,   236,    -1,   236,    56,   236,    -1,   236,    62,   236,
      -1,   236,    54,   236,    -1,   236,    61,   236,    -1,    69,
     234,    -1,    84,   234,    -1,   135,    -1,   131,    -1,   251,
      -1,   128,    67,   236,   100,    -1,   126,    67,   234,   100,
      -1,    99,    -1,    99,    67,   234,   100,    -1,    99,    67,
     234,    15,   234,   100,    -1,   124,    -1,   110,    67,   265,
     100,    -1,    67,   234,   100,    -1,   236,    -1,   236,    84,
     238,    -1,   238,    -1,   236,   113,   234,    -1,   235,    -1,
      -1,   253,    -1,   238,   240,    -1,   127,    67,   234,   100,
      -1,   130,    67,   236,   100,    -1,   125,    -1,   129,   239,
      -1,   137,    -1,   111,    67,   265,   100,    -1,    67,   236,
     100,    -1,    55,    67,   234,    15,   234,   100,    -1,    67,
     234,   100,    -1,    -1,    67,   241,   100,    -1,   233,    14,
     233,    -1,    14,   233,    -1,   233,    14,    -1,    14,   233,
      14,    -1,     9,   233,    -1,   233,     9,   233,    -1,   250,
      -1,    -1,   232,    -1,    -1,   260,    -1,    -1,   132,    -1,
      -1,   254,    -1,    -1,    51,    -1,    -1,   248,    15,   249,
      -1,   249,    -1,   250,    -1,   252,    -1,   251,    -1,   231,
      -1,   133,    -1,   133,    67,   265,   100,    -1,   133,    67,
     264,   100,    -1,   253,    -1,   134,    -1,   134,    67,   265,
     100,    -1,   134,   240,    -1,   134,    67,   265,   100,   240,
      -1,   134,    67,   264,   100,    -1,    51,   233,    14,    -1,
      51,   233,    15,   233,    14,    -1,    50,   235,    -1,    27,
      50,   235,    -1,   107,    50,   235,    -1,    -1,    67,   257,
     100,    -1,    -1,   257,    15,   258,    -1,   258,    -1,   259,
      -1,    92,   259,    -1,    73,   260,    -1,    87,   132,    -1,
      53,   260,    -1,   260,    -1,   260,    67,   264,   100,    -1,
     261,    -1,   134,    -1,   132,    -1,   133,    -1,   260,    15,
     262,    -1,   260,    -1,   132,    15,   263,    -1,   132,    -1,
     264,    15,    -1,    -1,   265,    15,   232,    -1,   232,    -1,
     150,    -1,    -1,   137,    -1,    -1,    77,    -1,    -1,    25,
      -1,    -1,   112,    -1,    -1,    91,    -1,    -1,    12,    -1,
      -1
};

/* YYRLINE[YYN] -- source line where rule number YYN was defined.  */
static const yytype_uint16 yyrline[] =
{
       0,   244,   244,   249,   258,   263,   271,   276,   282,   284,
     290,   294,   295,   300,   305,   310,   315,   320,   325,   329,
     333,   338,   342,   347,   352,   359,   366,   374,   381,   387,
     396,   399,   403,   407,   411,   417,   421,   425,   430,   435,
     439,   443,   449,   455,   456,   458,   463,   464,   465,   466,
     467,   468,   469,   470,   471,   472,   473,   474,   475,   476,
     477,   480,   481,   482,   483,   484,   485,   486,   487,   488,
     489,   490,   491,   492,   493,   494,   495,   496,   497,   498,
     499,   500,   501,   502,   503,   504,   505,   506,   507,   508,
     509,   510,   515,   516,   519,   523,   527,   531,   535,   539,
     543,   547,   551,   555,   559,   565,   570,   574,   578,   584,
     588,   592,   597,   601,   607,   617,   624,   631,   638,   643,
     650,   658,   665,   672,   679,   686,   693,   700,   707,   715,
     722,   727,   734,   738,   742,   746,   750,   757,   764,   769,
     776,   780,   784,   788,   794,   795,   798,   800,   805,   811,
     816,   823,   829,   835,   843,   850,   857,   858,   861,   868,
     880,   884,   890,   895,   900,   911,   919,   925,   933,   940,
     949,   957,   963,   970,   975,   984,   988,   992,   996,  1004,
    1011,  1018,  1025,  1034,  1045,  1046,  1049,  1053,  1059,  1063,
    1069,  1073,  1079,  1081,  1086,  1097,  1105,  1112,  1119,  1126,
    1134,  1141,  1148,  1155,  1162,  1174,  1181,  1185,  1191,  1198,
    1199,  1202,  1207,  1210,  1214,  1220,  1225,  1228,  1232,  1236,
    1242,  1246,  1250,  1254,  1258,  1262,  1268,  1276,  1284,  1292,
    1299,  1304,  1310,  1314,  1320,  1321,  1324,  1325,  1331,  1335,
    1341,  1345,  1351,  1358,  1362,  1366,  1372,  1373,  1376,  1382,
    1386,  1390,  1394,  1398,  1402,  1406,  1410,  1414,  1418,  1422,
    1426,  1430,  1434,  1438,  1442,  1446,  1450,  1454,  1458,  1462,
    1466,  1470,  1474,  1478,  1482,  1486,  1490,  1494,  1498,  1499,
    1503,  1507,  1511,  1515,  1519,  1523,  1527,  1533,  1539,  1543,
    1544,  1550,  1552,  1557,  1558,  1562,  1566,  1570,  1574,  1578,
    1582,  1586,  1590,  1596,  1601,  1606,  1612,  1617,  1622,  1627,
    1632,  1637,  1644,  1646,  1651,  1653,  1658,  1660,  1665,  1667,
    1672,  1679,  1684,  1685,  1688,  1692,  1698,  1699,  1702,  1709,
    1710,  1714,  1718,  1724,  1731,  1735,  1739,  1743,  1747,  1753,
    1758,  1765,  1773,  1781,  1790,  1795,  1800,  1805,  1810,  1817,
    1824,  1831,  1838,  1845,  1854,  1859,  1866,  1867,  1870,  1871,
    1874,  1878,  1884,  1888,  1894,  1895,  1898,  1902,  1908,  1919,
    1924,  1926,  1931,  1932,  1935,  1936,  1939,  1940,  1943,  1948,
    1953,  1958
};
#endif

#if YYDEBUG || YYERROR_VERBOSE || 0
/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "$end", "error", "$undefined", "andSYM", "andthenSYM", "appendSYM",
  "autoSYM", "becomesSYM", "becplusSYM", "becminusSYM", "caseSYM",
  "chdirSYM", "closedSYM", "closeSYM", "colonSYM", "commaSYM",
  "compileSYM", "contSYM", "cursorSYM", "dataSYM", "delSYM", "dimSYM",
  "dirSYM", "divideSYM", "divSYM", "doSYM", "downtoSYM", "dynamicSYM",
  "editSYM", "elifSYM", "elseSYM", "endcaseSYM", "endforSYM", "endfuncSYM",
  "endifSYM", "endloopSYM", "endprocSYM", "endSYM", "endmoduleSYM",
  "endtrapSYM", "endwhileSYM", "envSYM", "enterSYM", "eolnSYM", "eorSYM",
  "eqlSYM", "escSYM", "execSYM", "exitSYM", "exportSYM", "externalSYM",
  "fileSYM", "forSYM", "funcSYM", "geqSYM", "getSYM", "gtrSYM",
  "handlerSYM", "ifSYM", "importSYM", "inputSYM", "inSYM", "leqSYM",
  "listSYM", "localSYM", "loadSYM", "loopSYM", "lparenSYM", "lssSYM",
  "minusSYM", "mkdirSYM", "modSYM", "moduleSYM", "nameSYM", "neqSYM",
  "newSYM", "nullSYM", "ofSYM", "openSYM", "orSYM", "orthenSYM", "osSYM",
  "otherwiseSYM", "pageSYM", "plusSYM", "powerSYM", "printSYM", "procSYM",
  "quitSYM", "randomSYM", "readSYM", "read_onlySYM", "refSYM",
  "renumberSYM", "repeatSYM", "restoreSYM", "retrySYM", "returnSYM",
  "rmdirSYM", "rndSYM", "rparenSYM", "runSYM", "saveSYM", "scanSYM",
  "select_inputSYM", "select_outputSYM", "semicolonSYM", "staticSYM",
  "stepSYM", "stopSYM", "sysSYM", "syssSYM", "thenSYM", "timesSYM",
  "toSYM", "traceSYM", "trapSYM", "unitSYM", "untilSYM", "useSYM",
  "usingSYM", "whenSYM", "whileSYM", "writeSYM", "rnSYM", "rsSYM",
  "tnrnSYM", "tnrsSYM", "tsrnSYM", "tonrsSYM", "tsrsSYM", "floatnumSYM",
  "idSYM", "intidSYM", "stringidSYM", "intnumSYM", "remSYM", "stringSYM",
  "USIGN", "$accept", "a_comal_line", "comal_line", "optrem", "command",
  "list_cmd", "line_range", "renumlines", "autolines", "program_line",
  "complex_stat", "simple_stat", "complex_1word", "simple_1word",
  "module_stat", "use_stat", "export_stat", "case_stat", "close_stat",
  "cursor_stat", "chdir_stat", "rmdir_stat", "mkdir_stat", "data_stat",
  "del_stat", "dir_stat", "unit_stat", "static_stat", "local_stat",
  "local_list", "local_item", "dim_stat", "dim_list", "dim_item", "of",
  "opt_dim_ensions", "dim_ensions", "dim_ension_list", "dim_ension",
  "elif_stat", "exit_stat", "ifwhen", "exec_stat", "for_stat", "todownto",
  "optstep", "func_stat", "if_stat", "import_stat", "import_list",
  "input_stat", "input_modifier", "open_stat", "open_type", "os_stat",
  "print_stat", "printi", "prnum_list", "print_list", "pr_sep",
  "optpr_sep", "proc_stat", "read_stat", "restore_stat", "return_stat",
  "run_stat", "select_out_stat", "select_in_stat", "stop_stat", "sys_stat",
  "until_stat", "trace_stat", "trap_stat", "plusorminus", "when_stat",
  "when_list", "when_numlist", "when_numitem", "when_strlist",
  "when_stritem", "relop", "while_stat", "repeat_stat", "write_stat",
  "assign_stat", "assign_list", "assign_item", "nassign", "sassign",
  "assign1", "assign2", "label_stat", "xid", "exp", "numexp", "numexp2",
  "stringexp", "stringexp2", "opt_stringexp", "string_factor", "opt_arg",
  "substr_spec", "substr_spec2", "optnumlvalue", "optexp", "optid",
  "optid2", "optfile", "optfileS", "lval_list", "lvalue", "numlvalue",
  "numlvalue2", "strlvalue", "strlvalue2", "file_designator",
  "opt_external", "procfunc_head", "parmlist", "parmitem", "oneparm", "id",
  "numid", "idlist", "idSYMlist", "opt_commalist", "exp_list",
  "optsimple_stat", "optfilename", "optof", "optdo", "optthen",
  "optread_only", "optclosed", YY_NULL
};
#endif

# ifdef YYPRINT
/* YYTOKNUM[YYLEX-NUM] -- Internal token number corresponding to
   token YYLEX-NUM.  */
static const yytype_uint16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292,   293,   294,
     295,   296,   297,   298,   299,   300,   301,   302,   303,   304,
     305,   306,   307,   308,   309,   310,   311,   312,   313,   314,
     315,   316,   317,   318,   319,   320,   321,   322,   323,   324,
     325,   326,   327,   328,   329,   330,   331,   332,   333,   334,
     335,   336,   337,   338,   339,   340,   341,   342,   343,   344,
     345,   346,   347,   348,   349,   350,   351,   352,   353,   354,
     355,   356,   357,   358,   359,   360,   361,   362,   363,   364,
     365,   366,   367,   368,   369,   370,   371,   372,   373,   374,
     375,   376,   377,   378,   379,   380,   381,   382,   383,   384,
     385,   386,   387,   388,   389,   390,   391,   392,   393
};
# endif

/* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_uint16 yyr1[] =
{
       0,   139,   140,   140,   141,   141,   141,   141,   142,   142,
     143,   143,   143,   143,   143,   143,   143,   143,   143,   143,
     143,   143,   143,   143,   143,   144,   144,   144,   144,   144,
     145,   145,   145,   145,   145,   146,   146,   146,   146,   147,
     147,   147,   147,   148,   148,   148,   149,   149,   149,   149,
     149,   149,   149,   149,   149,   149,   149,   149,   149,   149,
     149,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   150,   150,   151,   151,   151,   151,   151,   151,
     151,   151,   151,   151,   151,   151,   151,   151,   151,   152,
     152,   152,   152,   152,   153,   154,   155,   156,   157,   157,
     158,   159,   160,   161,   162,   163,   164,   165,   166,   167,
     168,   168,   169,   169,   169,   169,   169,   170,   171,   171,
     172,   172,   172,   172,   173,   173,   174,   174,   175,   176,
     176,   177,   177,   177,   178,   179,   180,   180,   181,   182,
     183,   183,   184,   184,   185,   186,   187,   187,   188,   188,
     189,   190,   190,   190,   191,   192,   192,   192,   192,   193,
     194,   194,   194,   194,   195,   195,   196,   196,   197,   197,
     198,   198,   199,   199,   200,   201,   202,   203,   204,   205,
     206,   207,   208,   209,   210,   211,   212,   212,   213,   214,
     214,   215,   215,   216,   216,   217,   217,   218,   218,   218,
     219,   219,   219,   219,   219,   219,   220,   221,   222,   223,
     224,   224,   225,   225,   226,   226,   227,   227,   228,   228,
     229,   229,   230,   231,   231,   231,   232,   232,   233,   234,
     234,   234,   234,   234,   234,   234,   234,   234,   234,   234,
     234,   234,   234,   234,   234,   234,   234,   234,   234,   234,
     234,   234,   234,   234,   234,   234,   234,   234,   234,   234,
     234,   234,   234,   234,   234,   234,   234,   235,   236,   236,
     236,   237,   237,   238,   238,   238,   238,   238,   238,   238,
     238,   238,   238,   239,   239,   240,   241,   241,   241,   241,
     241,   241,   242,   242,   243,   243,   244,   244,   245,   245,
     246,   246,   247,   247,   248,   248,   249,   249,   250,   251,
     251,   251,   251,   252,   253,   253,   253,   253,   253,   254,
     254,   255,   255,   255,   255,   256,   256,   257,   257,   258,
     258,   258,   258,   258,   259,   259,   260,   260,   261,   261,
     262,   262,   263,   263,   264,   264,   265,   265,   266,   266,
     267,   267,   268,   268,   269,   269,   270,   270,   271,   271,
     272,   272
};

/* YYR2[YYN] -- Number of symbols composing right hand side of rule YYN.  */
static const yytype_uint8 yyr2[] =
{
       0,     2,     2,     2,     1,     3,     1,     1,     1,     0,
       1,     1,     2,     2,     2,     2,     1,     2,     1,     1,
       2,     1,     2,     2,     2,     2,     2,     4,     2,     4,
       0,     1,     2,     2,     3,     1,     3,     2,     0,     1,
       3,     2,     0,     1,     1,     0,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     2,     1,     1,     1,
       2,     1,     2,     1,     1,     1,     1,     1,     2,     1,
       1,     1,     1,     1,     3,     2,     2,     3,     1,     3,
       4,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       3,     1,     2,     1,     3,     4,     2,     2,     3,     1,
       2,     3,     4,     2,     1,     1,     1,     0,     3,     3,
       1,     1,     3,     3,     3,     3,     1,     1,     2,     9,
       1,     1,     2,     0,     5,     4,     4,     2,     3,     1,
       3,     1,     2,     0,     7,     1,     1,     1,     3,     2,
       1,     3,     6,     3,     1,     1,     3,     1,     3,     1,
       1,     1,     1,     0,     5,     3,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     3,     1,     1,     2,     1,
       1,     3,     1,     2,     1,     3,     1,     2,     1,     2,
       1,     1,     1,     1,     1,     1,     4,     4,     3,     1,
       3,     1,     3,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     2,     1,     4,     4,     1,     1,     1,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     2,     2,     1,     1,     1,     4,
       4,     1,     4,     6,     1,     4,     3,     1,     3,     1,
       3,     1,     0,     1,     2,     4,     4,     1,     2,     1,
       4,     3,     6,     3,     0,     3,     3,     2,     2,     3,
       2,     3,     1,     0,     1,     0,     1,     0,     1,     0,
       1,     0,     1,     0,     3,     1,     1,     1,     1,     1,
       1,     4,     4,     1,     1,     4,     2,     5,     4,     3,
       5,     2,     3,     3,     0,     3,     0,     3,     1,     1,
       2,     2,     2,     2,     1,     4,     1,     1,     1,     1,
       3,     1,     3,     1,     2,     0,     3,     1,     1,     0,
       1,     0,     1,     0,     1,     0,     1,     0,     1,     0,
       1,     0
};

/* YYDEFACT[STATE-NAME] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE doesn't specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint16 yydefact[] =
{
       0,     0,    42,     0,   323,     0,    21,     0,    30,     0,
     292,    30,   110,   319,     0,     0,   111,     0,     0,   173,
      30,     0,   371,     0,    18,   109,     0,     0,   112,   184,
      10,   321,    38,   319,   113,   315,     0,    16,   371,    19,
       0,     0,   185,     0,   315,     0,     0,     0,     0,     0,
       0,   243,   330,   334,    45,     8,     0,     0,     7,     4,
      11,     6,    93,    89,    70,    61,    63,    62,    80,    73,
      64,    66,    88,    68,    67,    65,    69,    71,    72,    74,
      75,    76,   180,    77,    78,    79,    81,    82,    83,    84,
      85,    86,    87,    90,    92,   229,   231,   329,     0,   328,
       0,   333,     3,     0,    39,    20,     0,     0,     0,   297,
       0,   304,     0,   299,   121,   287,   289,   293,   322,     0,
      17,     0,     0,     0,   281,     0,   284,     0,     0,   277,
     276,   329,     0,   248,     0,   278,     0,    31,    22,   125,
     358,   359,     0,   137,   139,     0,   291,   126,    23,   318,
      15,    14,   158,   357,   361,   356,   116,   167,   169,   354,
       0,     0,     0,   171,    26,    25,    28,   133,   129,   131,
     147,   370,    13,   123,     0,   179,     0,   320,     0,    35,
      24,   196,   314,   246,   247,   287,   197,   122,   198,    12,
     200,   199,   128,   201,   367,   202,   204,     0,   127,   363,
     115,     0,   365,   365,   365,   336,     0,     0,     0,     0,
      94,    95,   313,   317,    97,    99,   319,   319,   107,   101,
     111,     0,     0,   106,     0,    98,     0,   103,     0,   104,
       0,   105,     0,     0,     0,   243,     9,    43,    44,    60,
      54,    46,    47,    48,    49,    50,    51,    52,    53,    55,
      56,    57,    58,    59,     1,     2,     0,   193,   189,     0,
       0,   239,   240,   241,   238,     0,   234,   235,   237,     0,
     236,    41,     0,     0,     0,     0,     0,     0,   298,     0,
       0,     0,     0,   294,   119,     0,     0,   274,   275,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    32,
      33,     0,     0,   143,     0,   140,     0,     0,     0,   365,
       0,   172,   170,   325,   326,   327,     0,     0,     0,   136,
       0,   132,   146,     0,   195,    37,     0,     0,   207,   206,
     205,     0,   228,     0,     0,     0,     0,     0,     0,   246,
       0,     0,     0,   373,   124,   377,   102,   312,    96,   316,
     100,   108,   156,   157,     0,     0,   346,   377,   344,   346,
       0,   203,   222,   224,   220,     0,   225,   221,   223,   208,
     209,   212,   210,   216,     0,   214,   218,   375,   242,     5,
       0,   190,   191,   192,   181,   183,   230,   232,   233,    40,
       0,   301,     0,     0,     0,     0,   288,   290,     0,   286,
       0,     0,     0,     0,   120,   255,   256,   263,   265,   259,
     249,   254,   252,   253,   251,   261,   266,   250,   257,   258,
     260,   264,   262,   267,   272,   270,   273,   271,   269,   268,
      34,     0,   150,   151,   141,   144,   145,     0,   138,   360,
     168,   354,   166,     0,   339,     0,     0,    27,    29,   134,
       0,   130,     0,    36,   366,   362,   364,   245,   244,   332,
     331,   310,   307,     0,   308,   305,   338,   335,   372,   117,
     376,   154,   155,     0,     0,   381,   369,     0,     0,     0,
     114,   381,     0,   219,     0,     0,   213,   217,   374,   369,
       0,   188,     0,     0,   300,   295,   303,   296,     0,   282,
     285,   280,   279,     0,   148,     0,     0,   142,   355,     0,
     324,   135,     0,   309,   311,   306,   337,     0,     0,     0,
       0,     0,     0,   348,   349,   380,   344,   368,   165,     0,
     341,     0,   344,   227,   211,     0,   215,     0,   226,   193,
     187,     0,     0,   149,   153,   152,   340,     0,   161,   160,
       0,   353,   351,   352,   350,     0,   345,   164,   342,   343,
     194,   192,   182,   302,   283,   177,     0,   175,   176,   174,
     163,   347,   186,   379,     0,   375,   378,   178,   162,   369,
     159
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
      -1,    56,    57,    58,    59,    60,   138,   180,   105,   236,
     237,   547,   239,    62,   240,    63,    64,   241,    65,    66,
      67,    68,    69,   242,    70,    71,    72,    73,    74,   168,
     169,    75,   143,   144,   457,   341,   323,   451,   452,   243,
     244,   374,    76,   245,   570,   595,   246,   247,    77,   157,
      78,   162,    79,   589,    80,    81,    82,   559,   257,   403,
     404,   248,    83,    84,    85,    86,    87,    88,    89,    90,
     249,    91,    92,   350,   250,   389,   390,   391,   392,   393,
     394,   251,   252,    93,    94,    95,    96,   265,   269,   266,
     267,   253,   131,   194,   183,   133,   184,   134,   147,   116,
     278,   283,   360,   366,   186,   368,   150,   176,   119,   332,
     333,    98,   135,   100,   117,   163,   500,   495,   542,   543,
     158,   461,   155,   156,   200,   353,   195,   548,   172,   489,
     509,   491,   597,   546
};

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
#define YYPACT_NINF -475
static const yytype_int16 yypact[] =
{
     652,    -6,     7,   191,   -13,   -85,  -475,  1528,   171,   141,
     191,   -35,  -475,   -69,   -72,   -52,  -475,   177,   177,   -19,
     -36,   197,   -54,   191,  -475,  -475,    42,   191,  -475,  -475,
    -475,    51,    13,   -69,  -475,  1528,   191,   191,   -54,  -475,
     191,   191,  -475,   197,  1528,  1528,  1528,    62,   191,   -28,
      51,    39,    73,    87,   824,  -475,   110,   108,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  1476,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,    95,  -475,   -27,    36,  -475,
      40,  -475,  -475,    44,   195,  -475,   149,   191,   160,  -475,
     165,   175,   181,  -475,  -475,    91,   187,  -475,  -475,  1528,
    -475,  1528,  1528,  1528,   189,   190,  -475,   192,   196,  -475,
    -475,  -475,   250,  1321,   350,  -475,   135,   208,  -475,  -475,
    -475,  -475,   101,   256,  -475,   213,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,   274,  -475,  -475,   282,  -475,    98,
    1528,   285,   202,  -475,  -475,   288,   292,   123,   304,  -475,
     213,  -475,  -475,  -475,  1528,  -475,   202,  -475,   206,   309,
    -475,  -475,  -475,  -475,  -475,   350,  -475,  -475,  -475,  -475,
    -475,  -475,   304,  -475,  -475,   311,  -475,   -34,  -475,   322,
    -475,  1528,  1528,  1528,   696,  -475,  1528,  1528,   191,  1528,
    -475,  -475,   -43,   177,  -475,  -475,   -69,   -69,  -475,  -475,
     -18,   -43,   177,  -475,  1528,  -475,   207,  -475,   212,   941,
     191,    62,  1528,  1348,  1528,   130,   211,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,   191,    16,  -475,  1528,
     202,  -475,  -475,  -475,  -475,  1528,  -475,  -475,  -475,   191,
    -475,  -475,   215,  1528,    69,  1528,  1528,  1528,  -475,   191,
     191,  1528,   696,  -475,   311,  1099,   503,  -475,  -475,  1528,
    1528,  1528,   191,  1528,  1528,  1528,  1528,  1528,  1528,  1528,
    1528,  1528,  1528,  1528,  1528,  1528,  1528,  1528,  1528,  1528,
    1528,  1528,   191,   191,   191,   191,   191,   191,   191,  -475,
     216,  1528,  1528,   -31,   141,  -475,   177,   177,   177,  -475,
     209,  -475,   327,  -475,  -475,  -475,   217,   219,  1528,   -31,
     197,  -475,  -475,   330,   327,  -475,   222,  1528,  -475,  -475,
    -475,   -28,   311,    27,    38,    43,    45,  1528,  1528,   204,
     246,    49,    52,   271,   311,   240,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  1528,    32,   291,   240,    34,   291,
     242,  -475,  -475,  -475,  -475,   191,  -475,  -475,  -475,  -475,
     346,  -475,   347,  -475,  1528,  -475,  -475,   339,  -475,  -475,
     351,  -475,  -475,  1528,  -475,    16,  -475,  -475,  -475,  -475,
     499,  -475,    56,  1136,  1173,    89,   187,   281,   204,  -475,
    1062,    58,  1210,    96,  -475,   210,   210,   281,   281,   210,
      46,    46,    46,    46,    46,     3,   281,    46,   210,   210,
       3,   281,   281,    91,    91,    91,  -475,    91,    91,    91,
    -475,    60,  -475,   205,  -475,  -475,  -475,  1528,  -475,  -475,
    -475,   300,   282,    61,  -475,  1528,   202,  -475,  -475,  -475,
    1528,  -475,   191,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,   356,  1528,  1528,  -475,  -475,   187,  -475,  -475,
    -475,  -475,  -475,  1528,   119,   359,   941,   323,   191,   325,
    -475,   359,  1528,  -475,  1439,   484,  -475,  -475,  -475,   941,
    1528,  -475,  1528,  1528,  -475,  -475,  -475,  -475,  1528,  -475,
    -475,  -475,  -475,  1528,  -475,  1528,  1528,  -475,  -475,   358,
    -475,  -475,   363,  -475,  -475,  -475,  -475,    23,   177,   177,
     247,   177,    64,  -475,  -475,  -475,    34,  -475,  -475,   191,
    -475,   191,    34,  -475,  -475,  1528,  -475,   191,  -475,    16,
    -475,  1247,  1284,  -475,  -475,  -475,  -475,    24,  -475,  -475,
    1528,  -475,  -475,  -475,  -475,   119,  -475,  -475,  -475,  -475,
    -475,  1528,  -475,  -475,  -475,  -475,  1528,  -475,  -475,  -475,
     273,  -475,  -475,   293,  1528,   339,  -475,  -475,  -475,   941,
    -475
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -475,  -475,  -475,   150,  -475,  -475,    75,  -475,  -475,  -475,
    -475,    12,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,   344,
      48,  -475,  -475,    65,    53,  -475,    80,  -475,  -141,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,    63,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,   131,  -392,
    -166,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,  -475,
    -475,  -475,  -475,  -475,  -475,  -475,  -475,  -110,  -475,   -98,
    -268,  -475,  -475,  -475,  -475,  -475,   148,  -475,  -475,   -92,
    -475,  -475,     2,   -20,    11,   146,   147,    84,  -475,   129,
    -475,   -48,  -475,  -475,   366,  -475,   -23,  -475,  -475,   237,
     -51,  -153,     0,  -151,     1,   167,  -474,    35,  -475,  -158,
    -313,   -14,    -2,    94,    70,  -183,   -68,  -473,   387,  -475,
    -169,    55,  -475,   -73
};

/* YYTABLE[YYPACT[STATE-NUM]].  What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule which
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
#define YYTABLE_NINF -119
static const yytype_int16 yytable[] =
{
      99,   101,    97,   154,   159,   205,   166,   145,   270,   334,
     181,   335,    61,   512,   460,   182,   -91,   152,   132,   170,
     355,   361,   103,   334,   182,   335,   296,   297,   178,   585,
    -118,   401,   160,   136,   136,   348,   558,   102,   118,   261,
     372,   170,   476,   261,   262,   263,   455,   261,   268,   568,
     349,   284,   120,   347,    99,   101,    97,   196,   476,   367,
     347,   497,   258,   149,   476,   151,   238,   347,   375,   296,
     297,   347,   577,   347,   305,   523,   476,   264,   580,   575,
      51,   264,   456,   171,   498,   264,   148,   115,   310,    51,
      52,   -91,   115,   174,   115,   165,   140,   141,   153,   137,
     137,   164,   160,   373,   199,  -118,   202,   115,   197,   -91,
     254,   115,   328,   586,   587,   304,   311,   305,   161,   185,
     115,   115,   402,  -118,   115,   115,   600,   477,   185,   185,
     309,   310,   115,   352,   354,   356,   362,   569,   478,   364,
     203,   499,   104,   479,   398,   480,   463,   588,   179,   486,
     114,   255,   487,   280,   204,   139,   514,   146,   520,   311,
     524,   528,    99,   101,   576,   329,   185,   581,   321,   411,
     173,   330,   538,   280,   175,   280,    99,   101,   322,   271,
     280,   544,   281,   187,   188,   343,   363,   190,   191,   517,
     321,   274,   539,   370,   371,   198,   522,   202,   177,   369,
     338,   260,   281,   185,   281,   286,   540,   412,   376,   281,
     272,   541,    99,   483,   525,   359,   273,   201,   484,   526,
     365,    99,   421,   464,   465,   325,   106,   275,   574,    99,
     101,    97,   276,   296,   297,   377,   555,   557,   107,   258,
     136,   380,   277,   381,   395,   397,   106,   339,   279,   259,
     342,   140,   141,   153,   282,   299,   289,   290,   107,   291,
      99,   101,   544,   292,   300,   293,   301,   285,   287,   288,
     319,   324,   302,   140,   141,   142,   407,   320,   303,   304,
     321,   305,   108,   493,   306,   185,   185,   185,   185,   326,
     185,   185,   115,   418,   309,   310,   109,   327,   110,   331,
     111,   112,   108,   336,   424,    53,   137,   337,   113,   140,
     141,   153,   154,   334,   115,   335,   109,   185,   110,   340,
     111,   112,   145,   311,   346,    53,   347,   474,   113,   140,
     141,   167,   453,   454,    51,    52,    53,   351,   170,   378,
     115,   345,   466,   185,   379,   472,   485,    55,   488,   469,
     409,   450,   490,   115,   467,   139,   468,   473,   494,   185,
     502,   504,   505,   415,   508,   510,   310,   329,   481,   482,
     533,   545,   566,   549,   185,   551,   423,   188,   567,   573,
     396,   594,   563,   511,   596,   492,   399,   192,   471,   458,
     405,   462,   470,   582,   554,   312,   443,   444,   445,   446,
     447,   448,   449,   400,   313,   506,   314,   556,   406,   416,
     193,   315,   316,   344,   501,   530,   408,   591,   317,   410,
     459,   475,   413,   414,   318,   189,   599,   417,   552,     0,
       0,   185,   496,     0,   280,   420,     0,   422,     0,   536,
     425,   426,   427,   428,   429,   430,   431,   432,   433,   434,
     435,   436,   437,   438,   439,   440,   441,   442,     0,     0,
       0,     0,     0,   281,     0,     0,    99,   101,   527,   115,
       0,     0,     0,     0,     0,     0,   529,     0,   185,     0,
       0,   531,     0,     0,     0,     0,     0,   185,     0,     0,
       0,     0,   511,     0,   534,   535,    99,   101,    97,     0,
       0,     0,   294,   295,   537,     0,     0,     0,     0,    99,
     101,    97,     0,   553,   513,   395,     0,     0,     0,     0,
       0,   560,   296,   297,   571,   572,     0,     0,     0,   382,
       0,     0,   503,     0,   453,     0,   564,   565,   383,   106,
     384,   507,     0,   298,   299,   385,   386,     0,   312,     0,
       0,   107,   387,   300,     0,   301,   115,   313,   388,   314,
       0,   302,     0,     0,   315,   316,   506,   303,   304,     0,
     305,   317,     0,   306,     0,     0,     0,   318,   307,   308,
       0,   590,   115,   309,   310,     0,     0,   280,     0,   115,
       0,     0,   592,     0,     0,   108,   185,   593,     0,    99,
     101,    97,     0,   411,     0,   598,     0,     0,     0,   109,
       0,   110,   311,   111,   112,     0,   281,     0,    53,   532,
       0,   113,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   115,     0,   115,     0,     0,     0,     0,
       0,   115,     0,     0,     0,   550,     0,     0,     0,     0,
       0,     0,   396,     1,     0,     0,     0,     0,     2,   561,
       0,     0,     0,     3,   562,     4,     0,     0,     5,     6,
       7,     0,     8,     9,    10,     0,     0,     0,     0,     0,
      11,     0,     0,     0,     0,     0,     0,     0,     0,    12,
       0,     0,     0,    13,    14,    -9,   578,     0,   579,    15,
      16,    17,     0,     0,   507,   357,     0,     0,     0,     0,
     358,    18,    19,     0,     0,    20,    21,    22,     0,     0,
       0,     0,    23,     0,     0,     0,     0,    24,    25,     0,
      26,     0,     0,    27,     0,    28,     0,     0,    29,     0,
      30,     0,    31,     0,     0,    32,     0,    33,    34,    35,
      36,   106,     0,    37,    38,    39,    40,    41,    42,    43,
       0,    44,    45,   121,     0,   122,     0,    46,    47,    48,
       0,    49,     0,     0,     0,    50,     0,     0,     0,     0,
     123,     0,     0,     0,    51,    52,    53,    54,    55,     0,
       0,     0,     0,     0,     0,   124,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   125,   108,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     126,   109,   127,   110,   128,   111,   112,   129,    51,    52,
      53,   130,     0,   113,   206,     3,     0,     4,     0,     0,
       0,     0,     7,   207,   208,     9,    10,     0,     0,     0,
       0,     0,     0,   209,   210,   211,   212,   213,   214,   215,
     216,    12,   217,   218,   219,     0,     0,     0,     0,     0,
       0,    15,   220,    17,     0,     0,   221,   222,     0,     0,
       0,   223,   224,    18,    19,     0,     0,     0,    21,     0,
     225,     0,     0,     0,    23,     0,   226,     0,     0,     0,
      25,     0,    26,     0,     0,    27,   227,    28,     0,     0,
      29,   228,     0,     0,    31,     0,     0,     0,   229,    33,
      34,    35,    36,     0,     0,   230,     0,     0,    40,    41,
      42,    43,     0,    44,    45,     0,     0,     0,     0,    46,
     231,    48,   232,    49,     0,   233,   234,    50,     0,     0,
       0,     0,     3,     0,     4,     0,   235,    52,    53,     7,
       0,   208,     9,    10,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    12,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    15,    16,
      17,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      18,    19,     0,     0,     0,    21,     0,     0,     0,     0,
       0,    23,     0,     0,     0,     0,     0,    25,     0,    26,
       0,     0,    27,     0,    28,     0,     0,    29,     0,     0,
       0,    31,     0,     0,     0,     0,    33,    34,    35,    36,
       0,     0,   230,     0,     0,    40,    41,    42,    43,     0,
      44,    45,     0,     0,     0,     0,    46,    47,    48,     0,
      49,     0,     0,     0,    50,   294,   295,     0,     0,     0,
       0,     0,     0,    51,    52,    53,     0,   518,     0,     0,
       0,     0,     0,     0,     0,   296,   297,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   294,   295,     0,     0,   298,   299,     0,     0,
       0,     0,     0,     0,     0,     0,   300,     0,   301,     0,
       0,     0,   296,   297,   302,     0,     0,     0,     0,     0,
     303,   304,     0,   305,     0,     0,   306,     0,     0,   294,
     295,   307,   308,   298,   299,     0,   309,   310,     0,     0,
       0,     0,     0,   300,     0,   301,     0,     0,     0,   296,
     297,   302,   519,     0,     0,     0,     0,   303,   304,     0,
     305,     0,     0,   306,     0,   311,   294,   295,   307,   308,
     298,   299,     0,   309,   310,     0,     0,     0,     0,     0,
     300,     0,   301,     0,     0,     0,   296,   297,   302,   419,
       0,     0,     0,     0,   303,   304,     0,   305,     0,     0,
     306,     0,   311,   294,   295,   307,   308,   298,   299,     0,
     309,   310,     0,     0,     0,     0,     0,   300,     0,   301,
       0,     0,     0,   296,   297,   302,   515,     0,     0,     0,
       0,   303,   304,     0,   305,     0,     0,   306,     0,   311,
     294,   295,   307,   308,   298,   299,     0,   309,   310,     0,
       0,     0,     0,     0,   300,     0,   301,     0,     0,     0,
     296,   297,   302,   516,     0,     0,     0,     0,   303,   304,
       0,   305,     0,     0,   306,     0,   311,   294,   295,   307,
     308,   298,   299,     0,   309,   310,     0,     0,     0,     0,
       0,   300,     0,   301,     0,     0,     0,   296,   297,   302,
     521,     0,     0,     0,     0,   303,   304,     0,   305,     0,
       0,   306,     0,   311,   294,   295,   307,   308,   298,   299,
       0,   309,   310,     0,     0,     0,     0,     0,   300,     0,
     301,     0,     0,     0,   296,   297,   302,   583,     0,     0,
       0,     0,   303,   304,     0,   305,     0,     0,   306,     0,
     311,     0,     0,   307,   308,   298,   299,     0,   309,   310,
       0,     0,     0,     0,     0,   300,     0,   301,     0,     0,
       0,     0,     0,   302,   584,     0,     0,     0,     0,   303,
     304,     0,   305,   382,     0,   306,     0,   311,     0,     0,
     307,   308,   383,   106,   384,   309,   310,     0,     0,   385,
     386,     0,     0,     0,     0,   121,   387,   122,     0,     0,
       0,     0,   388,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   123,     0,   311,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   124,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   125,   108,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   126,   109,   127,   110,   128,   111,   112,   129,
      51,    52,    53,   130,   382,   113,     0,     0,     0,     0,
       0,     0,     0,   383,   106,   384,     0,     0,     0,     0,
       0,   386,     0,     0,     0,     0,   121,   387,   122,     0,
       0,     0,     0,   388,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   123,     0,     0,     0,   160,     0,     0,
       0,   106,     0,     0,     0,     0,     0,     0,   124,     0,
       0,     0,     0,   121,     0,   122,     0,     0,     0,   125,
     108,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     123,     0,     0,   126,   109,   127,   110,   128,   111,   112,
     129,    51,    52,    53,   130,   124,   113,     0,     0,     0,
       0,     0,     0,   106,     0,     0,   125,   108,     0,     0,
       0,     0,     0,     0,     0,   121,   256,   122,     0,     0,
     126,   109,   127,   110,   128,   111,   112,   129,    51,    52,
      53,   130,   123,   113,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   124,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   125,   108,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   126,   109,   127,   110,   128,   111,   112,   129,
      51,    52,    53,   130,     0,   113
};

#define yypact_value_is_default(Yystate) \
  (!!((Yystate) == (-475)))

#define yytable_value_is_error(Yytable_value) \
  YYID (0)

static const yytype_int16 yycheck[] =
{
       0,     0,     0,    17,    18,    53,    20,     9,   100,   162,
      33,   162,     0,   405,   327,    35,    43,    15,     7,    21,
     203,   204,    15,   176,    44,   176,    23,    24,    15,     5,
      43,    15,    51,    69,    69,    69,   509,    43,    51,     7,
      58,    43,    15,     7,     8,     9,    77,     7,     8,    26,
      84,   119,   137,    15,    54,    54,    54,    46,    15,   212,
      15,    27,    82,   132,    15,   137,    54,    15,   221,    23,
      24,    15,   546,    15,    71,    15,    15,    45,   552,    15,
     132,    45,   113,   137,    50,    45,    11,     3,    85,   132,
     133,   118,     8,    51,    10,    20,   132,   133,   134,   135,
     135,   137,    51,   121,   132,   118,    67,    23,    46,   136,
       0,    27,    14,    89,    90,    69,   113,    71,   137,    35,
      36,    37,   106,   136,    40,    41,   599,   100,    44,    45,
      84,    85,    48,   201,   202,   203,   204,   114,   100,   207,
      67,   107,   135,   100,    14,   100,   329,   123,   135,   100,
       3,    43,   100,    84,    67,     8,   100,    10,   100,   113,
     100,   100,   162,   162,   100,    67,    82,   559,    67,   100,
      23,   160,    53,    84,    27,    84,   176,   176,    77,   135,
      84,   494,   113,    36,    37,   174,   206,    40,    41,   100,
      67,   107,    73,   216,   217,    48,   100,    67,    31,   213,
      77,   106,   113,   119,   113,   121,    87,   275,   222,   113,
      15,    92,   212,     9,     9,   204,    67,    50,    14,    14,
     209,   221,   290,    14,    15,   145,    55,    67,   541,   229,
     229,   229,    67,    23,    24,   224,   504,   505,    67,   259,
      69,   229,    67,   232,   233,   234,    55,   167,    67,    82,
     170,   132,   133,   134,    67,    45,    67,    67,    67,    67,
     260,   260,   575,    67,    54,    15,    56,   121,   122,   123,
     135,    15,    62,   132,   133,   134,   265,    69,    68,    69,
      67,    71,   111,   375,    74,   201,   202,   203,   204,    15,
     206,   207,   208,   282,    84,    85,   125,    15,   127,    14,
     129,   130,   111,    15,   293,   134,   135,    15,   137,   132,
     133,   134,   326,   466,   230,   466,   125,   233,   127,    15,
     129,   130,   324,   113,    15,   134,    15,   347,   137,   132,
     133,   134,   321,   322,   132,   133,   134,    15,   340,   132,
     256,   135,    15,   259,   132,    15,   100,   136,    77,   338,
     135,   135,   112,   269,   137,   208,   137,   135,    67,   275,
     118,    15,    15,   279,    25,    14,    85,    67,   357,   358,
      14,    12,    14,    50,   290,    50,   292,   230,    15,   132,
     233,   108,   523,   403,    91,   374,   236,    43,   340,   324,
     259,   328,   339,   559,   504,    45,   312,   313,   314,   315,
     316,   317,   318,   256,    54,   394,    56,   505,   260,   280,
      44,    61,    62,   176,   379,   466,   269,   575,    68,   273,
     326,   351,   276,   277,    74,    38,   595,   281,   501,    -1,
      -1,   347,   377,    -1,    84,   289,    -1,   291,    -1,   487,
     294,   295,   296,   297,   298,   299,   300,   301,   302,   303,
     304,   305,   306,   307,   308,   309,   310,   311,    -1,    -1,
      -1,    -1,    -1,   113,    -1,    -1,   466,   466,   457,   385,
      -1,    -1,    -1,    -1,    -1,    -1,   465,    -1,   394,    -1,
      -1,   470,    -1,    -1,    -1,    -1,    -1,   403,    -1,    -1,
      -1,    -1,   512,    -1,   483,   484,   496,   496,   496,    -1,
      -1,    -1,     3,     4,   493,    -1,    -1,    -1,    -1,   509,
     509,   509,    -1,   502,    15,   504,    -1,    -1,    -1,    -1,
      -1,   510,    23,    24,   538,   539,    -1,    -1,    -1,    45,
      -1,    -1,   385,    -1,   523,    -1,   525,   526,    54,    55,
      56,   394,    -1,    44,    45,    61,    62,    -1,    45,    -1,
      -1,    67,    68,    54,    -1,    56,   472,    54,    74,    56,
      -1,    62,    -1,    -1,    61,    62,   555,    68,    69,    -1,
      71,    68,    -1,    74,    -1,    -1,    -1,    74,    79,    80,
      -1,   570,   498,    84,    85,    -1,    -1,    84,    -1,   505,
      -1,    -1,   581,    -1,    -1,   111,   512,   586,    -1,   599,
     599,   599,    -1,   100,    -1,   594,    -1,    -1,    -1,   125,
      -1,   127,   113,   129,   130,    -1,   113,    -1,   134,   472,
      -1,   137,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   549,    -1,   551,    -1,    -1,    -1,    -1,
      -1,   557,    -1,    -1,    -1,   498,    -1,    -1,    -1,    -1,
      -1,    -1,   505,     1,    -1,    -1,    -1,    -1,     6,   513,
      -1,    -1,    -1,    11,   518,    13,    -1,    -1,    16,    17,
      18,    -1,    20,    21,    22,    -1,    -1,    -1,    -1,    -1,
      28,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    37,
      -1,    -1,    -1,    41,    42,    43,   549,    -1,   551,    47,
      48,    49,    -1,    -1,   557,     9,    -1,    -1,    -1,    -1,
      14,    59,    60,    -1,    -1,    63,    64,    65,    -1,    -1,
      -1,    -1,    70,    -1,    -1,    -1,    -1,    75,    76,    -1,
      78,    -1,    -1,    81,    -1,    83,    -1,    -1,    86,    -1,
      88,    -1,    90,    -1,    -1,    93,    -1,    95,    96,    97,
      98,    55,    -1,   101,   102,   103,   104,   105,   106,   107,
      -1,   109,   110,    67,    -1,    69,    -1,   115,   116,   117,
      -1,   119,    -1,    -1,    -1,   123,    -1,    -1,    -1,    -1,
      84,    -1,    -1,    -1,   132,   133,   134,   135,   136,    -1,
      -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   110,   111,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     124,   125,   126,   127,   128,   129,   130,   131,   132,   133,
     134,   135,    -1,   137,    10,    11,    -1,    13,    -1,    -1,
      -1,    -1,    18,    19,    20,    21,    22,    -1,    -1,    -1,
      -1,    -1,    -1,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    -1,    -1,    -1,    -1,    -1,
      -1,    47,    48,    49,    -1,    -1,    52,    53,    -1,    -1,
      -1,    57,    58,    59,    60,    -1,    -1,    -1,    64,    -1,
      66,    -1,    -1,    -1,    70,    -1,    72,    -1,    -1,    -1,
      76,    -1,    78,    -1,    -1,    81,    82,    83,    -1,    -1,
      86,    87,    -1,    -1,    90,    -1,    -1,    -1,    94,    95,
      96,    97,    98,    -1,    -1,   101,    -1,    -1,   104,   105,
     106,   107,    -1,   109,   110,    -1,    -1,    -1,    -1,   115,
     116,   117,   118,   119,    -1,   121,   122,   123,    -1,    -1,
      -1,    -1,    11,    -1,    13,    -1,   132,   133,   134,    18,
      -1,    20,    21,    22,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    37,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    47,    48,
      49,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      59,    60,    -1,    -1,    -1,    64,    -1,    -1,    -1,    -1,
      -1,    70,    -1,    -1,    -1,    -1,    -1,    76,    -1,    78,
      -1,    -1,    81,    -1,    83,    -1,    -1,    86,    -1,    -1,
      -1,    90,    -1,    -1,    -1,    -1,    95,    96,    97,    98,
      -1,    -1,   101,    -1,    -1,   104,   105,   106,   107,    -1,
     109,   110,    -1,    -1,    -1,    -1,   115,   116,   117,    -1,
     119,    -1,    -1,    -1,   123,     3,     4,    -1,    -1,    -1,
      -1,    -1,    -1,   132,   133,   134,    -1,    15,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    23,    24,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,     3,     4,    -1,    -1,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    56,    -1,
      -1,    -1,    23,    24,    62,    -1,    -1,    -1,    -1,    -1,
      68,    69,    -1,    71,    -1,    -1,    74,    -1,    -1,     3,
       4,    79,    80,    44,    45,    -1,    84,    85,    -1,    -1,
      -1,    -1,    -1,    54,    -1,    56,    -1,    -1,    -1,    23,
      24,    62,   100,    -1,    -1,    -1,    -1,    68,    69,    -1,
      71,    -1,    -1,    74,    -1,   113,     3,     4,    79,    80,
      44,    45,    -1,    84,    85,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    56,    -1,    -1,    -1,    23,    24,    62,   100,
      -1,    -1,    -1,    -1,    68,    69,    -1,    71,    -1,    -1,
      74,    -1,   113,     3,     4,    79,    80,    44,    45,    -1,
      84,    85,    -1,    -1,    -1,    -1,    -1,    54,    -1,    56,
      -1,    -1,    -1,    23,    24,    62,   100,    -1,    -1,    -1,
      -1,    68,    69,    -1,    71,    -1,    -1,    74,    -1,   113,
       3,     4,    79,    80,    44,    45,    -1,    84,    85,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    56,    -1,    -1,    -1,
      23,    24,    62,   100,    -1,    -1,    -1,    -1,    68,    69,
      -1,    71,    -1,    -1,    74,    -1,   113,     3,     4,    79,
      80,    44,    45,    -1,    84,    85,    -1,    -1,    -1,    -1,
      -1,    54,    -1,    56,    -1,    -1,    -1,    23,    24,    62,
     100,    -1,    -1,    -1,    -1,    68,    69,    -1,    71,    -1,
      -1,    74,    -1,   113,     3,     4,    79,    80,    44,    45,
      -1,    84,    85,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      56,    -1,    -1,    -1,    23,    24,    62,   100,    -1,    -1,
      -1,    -1,    68,    69,    -1,    71,    -1,    -1,    74,    -1,
     113,    -1,    -1,    79,    80,    44,    45,    -1,    84,    85,
      -1,    -1,    -1,    -1,    -1,    54,    -1,    56,    -1,    -1,
      -1,    -1,    -1,    62,   100,    -1,    -1,    -1,    -1,    68,
      69,    -1,    71,    45,    -1,    74,    -1,   113,    -1,    -1,
      79,    80,    54,    55,    56,    84,    85,    -1,    -1,    61,
      62,    -1,    -1,    -1,    -1,    67,    68,    69,    -1,    -1,
      -1,    -1,    74,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    84,    -1,   113,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   124,   125,   126,   127,   128,   129,   130,   131,
     132,   133,   134,   135,    45,   137,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    54,    55,    56,    -1,    -1,    -1,    -1,
      -1,    62,    -1,    -1,    -1,    -1,    67,    68,    69,    -1,
      -1,    -1,    -1,    74,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    84,    -1,    -1,    -1,    51,    -1,    -1,
      -1,    55,    -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,
      -1,    -1,    -1,    67,    -1,    69,    -1,    -1,    -1,   110,
     111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      84,    -1,    -1,   124,   125,   126,   127,   128,   129,   130,
     131,   132,   133,   134,   135,    99,   137,    -1,    -1,    -1,
      -1,    -1,    -1,    55,    -1,    -1,   110,   111,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    67,   120,    69,    -1,    -1,
     124,   125,   126,   127,   128,   129,   130,   131,   132,   133,
     134,   135,    84,   137,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   124,   125,   126,   127,   128,   129,   130,   131,
     132,   133,   134,   135,    -1,   137
};

/* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
   symbol of state STATE-NUM.  */
static const yytype_uint16 yystos[] =
{
       0,     1,     6,    11,    13,    16,    17,    18,    20,    21,
      22,    28,    37,    41,    42,    47,    48,    49,    59,    60,
      63,    64,    65,    70,    75,    76,    78,    81,    83,    86,
      88,    90,    93,    95,    96,    97,    98,   101,   102,   103,
     104,   105,   106,   107,   109,   110,   115,   116,   117,   119,
     123,   132,   133,   134,   135,   136,   140,   141,   142,   143,
     144,   150,   152,   154,   155,   157,   158,   159,   160,   161,
     163,   164,   165,   166,   167,   170,   181,   187,   189,   191,
     193,   194,   195,   201,   202,   203,   204,   205,   206,   207,
     208,   210,   211,   222,   223,   224,   225,   231,   250,   251,
     252,   253,    43,    15,   135,   147,    55,    67,   111,   125,
     127,   129,   130,   137,   235,   236,   238,   253,    51,   247,
     137,    67,    69,    84,    99,   110,   124,   126,   128,   131,
     135,   231,   233,   234,   236,   251,    69,   135,   145,   235,
     132,   133,   134,   171,   172,   261,   235,   237,   145,   132,
     245,   137,   231,   134,   260,   261,   262,   188,   259,   260,
      51,   137,   190,   254,   137,   145,   260,   134,   168,   169,
     261,   137,   267,   235,    51,   235,   246,   254,    15,   135,
     146,   245,   232,   233,   235,   236,   243,   235,   235,   267,
     235,   235,   168,   243,   232,   265,   233,    46,   235,   132,
     263,   254,    67,    67,    67,   240,    10,    19,    20,    29,
      30,    31,    32,    33,    34,    35,    36,    38,    39,    40,
      48,    52,    53,    57,    58,    66,    72,    82,    87,    94,
     101,   116,   118,   121,   122,   132,   148,   149,   150,   151,
     153,   156,   162,   178,   179,   182,   185,   186,   200,   209,
     213,   220,   221,   230,     0,    43,   120,   197,   232,   254,
     106,     7,     8,     9,    45,   226,   228,   229,     8,   227,
     228,   135,    15,    67,   236,    67,    67,    67,   239,    67,
      84,   113,    67,   240,   265,   234,   236,   234,   234,    67,
      67,    67,    67,    15,     3,     4,    23,    24,    44,    45,
      54,    56,    62,    68,    69,    71,    74,    79,    80,    84,
      85,   113,    45,    54,    56,    61,    62,    68,    74,   135,
      69,    67,    77,   175,    15,   175,    15,    15,    14,    67,
     233,    14,   248,   249,   250,   252,    15,    15,    77,   175,
      15,   174,   175,   233,   248,   135,    15,    15,    69,    84,
     212,    15,   265,   264,   265,   264,   265,     9,    14,   233,
     241,   264,   265,   232,   265,   233,   242,   250,   244,   260,
     245,   245,    58,   121,   180,   250,   260,   233,   132,   132,
     150,   233,    45,    54,    56,    61,    62,    68,    74,   214,
     215,   216,   217,   218,   219,   233,   235,   233,    14,   142,
     235,    15,   106,   198,   199,   197,   225,   233,   235,   135,
     234,   100,   265,   234,   234,   236,   238,   234,   233,   100,
     234,   265,   234,   236,   233,   234,   234,   234,   234,   234,
     234,   234,   234,   234,   234,   234,   234,   234,   234,   234,
     234,   234,   234,   236,   236,   236,   236,   236,   236,   236,
     135,   176,   177,   233,   233,    77,   113,   173,   172,   262,
     259,   260,   188,   264,    14,    15,    15,   137,   137,   233,
     173,   169,    15,   135,   232,   263,    15,   100,   100,   100,
     100,   233,   233,     9,    14,   100,   100,   100,    77,   268,
     112,   270,   233,   228,    67,   256,   270,    27,    50,   107,
     255,   256,   118,   235,    15,    15,   233,   235,    25,   269,
      14,   232,   198,    15,   100,   100,   100,   100,    15,   100,
     100,   100,   100,    15,   100,     9,    14,   233,   100,   233,
     249,   233,   235,    14,   233,   233,   240,   233,    53,    73,
      87,    92,   257,   258,   259,    12,   272,   150,   266,    50,
     235,    50,   272,   233,   216,   219,   218,   219,   266,   196,
     233,   234,   234,   177,   233,   233,    14,    15,    26,   114,
     183,   260,   260,   132,   259,    15,   100,   255,   235,   235,
     255,   198,   199,   100,   100,     5,    89,    90,   123,   192,
     233,   258,   233,   233,   108,   184,    91,   271,   233,   269,
     266
};

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		(-2)
#define YYEOF		0

#define YYACCEPT	goto yyacceptlab
#define YYABORT		goto yyabortlab
#define YYERROR		goto yyerrorlab


/* Like YYERROR except do call yyerror.  This remains here temporarily
   to ease the transition to the new meaning of YYERROR, for GCC.
   Once GCC version 2 has supplanted version 1, this can go.  However,
   YYFAIL appears to be in use.  Nevertheless, it is formally deprecated
   in Bison 2.4.2's NEWS entry, where a plan to phase it out is
   discussed.  */

#define YYFAIL		goto yyerrlab
#if defined YYFAIL
  /* This is here to suppress warnings from the GCC cpp's
     -Wunused-macros.  Normally we don't worry about that warning, but
     some users do, and we want to make it easy for users to remove
     YYFAIL uses, which will produce warnings from Bison 2.5.  */
#endif

#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                  \
do                                                              \
  if (yychar == YYEMPTY)                                        \
    {                                                           \
      yychar = (Token);                                         \
      yylval = (Value);                                         \
      YYPOPSTACK (yylen);                                       \
      yystate = *yyssp;                                         \
      goto yybackup;                                            \
    }                                                           \
  else                                                          \
    {                                                           \
      yyerror (YY_("syntax error: cannot back up")); \
      YYERROR;							\
    }								\
while (YYID (0))

/* Error token number */
#define YYTERROR	1
#define YYERRCODE	256


/* This macro is provided for backward compatibility. */
#ifndef YY_LOCATION_PRINT
# define YY_LOCATION_PRINT(File, Loc) ((void) 0)
#endif


/* YYLEX -- calling `yylex' with the right arguments.  */
#ifdef YYLEX_PARAM
# define YYLEX yylex (YYLEX_PARAM)
#else
# define YYLEX yylex ()
#endif

/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)			\
do {						\
  if (yydebug)					\
    YYFPRINTF Args;				\
} while (YYID (0))

# define YY_SYMBOL_PRINT(Title, Type, Value, Location)			  \
do {									  \
  if (yydebug)								  \
    {									  \
      YYFPRINTF (stderr, "%s ", Title);					  \
      yy_symbol_print (stderr,						  \
		  Type, Value); \
      YYFPRINTF (stderr, "\n");						  \
    }									  \
} while (YYID (0))


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_value_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_value_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  FILE *yyo = yyoutput;
  YYUSE (yyo);
  if (!yyvaluep)
    return;
# ifdef YYPRINT
  if (yytype < YYNTOKENS)
    YYPRINT (yyoutput, yytoknum[yytype], *yyvaluep);
# else
  YYUSE (yyoutput);
# endif
  switch (yytype)
    {
      default:
        break;
    }
}


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  if (yytype < YYNTOKENS)
    YYFPRINTF (yyoutput, "token %s (", yytname[yytype]);
  else
    YYFPRINTF (yyoutput, "nterm %s (", yytname[yytype]);

  yy_symbol_value_print (yyoutput, yytype, yyvaluep);
  YYFPRINTF (yyoutput, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_stack_print (yytype_int16 *yybottom, yytype_int16 *yytop)
#else
static void
yy_stack_print (yybottom, yytop)
    yytype_int16 *yybottom;
    yytype_int16 *yytop;
#endif
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)				\
do {								\
  if (yydebug)							\
    yy_stack_print ((Bottom), (Top));				\
} while (YYID (0))


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_reduce_print (YYSTYPE *yyvsp, int yyrule)
#else
static void
yy_reduce_print (yyvsp, yyrule)
    YYSTYPE *yyvsp;
    int yyrule;
#endif
{
  int yynrhs = yyr2[yyrule];
  int yyi;
  unsigned long int yylno = yyrline[yyrule];
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %lu):\n",
	     yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr, yyrhs[yyprhs[yyrule] + yyi],
		       &(yyvsp[(yyi + 1) - (yynrhs)])
		       		       );
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)		\
do {					\
  if (yydebug)				\
    yy_reduce_print (yyvsp, Rule); \
} while (YYID (0))

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args)
# define YY_SYMBOL_PRINT(Title, Type, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef	YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


#if YYERROR_VERBOSE

# ifndef yystrlen
#  if defined __GLIBC__ && defined _STRING_H
#   define yystrlen strlen
#  else
/* Return the length of YYSTR.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static YYSIZE_T
yystrlen (const char *yystr)
#else
static YYSIZE_T
yystrlen (yystr)
    const char *yystr;
#endif
{
  YYSIZE_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
#  endif
# endif

# ifndef yystpcpy
#  if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#   define yystpcpy stpcpy
#  else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static char *
yystpcpy (char *yydest, const char *yysrc)
#else
static char *
yystpcpy (yydest, yysrc)
    char *yydest;
    const char *yysrc;
#endif
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
#  endif
# endif

# ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYSIZE_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYSIZE_T yyn = 0;
      char const *yyp = yystr;

      for (;;)
	switch (*++yyp)
	  {
	  case '\'':
	  case ',':
	    goto do_not_strip_quotes;

	  case '\\':
	    if (*++yyp != '\\')
	      goto do_not_strip_quotes;
	    /* Fall through.  */
	  default:
	    if (yyres)
	      yyres[yyn] = *yyp;
	    yyn++;
	    break;

	  case '"':
	    if (yyres)
	      yyres[yyn] = '\0';
	    return yyn;
	  }
    do_not_strip_quotes: ;
    }

  if (! yyres)
    return yystrlen (yystr);

  return yystpcpy (yyres, yystr) - yyres;
}
# endif

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return 1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return 2 if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYSIZE_T *yymsg_alloc, char **yymsg,
                yytype_int16 *yyssp, int yytoken)
{
  YYSIZE_T yysize0 = yytnamerr (YY_NULL, yytname[yytoken]);
  YYSIZE_T yysize = yysize0;
  enum { YYERROR_VERBOSE_ARGS_MAXIMUM = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULL;
  /* Arguments of yyformat. */
  char const *yyarg[YYERROR_VERBOSE_ARGS_MAXIMUM];
  /* Number of reported tokens (one for the "unexpected", one per
     "expected"). */
  int yycount = 0;

  /* There are many possibilities here to consider:
     - Assume YYFAIL is not used.  It's too flawed to consider.  See
       <http://lists.gnu.org/archive/html/bison-patches/2009-12/msg00024.html>
       for details.  YYERROR is fine as it does not invoke this
       function.
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yytoken != YYEMPTY)
    {
      int yyn = yypact[*yyssp];
      yyarg[yycount++] = yytname[yytoken];
      if (!yypact_value_is_default (yyn))
        {
          /* Start YYX at -YYN if negative to avoid negative indexes in
             YYCHECK.  In other words, skip the first -YYN actions for
             this state because they are default actions.  */
          int yyxbegin = yyn < 0 ? -yyn : 0;
          /* Stay within bounds of both yycheck and yytname.  */
          int yychecklim = YYLAST - yyn + 1;
          int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
          int yyx;

          for (yyx = yyxbegin; yyx < yyxend; ++yyx)
            if (yycheck[yyx + yyn] == yyx && yyx != YYTERROR
                && !yytable_value_is_error (yytable[yyx + yyn]))
              {
                if (yycount == YYERROR_VERBOSE_ARGS_MAXIMUM)
                  {
                    yycount = 1;
                    yysize = yysize0;
                    break;
                  }
                yyarg[yycount++] = yytname[yyx];
                {
                  YYSIZE_T yysize1 = yysize + yytnamerr (YY_NULL, yytname[yyx]);
                  if (! (yysize <= yysize1
                         && yysize1 <= YYSTACK_ALLOC_MAXIMUM))
                    return 2;
                  yysize = yysize1;
                }
              }
        }
    }

  switch (yycount)
    {
# define YYCASE_(N, S)                      \
      case N:                               \
        yyformat = S;                       \
      break
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
# undef YYCASE_
    }

  {
    YYSIZE_T yysize1 = yysize + yystrlen (yyformat);
    if (! (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM))
      return 2;
    yysize = yysize1;
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return 1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yyarg[yyi++]);
          yyformat += 2;
        }
      else
        {
          yyp++;
          yyformat++;
        }
  }
  return 0;
}
#endif /* YYERROR_VERBOSE */

/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yydestruct (const char *yymsg, int yytype, YYSTYPE *yyvaluep)
#else
static void
yydestruct (yymsg, yytype, yyvaluep)
    const char *yymsg;
    int yytype;
    YYSTYPE *yyvaluep;
#endif
{
  YYUSE (yyvaluep);

  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yytype, yyvaluep, yylocationp);

  switch (yytype)
    {

      default:
        break;
    }
}




/* The lookahead symbol.  */
int yychar;


#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval YY_INITIAL_VALUE(yyval_default);

/* Number of syntax errors so far.  */
int yynerrs;


/*----------.
| yyparse.  |
`----------*/

#ifdef YYPARSE_PARAM
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void *YYPARSE_PARAM)
#else
int
yyparse (YYPARSE_PARAM)
    void *YYPARSE_PARAM;
#endif
#else /* ! YYPARSE_PARAM */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void)
#else
int
yyparse ()

#endif
#endif
{
    int yystate;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus;

    /* The stacks and their tools:
       `yyss': related to states.
       `yyvs': related to semantic values.

       Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* The state stack.  */
    yytype_int16 yyssa[YYINITDEPTH];
    yytype_int16 *yyss;
    yytype_int16 *yyssp;

    /* The semantic value stack.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs;
    YYSTYPE *yyvsp;

    YYSIZE_T yystacksize;

  int yyn;
  int yyresult;
  /* Lookahead token as an internal (translated) token number.  */
  int yytoken = 0;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

#if YYERROR_VERBOSE
  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYSIZE_T yymsg_alloc = sizeof yymsgbuf;
#endif

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  yyssp = yyss = yyssa;
  yyvsp = yyvs = yyvsa;
  yystacksize = YYINITDEPTH;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yystate = 0;
  yyerrstatus = 0;
  yynerrs = 0;
  yychar = YYEMPTY; /* Cause a token to be read.  */
  goto yysetstate;

/*------------------------------------------------------------.
| yynewstate -- Push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
 yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;

 yysetstate:
  *yyssp = yystate;

  if (yyss + yystacksize - 1 <= yyssp)
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYSIZE_T yysize = yyssp - yyss + 1;

#ifdef yyoverflow
      {
	/* Give user a chance to reallocate the stack.  Use copies of
	   these so that the &'s don't force the real ones into
	   memory.  */
	YYSTYPE *yyvs1 = yyvs;
	yytype_int16 *yyss1 = yyss;

	/* Each stack pointer address is followed by the size of the
	   data in use in that stack, in bytes.  This used to be a
	   conditional around just the two extra args, but that might
	   be undefined if yyoverflow is a macro.  */
	yyoverflow (YY_("memory exhausted"),
		    &yyss1, yysize * sizeof (*yyssp),
		    &yyvs1, yysize * sizeof (*yyvsp),
		    &yystacksize);

	yyss = yyss1;
	yyvs = yyvs1;
      }
#else /* no yyoverflow */
# ifndef YYSTACK_RELOCATE
      goto yyexhaustedlab;
# else
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
	goto yyexhaustedlab;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
	yystacksize = YYMAXDEPTH;

      {
	yytype_int16 *yyss1 = yyss;
	union yyalloc *yyptr =
	  (union yyalloc *) YYSTACK_ALLOC (YYSTACK_BYTES (yystacksize));
	if (! yyptr)
	  goto yyexhaustedlab;
	YYSTACK_RELOCATE (yyss_alloc, yyss);
	YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
	if (yyss1 != yyssa)
	  YYSTACK_FREE (yyss1);
      }
# endif
#endif /* no yyoverflow */

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YYDPRINTF ((stderr, "Stack size increased to %lu\n",
		  (unsigned long int) yystacksize));

      if (yyss + yystacksize - 1 <= yyssp)
	YYABORT;
    }

  YYDPRINTF ((stderr, "Entering state %d\n", yystate));

  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;

/*-----------.
| yybackup.  |
`-----------*/
yybackup:

  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either YYEMPTY or YYEOF or a valid lookahead symbol.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token: "));
      yychar = YYLEX;
    }

  if (yychar <= YYEOF)
    {
      yychar = yytoken = YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);

  /* Discard the shifted token.  */
  yychar = YYEMPTY;

  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- Do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     `$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
        case 2:
/* Line 1792 of yacc.c  */
#line 245 "pdcpars.y"
    {
				c_line=(yyvsp[(1) - (2)].cl);
				YYACCEPT;
			}
    break;

  case 3:
/* Line 1792 of yacc.c  */
#line 250 "pdcpars.y"
    {
				p_error("Syntax error");
				yyerrok;
				c_line.cmd=0;
				YYACCEPT;
			}
    break;

  case 4:
/* Line 1792 of yacc.c  */
#line 259 "pdcpars.y"
    {
				(yyval.cl)=(yyvsp[(1) - (1)].cl);
				(yyval.cl).ld=NULL;
			}
    break;

  case 5:
/* Line 1792 of yacc.c  */
#line 264 "pdcpars.y"
    {
				(yyval.cl)=(yyvsp[(2) - (3)].cl);
				(yyval.cl).ld=GETCORE(PARSE_POOL,struct comal_line_data);
				(yyval.cl).ld->lineno=(yyvsp[(1) - (3)].num);
				(yyval.cl).ld->rem=(yyvsp[(3) - (3)].str);
				(yyval.cl).lineptr=NULL;
			}
    break;

  case 6:
/* Line 1792 of yacc.c  */
#line 272 "pdcpars.y"
    {
				(yyval.cl)=(yyvsp[(1) - (1)].cl);
				(yyval.cl).ld=NULL;
			}
    break;

  case 7:
/* Line 1792 of yacc.c  */
#line 277 "pdcpars.y"
    {
				(yyval.cl).cmd=0;
			}
    break;

  case 9:
/* Line 1792 of yacc.c  */
#line 284 "pdcpars.y"
    {
				(yyval.str)=NULL;
			}
    break;

  case 10:
/* Line 1792 of yacc.c  */
#line 291 "pdcpars.y"
    {
				(yyval.cl).cmd=quitSYM;
			}
    break;

  case 12:
/* Line 1792 of yacc.c  */
#line 296 "pdcpars.y"
    {
				(yyval.cl).cmd=saveSYM;
				(yyval.cl).lc.str=(yyvsp[(2) - (2)].str);
			}
    break;

  case 13:
/* Line 1792 of yacc.c  */
#line 301 "pdcpars.y"
    {
				(yyval.cl).cmd=loadSYM;
				(yyval.cl).lc.str=(yyvsp[(2) - (2)].str);
			}
    break;

  case 14:
/* Line 1792 of yacc.c  */
#line 306 "pdcpars.y"
    {
				(yyval.cl).cmd=enterSYM;
				(yyval.cl).lc.str=(yyvsp[(2) - (2)].str);
			}
    break;

  case 15:
/* Line 1792 of yacc.c  */
#line 311 "pdcpars.y"
    {
				(yyval.cl).cmd=envSYM;
				(yyval.cl).lc.id=(yyvsp[(2) - (2)].id);
			}
    break;

  case 16:
/* Line 1792 of yacc.c  */
#line 316 "pdcpars.y"
    {
				(yyval.cl).cmd=COMMAND(runSYM);
				(yyval.cl).lc.str=NULL;
			}
    break;

  case 17:
/* Line 1792 of yacc.c  */
#line 321 "pdcpars.y"
    {
				(yyval.cl).cmd=compileSYM;
				(yyval.cl).lc.str=(yyvsp[(2) - (2)].str);
			}
    break;

  case 18:
/* Line 1792 of yacc.c  */
#line 326 "pdcpars.y"
    {
				(yyval.cl).cmd=newSYM;
			}
    break;

  case 19:
/* Line 1792 of yacc.c  */
#line 330 "pdcpars.y"
    {
				(yyval.cl).cmd=scanSYM;
			}
    break;

  case 20:
/* Line 1792 of yacc.c  */
#line 334 "pdcpars.y"
    {
				(yyval.cl).cmd=autoSYM;
				(yyval.cl).lc.twonum=(yyvsp[(2) - (2)].twonum);
			}
    break;

  case 21:
/* Line 1792 of yacc.c  */
#line 339 "pdcpars.y"
    {
				(yyval.cl).cmd=contSYM;
			}
    break;

  case 22:
/* Line 1792 of yacc.c  */
#line 343 "pdcpars.y"
    {
				(yyval.cl).cmd=COMMAND(delSYM);
				(yyval.cl).lc.twonum=(yyvsp[(2) - (2)].twonum);
			}
    break;

  case 23:
/* Line 1792 of yacc.c  */
#line 348 "pdcpars.y"
    {
				(yyval.cl).cmd=editSYM;
				(yyval.cl).lc.twonum=(yyvsp[(2) - (2)].twonum);
			}
    break;

  case 24:
/* Line 1792 of yacc.c  */
#line 353 "pdcpars.y"
    {
				(yyval.cl).cmd=renumberSYM;
				(yyval.cl).lc.twonum=(yyvsp[(2) - (2)].twonum);
			}
    break;

  case 25:
/* Line 1792 of yacc.c  */
#line 360 "pdcpars.y"
    {
				(yyval.cl).cmd=listSYM;
				(yyval.cl).lc.listrec.str=NULL;
				(yyval.cl).lc.listrec.twonum=(yyvsp[(2) - (2)].twonum);
				(yyval.cl).lc.listrec.id=NULL;
			}
    break;

  case 26:
/* Line 1792 of yacc.c  */
#line 367 "pdcpars.y"
    {
				(yyval.cl).cmd=listSYM;
				(yyval.cl).lc.listrec.str=(yyvsp[(2) - (2)].str);
				(yyval.cl).lc.listrec.twonum.num1=0;
				(yyval.cl).lc.listrec.twonum.num2=MAXINT;
				(yyval.cl).lc.listrec.id=NULL;
			}
    break;

  case 27:
/* Line 1792 of yacc.c  */
#line 375 "pdcpars.y"
    {
				(yyval.cl).cmd=listSYM;
				(yyval.cl).lc.listrec.str=(yyvsp[(4) - (4)].str);
				(yyval.cl).lc.listrec.twonum=(yyvsp[(2) - (4)].twonum);
				(yyval.cl).lc.listrec.id=NULL;
			}
    break;

  case 28:
/* Line 1792 of yacc.c  */
#line 382 "pdcpars.y"
    {
				(yyval.cl).cmd=listSYM;
				(yyval.cl).lc.listrec.str=NULL;
				(yyval.cl).lc.listrec.id=(yyvsp[(2) - (2)].id);
			}
    break;

  case 29:
/* Line 1792 of yacc.c  */
#line 388 "pdcpars.y"
    {
				(yyval.cl).cmd=listSYM;
				(yyval.cl).lc.listrec.str=(yyvsp[(4) - (4)].str);
				(yyval.cl).lc.listrec.id=(yyvsp[(2) - (4)].id);
			}
    break;

  case 30:
/* Line 1792 of yacc.c  */
#line 396 "pdcpars.y"
    {
				(yyval.twonum).num1=0;	(yyval.twonum).num2=MAXINT;
			}
    break;

  case 31:
/* Line 1792 of yacc.c  */
#line 400 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (1)].num);	(yyval.twonum).num2=(yyvsp[(1) - (1)].num);
			}
    break;

  case 32:
/* Line 1792 of yacc.c  */
#line 404 "pdcpars.y"
    {
				(yyval.twonum).num1=0;	(yyval.twonum).num2=(yyvsp[(2) - (2)].num);
			}
    break;

  case 33:
/* Line 1792 of yacc.c  */
#line 408 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (2)].num);	(yyval.twonum).num2=MAXINT;
			}
    break;

  case 34:
/* Line 1792 of yacc.c  */
#line 412 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (3)].num);	(yyval.twonum).num2=(yyvsp[(3) - (3)].num);
			}
    break;

  case 35:
/* Line 1792 of yacc.c  */
#line 418 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (1)].num);	(yyval.twonum).num2=10;
			}
    break;

  case 36:
/* Line 1792 of yacc.c  */
#line 422 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (3)].num);	(yyval.twonum).num2=(yyvsp[(3) - (3)].num);
			}
    break;

  case 37:
/* Line 1792 of yacc.c  */
#line 426 "pdcpars.y"
    {
				(yyval.twonum).num1=10;	(yyval.twonum).num2=(yyvsp[(2) - (2)].num);
			}
    break;

  case 38:
/* Line 1792 of yacc.c  */
#line 430 "pdcpars.y"
    {
				(yyval.twonum).num1=10;	(yyval.twonum).num2=10;
			}
    break;

  case 39:
/* Line 1792 of yacc.c  */
#line 436 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (1)].num);	(yyval.twonum).num2=10;
			}
    break;

  case 40:
/* Line 1792 of yacc.c  */
#line 440 "pdcpars.y"
    {
				(yyval.twonum).num1=(yyvsp[(1) - (3)].num);	(yyval.twonum).num2=(yyvsp[(3) - (3)].num);
			}
    break;

  case 41:
/* Line 1792 of yacc.c  */
#line 444 "pdcpars.y"
    {
				(yyval.twonum).num1=prog_highest_line()+(yyvsp[(2) - (2)].num);	
				(yyval.twonum).num2=(yyvsp[(2) - (2)].num);
			}
    break;

  case 42:
/* Line 1792 of yacc.c  */
#line 449 "pdcpars.y"
    {
				(yyval.twonum).num1=prog_highest_line()+10;	
				(yyval.twonum).num2=10;
			}
    break;

  case 45:
/* Line 1792 of yacc.c  */
#line 458 "pdcpars.y"
    {
				(yyval.cl).cmd=0;
			}
    break;

  case 91:
/* Line 1792 of yacc.c  */
#line 511 "pdcpars.y"
    {
				(yyval.cl).cmd=execSYM;
				(yyval.cl).lc.exp=(yyvsp[(1) - (1)].exp);
			}
    break;

  case 94:
/* Line 1792 of yacc.c  */
#line 520 "pdcpars.y"
    {
				(yyval.cl).cmd=elseSYM;
			}
    break;

  case 95:
/* Line 1792 of yacc.c  */
#line 524 "pdcpars.y"
    {
				(yyval.cl).cmd=endcaseSYM;
			}
    break;

  case 96:
/* Line 1792 of yacc.c  */
#line 528 "pdcpars.y"
    {
				(yyval.cl).cmd=endfuncSYM;
			}
    break;

  case 97:
/* Line 1792 of yacc.c  */
#line 532 "pdcpars.y"
    {
				(yyval.cl).cmd=endifSYM;
			}
    break;

  case 98:
/* Line 1792 of yacc.c  */
#line 536 "pdcpars.y"
    {
				(yyval.cl).cmd=loopSYM;
			}
    break;

  case 99:
/* Line 1792 of yacc.c  */
#line 540 "pdcpars.y"
    {
				(yyval.cl).cmd=endloopSYM;
			}
    break;

  case 100:
/* Line 1792 of yacc.c  */
#line 544 "pdcpars.y"
    {
				(yyval.cl).cmd=endprocSYM;
			}
    break;

  case 101:
/* Line 1792 of yacc.c  */
#line 548 "pdcpars.y"
    {
				(yyval.cl).cmd=endwhileSYM;
			}
    break;

  case 102:
/* Line 1792 of yacc.c  */
#line 552 "pdcpars.y"
    {
				(yyval.cl).cmd=endforSYM;
			}
    break;

  case 103:
/* Line 1792 of yacc.c  */
#line 556 "pdcpars.y"
    {
				(yyval.cl).cmd=otherwiseSYM;
			}
    break;

  case 104:
/* Line 1792 of yacc.c  */
#line 560 "pdcpars.y"
    {
				(yyval.cl).cmd=repeatSYM;
				(yyval.cl).lc.ifwhilerec.exp=NULL;
				(yyval.cl).lc.ifwhilerec.stat=NULL;
			}
    break;

  case 105:
/* Line 1792 of yacc.c  */
#line 566 "pdcpars.y"
    {
				(yyval.cl).cmd=trapSYM;
				(yyval.cl).lc.traprec.esc=0;
			}
    break;

  case 106:
/* Line 1792 of yacc.c  */
#line 571 "pdcpars.y"
    {
				(yyval.cl).cmd=handlerSYM;
			}
    break;

  case 107:
/* Line 1792 of yacc.c  */
#line 575 "pdcpars.y"
    {
				(yyval.cl).cmd=endtrapSYM;
			}
    break;

  case 108:
/* Line 1792 of yacc.c  */
#line 579 "pdcpars.y"
    {
				(yyval.cl).cmd=endmoduleSYM;
			}
    break;

  case 109:
/* Line 1792 of yacc.c  */
#line 585 "pdcpars.y"
    {
				(yyval.cl).cmd=nullSYM;
			}
    break;

  case 110:
/* Line 1792 of yacc.c  */
#line 589 "pdcpars.y"
    {
				(yyval.cl).cmd=endSYM;
			}
    break;

  case 111:
/* Line 1792 of yacc.c  */
#line 593 "pdcpars.y"
    {
				(yyval.cl).cmd=exitSYM;
				(yyval.cl).lc.exp=NULL;
			}
    break;

  case 112:
/* Line 1792 of yacc.c  */
#line 598 "pdcpars.y"
    {
				(yyval.cl).cmd=pageSYM;
			}
    break;

  case 113:
/* Line 1792 of yacc.c  */
#line 602 "pdcpars.y"
    {
				(yyval.cl).cmd=retrySYM;
			}
    break;

  case 114:
/* Line 1792 of yacc.c  */
#line 608 "pdcpars.y"
    {
				(yyval.cl).cmd=moduleSYM;
				(yyval.cl).lc.pfrec.id=(yyvsp[(2) - (3)].id);
				(yyval.cl).lc.pfrec.closed=1;
				(yyval.cl).lc.pfrec.external=(yyvsp[(3) - (3)].extptr);
				(yyval.cl).lc.pfrec.staticenv=NULL;
			}
    break;

  case 115:
/* Line 1792 of yacc.c  */
#line 618 "pdcpars.y"
    {
				(yyval.cl).cmd=useSYM;
				(yyval.cl).lc.idroot=(yyvsp[(2) - (2)].id_root);
			}
    break;

  case 116:
/* Line 1792 of yacc.c  */
#line 625 "pdcpars.y"
    {
				(yyval.cl).cmd=exportSYM;
				(yyval.cl).lc.idroot=(yyvsp[(2) - (2)].id_root);
			}
    break;

  case 117:
/* Line 1792 of yacc.c  */
#line 632 "pdcpars.y"
    {
				(yyval.cl).cmd=caseSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (3)].exp);
			}
    break;

  case 118:
/* Line 1792 of yacc.c  */
#line 639 "pdcpars.y"
    {
				(yyval.cl).cmd=closeSYM;
				(yyval.cl).lc.exproot=NULL;
			}
    break;

  case 119:
/* Line 1792 of yacc.c  */
#line 644 "pdcpars.y"
    {
				(yyval.cl).cmd=closeSYM;
				(yyval.cl).lc.exproot=(struct exp_list *)my_reverse((yyvsp[(3) - (3)].expptr));
			}
    break;

  case 120:
/* Line 1792 of yacc.c  */
#line 651 "pdcpars.y"
    {
				(yyval.cl).cmd=cursorSYM;
				(yyval.cl).lc.twoexp.exp1=(yyvsp[(2) - (4)].exp);
				(yyval.cl).lc.twoexp.exp2=(yyvsp[(4) - (4)].exp);
			}
    break;

  case 121:
/* Line 1792 of yacc.c  */
#line 659 "pdcpars.y"
    {
				(yyval.cl).cmd=chdirSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 122:
/* Line 1792 of yacc.c  */
#line 666 "pdcpars.y"
    {
				(yyval.cl).cmd=rmdirSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 123:
/* Line 1792 of yacc.c  */
#line 673 "pdcpars.y"
    {
				(yyval.cl).cmd=mkdirSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 124:
/* Line 1792 of yacc.c  */
#line 680 "pdcpars.y"
    {
				(yyval.cl).cmd=dataSYM;
				(yyval.cl).lc.exproot=(struct exp_list *)my_reverse((yyvsp[(2) - (2)].expptr));
			}
    break;

  case 125:
/* Line 1792 of yacc.c  */
#line 687 "pdcpars.y"
    {
				(yyval.cl).cmd=delSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 126:
/* Line 1792 of yacc.c  */
#line 694 "pdcpars.y"
    {
				(yyval.cl).cmd=dirSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 127:
/* Line 1792 of yacc.c  */
#line 701 "pdcpars.y"
    {
				(yyval.cl).cmd=unitSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 128:
/* Line 1792 of yacc.c  */
#line 708 "pdcpars.y"
    {
				(yyval.cl).cmd=staticSYM;
				(yyval.cl).lc.dimroot=(struct dim_list *)my_reverse((yyvsp[(2) - (2)].dimptr));
			}
    break;

  case 129:
/* Line 1792 of yacc.c  */
#line 716 "pdcpars.y"
    {
				(yyval.cl).cmd=localSYM;
				(yyval.cl).lc.dimroot=(struct dim_list *)my_reverse((yyvsp[(2) - (2)].dimptr));
			}
    break;

  case 130:
/* Line 1792 of yacc.c  */
#line 723 "pdcpars.y"
    {
				(yyval.dimptr)=(yyvsp[(3) - (3)].dimptr);
				(yyval.dimptr)->next=(yyvsp[(1) - (3)].dimptr);
			}
    break;

  case 131:
/* Line 1792 of yacc.c  */
#line 728 "pdcpars.y"
    {
				(yyval.dimptr)=(yyvsp[(1) - (1)].dimptr);
				(yyval.dimptr)->next=NULL;
			}
    break;

  case 132:
/* Line 1792 of yacc.c  */
#line 735 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (2)].id),NULL,(yyvsp[(2) - (2)].dimensionptr));
			}
    break;

  case 133:
/* Line 1792 of yacc.c  */
#line 739 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (1)].id),NULL,NULL);
			}
    break;

  case 134:
/* Line 1792 of yacc.c  */
#line 743 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (3)].id),(yyvsp[(3) - (3)].exp),NULL);
			}
    break;

  case 135:
/* Line 1792 of yacc.c  */
#line 747 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (4)].id),(yyvsp[(4) - (4)].exp),(yyvsp[(2) - (4)].dimensionptr));
			}
    break;

  case 136:
/* Line 1792 of yacc.c  */
#line 751 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (2)].id),NULL,(yyvsp[(2) - (2)].dimensionptr));
			}
    break;

  case 137:
/* Line 1792 of yacc.c  */
#line 758 "pdcpars.y"
    {
				(yyval.cl).cmd=dimSYM;
				(yyval.cl).lc.dimroot=(struct dim_list *)my_reverse((yyvsp[(2) - (2)].dimptr));
			}
    break;

  case 138:
/* Line 1792 of yacc.c  */
#line 765 "pdcpars.y"
    {
				(yyval.dimptr)=(yyvsp[(3) - (3)].dimptr);
				(yyval.dimptr)->next=(yyvsp[(1) - (3)].dimptr);
			}
    break;

  case 139:
/* Line 1792 of yacc.c  */
#line 770 "pdcpars.y"
    {
				(yyval.dimptr)=(yyvsp[(1) - (1)].dimptr);
				(yyval.dimptr)->next=NULL;
			}
    break;

  case 140:
/* Line 1792 of yacc.c  */
#line 777 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (2)].id),NULL,(yyvsp[(2) - (2)].dimensionptr));
			}
    break;

  case 141:
/* Line 1792 of yacc.c  */
#line 781 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (3)].id),(yyvsp[(3) - (3)].exp),NULL);
			}
    break;

  case 142:
/* Line 1792 of yacc.c  */
#line 785 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (4)].id),(yyvsp[(4) - (4)].exp),(yyvsp[(2) - (4)].dimensionptr));
			}
    break;

  case 143:
/* Line 1792 of yacc.c  */
#line 789 "pdcpars.y"
    {
				(yyval.dimptr)=pars_dimlist_item((yyvsp[(1) - (2)].id),NULL,(yyvsp[(2) - (2)].dimensionptr));
			}
    break;

  case 147:
/* Line 1792 of yacc.c  */
#line 800 "pdcpars.y"
    {
				(yyval.dimensionptr)=NULL;
			}
    break;

  case 148:
/* Line 1792 of yacc.c  */
#line 806 "pdcpars.y"
    {
				(yyval.dimensionptr)=(yyvsp[(2) - (3)].dimensionptr);
			}
    break;

  case 149:
/* Line 1792 of yacc.c  */
#line 812 "pdcpars.y"
    {
				(yyval.dimensionptr)=(yyvsp[(3) - (3)].dimensionptr);
				(yyval.dimensionptr)->next=(yyvsp[(1) - (3)].dimensionptr);
			}
    break;

  case 150:
/* Line 1792 of yacc.c  */
#line 817 "pdcpars.y"
    {
				(yyval.dimensionptr)=(yyvsp[(1) - (1)].dimensionptr);
				(yyval.dimensionptr)->next=NULL;
			}
    break;

  case 151:
/* Line 1792 of yacc.c  */
#line 824 "pdcpars.y"
    {
				(yyval.dimensionptr)=GETCORE(PARSE_POOL,struct dim_ension);
				(yyval.dimensionptr)->bottom=NULL;
				(yyval.dimensionptr)->top=(yyvsp[(1) - (1)].exp);
			}
    break;

  case 152:
/* Line 1792 of yacc.c  */
#line 830 "pdcpars.y"
    {
				(yyval.dimensionptr)=GETCORE(PARSE_POOL,struct dim_ension);
				(yyval.dimensionptr)->bottom=(yyvsp[(1) - (3)].exp);
				(yyval.dimensionptr)->top=(yyvsp[(3) - (3)].exp);
			}
    break;

  case 153:
/* Line 1792 of yacc.c  */
#line 836 "pdcpars.y"
    {
				(yyval.dimensionptr)=GETCORE(PARSE_POOL,struct dim_ension);
				(yyval.dimensionptr)->bottom=(yyvsp[(1) - (3)].exp);
				(yyval.dimensionptr)->top=pars_exp_unary(minusSYM,(yyvsp[(3) - (3)].exp));
			}
    break;

  case 154:
/* Line 1792 of yacc.c  */
#line 844 "pdcpars.y"
    {
				(yyval.cl).cmd=elifSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (3)].exp);
			}
    break;

  case 155:
/* Line 1792 of yacc.c  */
#line 851 "pdcpars.y"
    {
				(yyval.cl).cmd=exitSYM;
				(yyval.cl).lc.exp=(yyvsp[(3) - (3)].exp);
			}
    break;

  case 158:
/* Line 1792 of yacc.c  */
#line 862 "pdcpars.y"
    {
				(yyval.cl).cmd=execSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 159:
/* Line 1792 of yacc.c  */
#line 869 "pdcpars.y"
    {
				(yyval.cl).cmd=forSYM;
				(yyval.cl).lc.forrec.lval=(yyvsp[(2) - (9)].exp);
				(yyval.cl).lc.forrec.from=(yyvsp[(4) - (9)].exp);
				(yyval.cl).lc.forrec.mode=(yyvsp[(5) - (9)].inum);
				(yyval.cl).lc.forrec.to=(yyvsp[(6) - (9)].exp);
				(yyval.cl).lc.forrec.step=(yyvsp[(7) - (9)].exp);
				(yyval.cl).lc.forrec.stat=(yyvsp[(9) - (9)].pcl);
			}
    break;

  case 160:
/* Line 1792 of yacc.c  */
#line 881 "pdcpars.y"
    {
				(yyval.inum)=toSYM;
			}
    break;

  case 161:
/* Line 1792 of yacc.c  */
#line 885 "pdcpars.y"
    {
				(yyval.inum)=downtoSYM;
			}
    break;

  case 162:
/* Line 1792 of yacc.c  */
#line 891 "pdcpars.y"
    {
				(yyval.exp)=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 163:
/* Line 1792 of yacc.c  */
#line 895 "pdcpars.y"
    {
				(yyval.exp)=NULL;
			}
    break;

  case 164:
/* Line 1792 of yacc.c  */
#line 901 "pdcpars.y"
    {
				(yyval.cl).cmd=funcSYM;
				(yyval.cl).lc.pfrec.id=(yyvsp[(2) - (5)].id);
				(yyval.cl).lc.pfrec.parmroot=(struct parm_list *)my_reverse((yyvsp[(3) - (5)].parmptr));
				(yyval.cl).lc.pfrec.closed=(yyvsp[(4) - (5)].inum);
				(yyval.cl).lc.pfrec.external=(yyvsp[(5) - (5)].extptr);
				(yyval.cl).lc.pfrec.staticenv=NULL;
			}
    break;

  case 165:
/* Line 1792 of yacc.c  */
#line 912 "pdcpars.y"
    {
				(yyval.cl).cmd=ifSYM;
				(yyval.cl).lc.ifwhilerec.exp=(yyvsp[(2) - (4)].exp);
				(yyval.cl).lc.ifwhilerec.stat=(yyvsp[(4) - (4)].pcl);
			}
    break;

  case 166:
/* Line 1792 of yacc.c  */
#line 920 "pdcpars.y"
    {
				(yyval.cl).cmd=importSYM;
				(yyval.cl).lc.importrec.id=(yyvsp[(2) - (4)].id);
				(yyval.cl).lc.importrec.importroot=(struct import_list *)my_reverse((yyvsp[(4) - (4)].importptr));
			}
    break;

  case 167:
/* Line 1792 of yacc.c  */
#line 926 "pdcpars.y"
    {
				(yyval.cl).cmd=importSYM;
				(yyval.cl).lc.importrec.id=NULL;
				(yyval.cl).lc.importrec.importroot=(struct import_list *)my_reverse((yyvsp[(2) - (2)].importptr));
			}
    break;

  case 168:
/* Line 1792 of yacc.c  */
#line 934 "pdcpars.y"
    {
				(yyval.importptr)=GETCORE(PARSE_POOL,struct import_list);
				(yyval.importptr)->id=(yyvsp[(3) - (3)].oneparm).id;
				(yyval.importptr)->array=(yyvsp[(3) - (3)].oneparm).array;
				(yyval.importptr)->next=(yyvsp[(1) - (3)].importptr);				
			}
    break;

  case 169:
/* Line 1792 of yacc.c  */
#line 941 "pdcpars.y"
    {
				(yyval.importptr)=GETCORE(PARSE_POOL,struct import_list);
				(yyval.importptr)->id=(yyvsp[(1) - (1)].oneparm).id;
				(yyval.importptr)->array=(yyvsp[(1) - (1)].oneparm).array;
				(yyval.importptr)->next=NULL;
			}
    break;

  case 170:
/* Line 1792 of yacc.c  */
#line 950 "pdcpars.y"
    {
				(yyval.cl).cmd=inputSYM;
				(yyval.cl).lc.inputrec.modifier=(yyvsp[(2) - (3)].imod);
				(yyval.cl).lc.inputrec.lvalroot=(struct exp_list *)my_reverse((yyvsp[(3) - (3)].expptr));
			}
    break;

  case 171:
/* Line 1792 of yacc.c  */
#line 958 "pdcpars.y"
    {
				(yyval.imod)=GETCORE(PARSE_POOL,struct input_modifier);
				(yyval.imod)->type=fileSYM;
				(yyval.imod)->data.twoexp=(yyvsp[(1) - (1)].twoexp);
			}
    break;

  case 172:
/* Line 1792 of yacc.c  */
#line 964 "pdcpars.y"
    {
				(yyval.imod)=GETCORE(PARSE_POOL,struct input_modifier);
				(yyval.imod)->type=stringSYM;
				(yyval.imod)->data.str=(yyvsp[(1) - (2)].str);
			}
    break;

  case 173:
/* Line 1792 of yacc.c  */
#line 970 "pdcpars.y"
    {
				(yyval.imod)=NULL;
			}
    break;

  case 174:
/* Line 1792 of yacc.c  */
#line 976 "pdcpars.y"
    {
				(yyval.cl).cmd=openSYM;
				(yyval.cl).lc.openrec=(yyvsp[(7) - (7)].openrec);
				(yyval.cl).lc.openrec.filenum=(yyvsp[(3) - (7)].exp);
				(yyval.cl).lc.openrec.filename=(yyvsp[(5) - (7)].exp);
			}
    break;

  case 175:
/* Line 1792 of yacc.c  */
#line 985 "pdcpars.y"
    {
				(yyval.openrec).type=readSYM;
			}
    break;

  case 176:
/* Line 1792 of yacc.c  */
#line 989 "pdcpars.y"
    {
				(yyval.openrec).type=writeSYM;
			}
    break;

  case 177:
/* Line 1792 of yacc.c  */
#line 993 "pdcpars.y"
    {
				(yyval.openrec).type=appendSYM;
			}
    break;

  case 178:
/* Line 1792 of yacc.c  */
#line 997 "pdcpars.y"
    {
				(yyval.openrec).type=randomSYM;
				(yyval.openrec).reclen=(yyvsp[(2) - (3)].exp);
				(yyval.openrec).read_only=(yyvsp[(3) - (3)].inum);
			}
    break;

  case 179:
/* Line 1792 of yacc.c  */
#line 1005 "pdcpars.y"
    {
				(yyval.cl).cmd=osSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 180:
/* Line 1792 of yacc.c  */
#line 1012 "pdcpars.y"
    {
				(yyval.cl).cmd=printSYM;
				(yyval.cl).lc.printrec.modifier=NULL;
				(yyval.cl).lc.printrec.printroot=NULL;
				(yyval.cl).lc.printrec.pr_sep=0;
			}
    break;

  case 181:
/* Line 1792 of yacc.c  */
#line 1019 "pdcpars.y"
    {
				(yyval.cl).cmd=printSYM;
				(yyval.cl).lc.printrec.modifier=NULL;
				(yyval.cl).lc.printrec.printroot=(struct print_list *)my_reverse((yyvsp[(2) - (3)].printptr));
				(yyval.cl).lc.printrec.pr_sep=(yyvsp[(3) - (3)].inum);
			}
    break;

  case 182:
/* Line 1792 of yacc.c  */
#line 1026 "pdcpars.y"
    {
				(yyval.cl).cmd=printSYM;
				(yyval.cl).lc.printrec.modifier=GETCORE(PARSE_POOL,struct print_modifier);
				(yyval.cl).lc.printrec.modifier->type=usingSYM;
				(yyval.cl).lc.printrec.modifier->data.str=(yyvsp[(3) - (6)].exp);
				(yyval.cl).lc.printrec.printroot=(struct print_list *)my_reverse((yyvsp[(5) - (6)].printptr));
				(yyval.cl).lc.printrec.pr_sep=(yyvsp[(6) - (6)].inum);
			}
    break;

  case 183:
/* Line 1792 of yacc.c  */
#line 1035 "pdcpars.y"
    {
				(yyval.cl).cmd=printSYM;
				(yyval.cl).lc.printrec.modifier=GETCORE(PARSE_POOL,struct print_modifier);
				(yyval.cl).lc.printrec.modifier->type=fileSYM;
				(yyval.cl).lc.printrec.modifier->data.twoexp=(yyvsp[(2) - (3)].twoexp);
				(yyval.cl).lc.printrec.printroot=(struct print_list *)my_reverse((yyvsp[(3) - (3)].printptr));
				(yyval.cl).lc.printrec.pr_sep=0;
			}
    break;

  case 186:
/* Line 1792 of yacc.c  */
#line 1050 "pdcpars.y"
    {
				(yyval.printptr)=pars_printlist_item((yyvsp[(2) - (3)].inum),(yyvsp[(3) - (3)].exp),(yyvsp[(1) - (3)].printptr));
			}
    break;

  case 187:
/* Line 1792 of yacc.c  */
#line 1054 "pdcpars.y"
    {
				(yyval.printptr)=pars_printlist_item(0,(yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 188:
/* Line 1792 of yacc.c  */
#line 1060 "pdcpars.y"
    {
				(yyval.printptr)=pars_printlist_item((yyvsp[(2) - (3)].inum),(yyvsp[(3) - (3)].exp),(yyvsp[(1) - (3)].printptr));
			}
    break;

  case 189:
/* Line 1792 of yacc.c  */
#line 1064 "pdcpars.y"
    {
				(yyval.printptr)=pars_printlist_item(0,(yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 190:
/* Line 1792 of yacc.c  */
#line 1070 "pdcpars.y"
    {
				(yyval.inum)=commaSYM;
			}
    break;

  case 191:
/* Line 1792 of yacc.c  */
#line 1074 "pdcpars.y"
    {
				(yyval.inum)=semicolonSYM;
			}
    break;

  case 193:
/* Line 1792 of yacc.c  */
#line 1081 "pdcpars.y"
    {
				(yyval.inum)=0;
			}
    break;

  case 194:
/* Line 1792 of yacc.c  */
#line 1087 "pdcpars.y"
    {
				(yyval.cl).cmd=procSYM;
				(yyval.cl).lc.pfrec.id=(yyvsp[(2) - (5)].id);
				(yyval.cl).lc.pfrec.closed=(yyvsp[(4) - (5)].inum);
				(yyval.cl).lc.pfrec.external=(yyvsp[(5) - (5)].extptr);
				(yyval.cl).lc.pfrec.parmroot=(struct parm_list *)my_reverse((yyvsp[(3) - (5)].parmptr));
				(yyval.cl).lc.pfrec.staticenv=NULL;
			}
    break;

  case 195:
/* Line 1792 of yacc.c  */
#line 1098 "pdcpars.y"
    {
				(yyval.cl).cmd=readSYM;
				(yyval.cl).lc.readrec.modifier=(yyvsp[(2) - (3)].twoexpp);
				(yyval.cl).lc.readrec.lvalroot=(struct exp_list *)my_reverse((yyvsp[(3) - (3)].expptr));
			}
    break;

  case 196:
/* Line 1792 of yacc.c  */
#line 1106 "pdcpars.y"
    {
				(yyval.cl).cmd=restoreSYM;
				(yyval.cl).lc.id=(yyvsp[(2) - (2)].id);
			}
    break;

  case 197:
/* Line 1792 of yacc.c  */
#line 1113 "pdcpars.y"
    {
				(yyval.cl).cmd=returnSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 198:
/* Line 1792 of yacc.c  */
#line 1120 "pdcpars.y"
    {
				(yyval.cl).cmd=runSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 199:
/* Line 1792 of yacc.c  */
#line 1127 "pdcpars.y"
    {
				(yyval.cl).cmd=select_outputSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 200:
/* Line 1792 of yacc.c  */
#line 1135 "pdcpars.y"
    {
				(yyval.cl).cmd=select_inputSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 201:
/* Line 1792 of yacc.c  */
#line 1142 "pdcpars.y"
    {
				(yyval.cl).cmd=stopSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 202:
/* Line 1792 of yacc.c  */
#line 1149 "pdcpars.y"
    {
				(yyval.cl).cmd=sysSYM;
				(yyval.cl).lc.exproot=(struct exp_list *)my_reverse((yyvsp[(2) - (2)].expptr));
			}
    break;

  case 203:
/* Line 1792 of yacc.c  */
#line 1156 "pdcpars.y"
    {
				(yyval.cl).cmd=untilSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 204:
/* Line 1792 of yacc.c  */
#line 1163 "pdcpars.y"
    {
				char *cmd=exp_cmd((yyvsp[(2) - (2)].exp));
				
				if (strcmp(cmd,"on")!=0 && strcmp(cmd,"off")!=0)
					pars_error("TRACE \"on\" or \"off\"");
				
				(yyval.cl).cmd=traceSYM;
				(yyval.cl).lc.exp=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 205:
/* Line 1792 of yacc.c  */
#line 1175 "pdcpars.y"
    {
				(yyval.cl).cmd=trapSYM;
				(yyval.cl).lc.traprec.esc=(yyvsp[(3) - (3)].inum);
			}
    break;

  case 206:
/* Line 1792 of yacc.c  */
#line 1182 "pdcpars.y"
    {
				(yyval.inum)=plusSYM;
			}
    break;

  case 207:
/* Line 1792 of yacc.c  */
#line 1186 "pdcpars.y"
    {
				(yyval.inum)=minusSYM;
			}
    break;

  case 208:
/* Line 1792 of yacc.c  */
#line 1192 "pdcpars.y"
    {
				(yyval.cl).cmd=whenSYM;
				(yyval.cl).lc.whenroot=(struct when_list *)my_reverse((yyvsp[(2) - (2)].whenptr));
			}
    break;

  case 211:
/* Line 1792 of yacc.c  */
#line 1203 "pdcpars.y"
    {
				(yyval.whenptr)=(yyvsp[(3) - (3)].whenptr);
				(yyval.whenptr)->next=(yyvsp[(1) - (3)].whenptr);
			}
    break;

  case 213:
/* Line 1792 of yacc.c  */
#line 1211 "pdcpars.y"
    {
				(yyval.whenptr)=pars_whenlist_item((yyvsp[(1) - (2)].inum),(yyvsp[(2) - (2)].exp),NULL);
			}
    break;

  case 214:
/* Line 1792 of yacc.c  */
#line 1215 "pdcpars.y"
    {
				(yyval.whenptr)=pars_whenlist_item(eqlSYM,(yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 215:
/* Line 1792 of yacc.c  */
#line 1221 "pdcpars.y"
    {
				(yyval.whenptr)=(yyvsp[(3) - (3)].whenptr);
				(yyval.whenptr)->next=(yyvsp[(1) - (3)].whenptr);
			}
    break;

  case 217:
/* Line 1792 of yacc.c  */
#line 1229 "pdcpars.y"
    {
				(yyval.whenptr)=pars_whenlist_item((yyvsp[(1) - (2)].inum),(yyvsp[(2) - (2)].exp),NULL);
			}
    break;

  case 218:
/* Line 1792 of yacc.c  */
#line 1233 "pdcpars.y"
    {
				(yyval.whenptr)=pars_whenlist_item(eqlSYM,(yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 219:
/* Line 1792 of yacc.c  */
#line 1237 "pdcpars.y"
    {
				(yyval.whenptr)=pars_whenlist_item(inSYM,(yyvsp[(2) - (2)].exp),NULL);
			}
    break;

  case 220:
/* Line 1792 of yacc.c  */
#line 1243 "pdcpars.y"
    {
				(yyval.inum)=gtrSYM;
			}
    break;

  case 221:
/* Line 1792 of yacc.c  */
#line 1247 "pdcpars.y"
    {
				(yyval.inum)=lssSYM;
			}
    break;

  case 222:
/* Line 1792 of yacc.c  */
#line 1251 "pdcpars.y"
    {
				(yyval.inum)=eqlSYM;
			}
    break;

  case 223:
/* Line 1792 of yacc.c  */
#line 1255 "pdcpars.y"
    {
				(yyval.inum)=neqSYM;
			}
    break;

  case 224:
/* Line 1792 of yacc.c  */
#line 1259 "pdcpars.y"
    {
				(yyval.inum)=geqSYM;
			}
    break;

  case 225:
/* Line 1792 of yacc.c  */
#line 1263 "pdcpars.y"
    {
				(yyval.inum)=leqSYM;
			}
    break;

  case 226:
/* Line 1792 of yacc.c  */
#line 1269 "pdcpars.y"
    {
				(yyval.cl).cmd=whileSYM;
				(yyval.cl).lc.ifwhilerec.exp=(yyvsp[(2) - (4)].exp);
				(yyval.cl).lc.ifwhilerec.stat=(yyvsp[(4) - (4)].pcl);
			}
    break;

  case 227:
/* Line 1792 of yacc.c  */
#line 1277 "pdcpars.y"
    {
				(yyval.cl).cmd=repeatSYM;
				(yyval.cl).lc.ifwhilerec.exp=(yyvsp[(4) - (4)].exp);
				(yyval.cl).lc.ifwhilerec.stat=stat_dup(&(yyvsp[(2) - (4)].cl));
			}
    break;

  case 228:
/* Line 1792 of yacc.c  */
#line 1285 "pdcpars.y"
    {
				(yyval.cl).cmd=writeSYM;
				(yyval.cl).lc.writerec.twoexp=(yyvsp[(2) - (3)].twoexp);
				(yyval.cl).lc.writerec.exproot=(struct exp_list *)my_reverse((yyvsp[(3) - (3)].expptr));
			}
    break;

  case 229:
/* Line 1792 of yacc.c  */
#line 1293 "pdcpars.y"
    {
				(yyval.cl).cmd=becomesSYM;
				(yyval.cl).lc.assignroot=(struct assign_list *)my_reverse((yyvsp[(1) - (1)].assignptr));
			}
    break;

  case 230:
/* Line 1792 of yacc.c  */
#line 1300 "pdcpars.y"
    {
				(yyval.assignptr)=(yyvsp[(3) - (3)].assignptr);
				(yyval.assignptr)->next=(yyvsp[(1) - (3)].assignptr);
			}
    break;

  case 231:
/* Line 1792 of yacc.c  */
#line 1305 "pdcpars.y"
    {
				(yyval.assignptr)->next=NULL;
			}
    break;

  case 232:
/* Line 1792 of yacc.c  */
#line 1311 "pdcpars.y"
    {
				(yyval.assignptr)=pars_assign_item((yyvsp[(2) - (3)].inum),(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 233:
/* Line 1792 of yacc.c  */
#line 1315 "pdcpars.y"
    {
				(yyval.assignptr)=pars_assign_item((yyvsp[(2) - (3)].inum),(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 237:
/* Line 1792 of yacc.c  */
#line 1326 "pdcpars.y"
    {
				(yyval.inum)=becplusSYM;
			}
    break;

  case 238:
/* Line 1792 of yacc.c  */
#line 1332 "pdcpars.y"
    {
				(yyval.inum)=becomesSYM;
			}
    break;

  case 239:
/* Line 1792 of yacc.c  */
#line 1336 "pdcpars.y"
    {
				(yyval.inum)=becomesSYM;
			}
    break;

  case 240:
/* Line 1792 of yacc.c  */
#line 1342 "pdcpars.y"
    {
				(yyval.inum)=becplusSYM;
			}
    break;

  case 241:
/* Line 1792 of yacc.c  */
#line 1346 "pdcpars.y"
    {
				(yyval.inum)=becminusSYM;
			}
    break;

  case 242:
/* Line 1792 of yacc.c  */
#line 1352 "pdcpars.y"
    {
				(yyval.cl).cmd=idSYM;
				(yyval.cl).lc.id=(yyvsp[(1) - (2)].id);
			}
    break;

  case 243:
/* Line 1792 of yacc.c  */
#line 1359 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_id(idSYM,(yyvsp[(1) - (1)].id),NULL);
			}
    break;

  case 244:
/* Line 1792 of yacc.c  */
#line 1363 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_id(idSYM,(yyvsp[(1) - (4)].id),(yyvsp[(3) - (4)].expptr));
			}
    break;

  case 245:
/* Line 1792 of yacc.c  */
#line 1367 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_array(idSYM,(yyvsp[(1) - (4)].id),T_ARRAY);
			}
    break;

  case 248:
/* Line 1792 of yacc.c  */
#line 1377 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_num((yyvsp[(1) - (1)].exp));
			}
    break;

  case 249:
/* Line 1792 of yacc.c  */
#line 1383 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(eqlSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 250:
/* Line 1792 of yacc.c  */
#line 1387 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(neqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 251:
/* Line 1792 of yacc.c  */
#line 1391 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(lssSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 252:
/* Line 1792 of yacc.c  */
#line 1395 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(gtrSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 253:
/* Line 1792 of yacc.c  */
#line 1399 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(leqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 254:
/* Line 1792 of yacc.c  */
#line 1403 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(geqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 255:
/* Line 1792 of yacc.c  */
#line 1407 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(andSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 256:
/* Line 1792 of yacc.c  */
#line 1411 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(andthenSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 257:
/* Line 1792 of yacc.c  */
#line 1415 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(orSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 258:
/* Line 1792 of yacc.c  */
#line 1419 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(orthenSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 259:
/* Line 1792 of yacc.c  */
#line 1423 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(eorSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 260:
/* Line 1792 of yacc.c  */
#line 1427 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(plusSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 261:
/* Line 1792 of yacc.c  */
#line 1431 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(minusSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 262:
/* Line 1792 of yacc.c  */
#line 1435 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(timesSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 263:
/* Line 1792 of yacc.c  */
#line 1439 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(divideSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 264:
/* Line 1792 of yacc.c  */
#line 1443 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(powerSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 265:
/* Line 1792 of yacc.c  */
#line 1447 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(divSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 266:
/* Line 1792 of yacc.c  */
#line 1451 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(modSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 267:
/* Line 1792 of yacc.c  */
#line 1455 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(eqlSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 268:
/* Line 1792 of yacc.c  */
#line 1459 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(neqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 269:
/* Line 1792 of yacc.c  */
#line 1463 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(lssSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 270:
/* Line 1792 of yacc.c  */
#line 1467 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(gtrSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 271:
/* Line 1792 of yacc.c  */
#line 1471 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(leqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 272:
/* Line 1792 of yacc.c  */
#line 1475 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(geqSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 273:
/* Line 1792 of yacc.c  */
#line 1479 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(inSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 274:
/* Line 1792 of yacc.c  */
#line 1483 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary(minusSYM,(yyvsp[(2) - (2)].exp));
			}
    break;

  case 275:
/* Line 1792 of yacc.c  */
#line 1487 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary(plusSYM,(yyvsp[(2) - (2)].exp));
			}
    break;

  case 276:
/* Line 1792 of yacc.c  */
#line 1491 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_int((yyvsp[(1) - (1)].num));
			}
    break;

  case 277:
/* Line 1792 of yacc.c  */
#line 1495 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_float(&(yyvsp[(1) - (1)].dubbel));
			}
    break;

  case 279:
/* Line 1792 of yacc.c  */
#line 1500 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary((yyvsp[(1) - (4)].inum),(yyvsp[(3) - (4)].exp));
			}
    break;

  case 280:
/* Line 1792 of yacc.c  */
#line 1504 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary((yyvsp[(1) - (4)].inum),(yyvsp[(3) - (4)].exp));
			}
    break;

  case 281:
/* Line 1792 of yacc.c  */
#line 1508 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(_RND,NULL,NULL);
			}
    break;

  case 282:
/* Line 1792 of yacc.c  */
#line 1512 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(_RND,NULL,(yyvsp[(3) - (4)].exp));
			}
    break;

  case 283:
/* Line 1792 of yacc.c  */
#line 1516 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(_RND,(yyvsp[(3) - (6)].exp),(yyvsp[(5) - (6)].exp));
			}
    break;

  case 284:
/* Line 1792 of yacc.c  */
#line 1520 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_const((yyvsp[(1) - (1)].inum));
			}
    break;

  case 285:
/* Line 1792 of yacc.c  */
#line 1524 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sys(sysSYM,T_SYS,(yyvsp[(3) - (4)].expptr));
			}
    break;

  case 286:
/* Line 1792 of yacc.c  */
#line 1528 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary(lparenSYM,(yyvsp[(2) - (3)].exp));
			}
    break;

  case 287:
/* Line 1792 of yacc.c  */
#line 1534 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_str((yyvsp[(1) - (1)].exp));
			}
    break;

  case 288:
/* Line 1792 of yacc.c  */
#line 1540 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(plusSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 290:
/* Line 1792 of yacc.c  */
#line 1545 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(timesSYM,(yyvsp[(1) - (3)].exp),(yyvsp[(3) - (3)].exp));
			}
    break;

  case 292:
/* Line 1792 of yacc.c  */
#line 1552 "pdcpars.y"
    {
				(yyval.exp)=NULL;
			}
    break;

  case 294:
/* Line 1792 of yacc.c  */
#line 1559 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_substr((yyvsp[(1) - (2)].exp),&(yyvsp[(2) - (2)].twoexp));
			}
    break;

  case 295:
/* Line 1792 of yacc.c  */
#line 1563 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary((yyvsp[(1) - (4)].inum),(yyvsp[(3) - (4)].exp));
			}
    break;

  case 296:
/* Line 1792 of yacc.c  */
#line 1567 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary((yyvsp[(1) - (4)].inum),(yyvsp[(3) - (4)].exp));
			}
    break;

  case 297:
/* Line 1792 of yacc.c  */
#line 1571 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_const((yyvsp[(1) - (1)].inum));
			}
    break;

  case 298:
/* Line 1792 of yacc.c  */
#line 1575 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary((yyvsp[(1) - (2)].inum),(yyvsp[(2) - (2)].exp));
			}
    break;

  case 299:
/* Line 1792 of yacc.c  */
#line 1579 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_string((yyvsp[(1) - (1)].str));
			}
    break;

  case 300:
/* Line 1792 of yacc.c  */
#line 1583 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sys(syssSYM,T_SYSS,(yyvsp[(3) - (4)].expptr));
			}
    break;

  case 301:
/* Line 1792 of yacc.c  */
#line 1587 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_unary(lparenSYM,(yyvsp[(2) - (3)].exp));
			}
    break;

  case 302:
/* Line 1792 of yacc.c  */
#line 1591 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_binary(getSYM,(yyvsp[(3) - (6)].exp),(yyvsp[(5) - (6)].exp));
			}
    break;

  case 303:
/* Line 1792 of yacc.c  */
#line 1597 "pdcpars.y"
    {
				(yyval.exp)=(yyvsp[(2) - (3)].exp);
			}
    break;

  case 304:
/* Line 1792 of yacc.c  */
#line 1601 "pdcpars.y"
    {
				(yyval.exp)=NULL;
			}
    break;

  case 305:
/* Line 1792 of yacc.c  */
#line 1607 "pdcpars.y"
    {
				(yyval.twoexp)=(yyvsp[(2) - (3)].twoexp);
			}
    break;

  case 306:
/* Line 1792 of yacc.c  */
#line 1613 "pdcpars.y"
    {
				(yyval.twoexp).exp1=(yyvsp[(1) - (3)].exp);
				(yyval.twoexp).exp2=(yyvsp[(3) - (3)].exp);
			}
    break;

  case 307:
/* Line 1792 of yacc.c  */
#line 1618 "pdcpars.y"
    {
				(yyval.twoexp).exp1=NULL;
				(yyval.twoexp).exp2=(yyvsp[(2) - (2)].exp);
			}
    break;

  case 308:
/* Line 1792 of yacc.c  */
#line 1623 "pdcpars.y"
    {
				(yyval.twoexp).exp1=(yyvsp[(1) - (2)].exp);
				(yyval.twoexp).exp2=NULL;
			}
    break;

  case 309:
/* Line 1792 of yacc.c  */
#line 1628 "pdcpars.y"
    {
				(yyval.twoexp).exp1=(yyvsp[(2) - (3)].exp);
				(yyval.twoexp).exp2=(yyvsp[(2) - (3)].exp);
			}
    break;

  case 310:
/* Line 1792 of yacc.c  */
#line 1633 "pdcpars.y"
    {
			  (yyval.twoexp).exp1 = NULL;
				(yyval.twoexp).exp2 = pars_exp_unary(minusSYM, (yyvsp[(2) - (2)].exp));
			}
    break;

  case 311:
/* Line 1792 of yacc.c  */
#line 1638 "pdcpars.y"
    {
			  (yyval.twoexp).exp1 = (yyvsp[(1) - (3)].exp);
				(yyval.twoexp).exp2 = pars_exp_unary(minusSYM, (yyvsp[(3) - (3)].exp));
			}
    break;

  case 313:
/* Line 1792 of yacc.c  */
#line 1646 "pdcpars.y"
    {
				(yyval.exp)=NULL;
			}
    break;

  case 315:
/* Line 1792 of yacc.c  */
#line 1653 "pdcpars.y"
    {
				(yyval.exp)=NULL;
			}
    break;

  case 317:
/* Line 1792 of yacc.c  */
#line 1660 "pdcpars.y"
    {
				(yyval.id)=NULL;
			}
    break;

  case 319:
/* Line 1792 of yacc.c  */
#line 1667 "pdcpars.y"
    {
				(yyval.id)=NULL;
			}
    break;

  case 320:
/* Line 1792 of yacc.c  */
#line 1673 "pdcpars.y"
    {
				(yyval.twoexpp)=GETCORE(PARSE_POOL,struct two_exp);
				
				*((yyval.twoexpp))=(yyvsp[(1) - (1)].twoexp);
			}
    break;

  case 321:
/* Line 1792 of yacc.c  */
#line 1679 "pdcpars.y"
    {	
				(yyval.twoexpp)=NULL;
			}
    break;

  case 324:
/* Line 1792 of yacc.c  */
#line 1689 "pdcpars.y"
    {
				(yyval.expptr)=pars_explist_item((yyvsp[(3) - (3)].exp),(yyvsp[(1) - (3)].expptr));
			}
    break;

  case 325:
/* Line 1792 of yacc.c  */
#line 1693 "pdcpars.y"
    {
				(yyval.expptr)=pars_explist_item((yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 328:
/* Line 1792 of yacc.c  */
#line 1703 "pdcpars.y"
    {
				if (!exp_list_of_nums((yyvsp[(1) - (1)].exp)->e.expid.exproot))
					pars_error("Indices of numeric lvalue \"%s\" must be numerics",(yyvsp[(1) - (1)].exp)->e.expid.id->id_name);
			}
    break;

  case 330:
/* Line 1792 of yacc.c  */
#line 1711 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_id(intidSYM,(yyvsp[(1) - (1)].id),NULL);
			}
    break;

  case 331:
/* Line 1792 of yacc.c  */
#line 1715 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_id(intidSYM,(yyvsp[(1) - (4)].id),(yyvsp[(3) - (4)].expptr));
			}
    break;

  case 332:
/* Line 1792 of yacc.c  */
#line 1719 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_array(intidSYM,(yyvsp[(1) - (4)].id),T_ARRAY);
			}
    break;

  case 333:
/* Line 1792 of yacc.c  */
#line 1725 "pdcpars.y"
    {
				if (!exp_list_of_nums((yyvsp[(1) - (1)].exp)->e.expsid.exproot))
					pars_error("Indices of string lvalue \"%s\" must be numerics",(yyvsp[(1) - (1)].exp)->e.expsid.id->id_name);
			}
    break;

  case 334:
/* Line 1792 of yacc.c  */
#line 1732 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sid((yyvsp[(1) - (1)].id),NULL,NULL);
			}
    break;

  case 335:
/* Line 1792 of yacc.c  */
#line 1736 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sid((yyvsp[(1) - (4)].id),(yyvsp[(3) - (4)].expptr),NULL);
			}
    break;

  case 336:
/* Line 1792 of yacc.c  */
#line 1740 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sid((yyvsp[(1) - (2)].id),NULL,&(yyvsp[(2) - (2)].twoexp));
			}
    break;

  case 337:
/* Line 1792 of yacc.c  */
#line 1744 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_sid((yyvsp[(1) - (5)].id),(yyvsp[(3) - (5)].expptr),&(yyvsp[(5) - (5)].twoexp));
			}
    break;

  case 338:
/* Line 1792 of yacc.c  */
#line 1748 "pdcpars.y"
    {
				(yyval.exp)=pars_exp_array(intidSYM,(yyvsp[(1) - (4)].id),T_SARRAY);
			}
    break;

  case 339:
/* Line 1792 of yacc.c  */
#line 1754 "pdcpars.y"
    {
				(yyval.twoexp).exp1=(yyvsp[(2) - (3)].exp);
				(yyval.twoexp).exp2=NULL;
			}
    break;

  case 340:
/* Line 1792 of yacc.c  */
#line 1759 "pdcpars.y"
    {
				(yyval.twoexp).exp1=(yyvsp[(2) - (5)].exp);
				(yyval.twoexp).exp2=(yyvsp[(4) - (5)].exp);
			}
    break;

  case 341:
/* Line 1792 of yacc.c  */
#line 1766 "pdcpars.y"
    {
				(yyval.extptr)=GETCORE(PARSE_POOL,struct ext_rec);
				
				(yyval.extptr)->dynamic=0;
				(yyval.extptr)->filename=(yyvsp[(2) - (2)].exp);
				(yyval.extptr)->seg=NULL;
			}
    break;

  case 342:
/* Line 1792 of yacc.c  */
#line 1774 "pdcpars.y"
    {
				(yyval.extptr)=GETCORE(PARSE_POOL,struct ext_rec);
				
				(yyval.extptr)->dynamic=dynamicSYM;
				(yyval.extptr)->filename=(yyvsp[(3) - (3)].exp);
				(yyval.extptr)->seg=NULL;
			}
    break;

  case 343:
/* Line 1792 of yacc.c  */
#line 1782 "pdcpars.y"
    {
				(yyval.extptr)=GETCORE(PARSE_POOL,struct ext_rec);
				
				(yyval.extptr)->dynamic=staticSYM;
				(yyval.extptr)->filename=(yyvsp[(3) - (3)].exp);
				(yyval.extptr)->seg=NULL;
			}
    break;

  case 344:
/* Line 1792 of yacc.c  */
#line 1790 "pdcpars.y"
    {
				(yyval.extptr)=NULL;
			}
    break;

  case 345:
/* Line 1792 of yacc.c  */
#line 1796 "pdcpars.y"
    {
				(yyval.parmptr)=(yyvsp[(2) - (3)].parmptr);
			}
    break;

  case 346:
/* Line 1792 of yacc.c  */
#line 1800 "pdcpars.y"
    {
				(yyval.parmptr)=NULL;
			}
    break;

  case 347:
/* Line 1792 of yacc.c  */
#line 1806 "pdcpars.y"
    {
				(yyval.parmptr)=(yyvsp[(3) - (3)].parmptr);
				(yyval.parmptr)->next=(yyvsp[(1) - (3)].parmptr);
			}
    break;

  case 348:
/* Line 1792 of yacc.c  */
#line 1811 "pdcpars.y"
    {
				(yyval.parmptr)=(yyvsp[(1) - (1)].parmptr);
				(yyval.parmptr)->next=NULL;
			}
    break;

  case 349:
/* Line 1792 of yacc.c  */
#line 1818 "pdcpars.y"
    {
				(yyval.parmptr)=GETCORE(PARSE_POOL,struct parm_list);
				(yyval.parmptr)->id=(yyvsp[(1) - (1)].oneparm).id;
				(yyval.parmptr)->array=(yyvsp[(1) - (1)].oneparm).array;
				(yyval.parmptr)->ref=0;
			}
    break;

  case 350:
/* Line 1792 of yacc.c  */
#line 1825 "pdcpars.y"
    {
				(yyval.parmptr)=GETCORE(PARSE_POOL,struct parm_list);
				(yyval.parmptr)->id=(yyvsp[(2) - (2)].oneparm).id;
				(yyval.parmptr)->array=(yyvsp[(2) - (2)].oneparm).array;
				(yyval.parmptr)->ref=refSYM;
			}
    break;

  case 351:
/* Line 1792 of yacc.c  */
#line 1832 "pdcpars.y"
    {
				(yyval.parmptr)=GETCORE(PARSE_POOL,struct parm_list);
				(yyval.parmptr)->id=(yyvsp[(2) - (2)].id);
				(yyval.parmptr)->array=0;
				(yyval.parmptr)->ref=nameSYM;
			}
    break;

  case 352:
/* Line 1792 of yacc.c  */
#line 1839 "pdcpars.y"
    {
				(yyval.parmptr)=GETCORE(PARSE_POOL,struct parm_list);
				(yyval.parmptr)->id=(yyvsp[(2) - (2)].id);
				(yyval.parmptr)->array=0;
				(yyval.parmptr)->ref=procSYM;
			}
    break;

  case 353:
/* Line 1792 of yacc.c  */
#line 1846 "pdcpars.y"
    {
				(yyval.parmptr)=GETCORE(PARSE_POOL,struct parm_list);
				(yyval.parmptr)->id=(yyvsp[(2) - (2)].id);
				(yyval.parmptr)->array=0;
				(yyval.parmptr)->ref=funcSYM;
			}
    break;

  case 354:
/* Line 1792 of yacc.c  */
#line 1855 "pdcpars.y"
    {
				(yyval.oneparm).id=(yyvsp[(1) - (1)].id);
				(yyval.oneparm).array=0;
			}
    break;

  case 355:
/* Line 1792 of yacc.c  */
#line 1860 "pdcpars.y"
    {
				(yyval.oneparm).id=(yyvsp[(1) - (4)].id);
				(yyval.oneparm).array=1;
			}
    break;

  case 360:
/* Line 1792 of yacc.c  */
#line 1875 "pdcpars.y"
    {
				(yyval.id_root)=pars_idlist_item((yyvsp[(1) - (3)].id),(yyvsp[(3) - (3)].id_root));
			}
    break;

  case 361:
/* Line 1792 of yacc.c  */
#line 1879 "pdcpars.y"
    {
				(yyval.id_root)=pars_idlist_item((yyvsp[(1) - (1)].id),NULL);
			}
    break;

  case 362:
/* Line 1792 of yacc.c  */
#line 1885 "pdcpars.y"
    {
				(yyval.id_root)=pars_idlist_item((yyvsp[(1) - (3)].id),(yyvsp[(3) - (3)].id_root));
			}
    break;

  case 363:
/* Line 1792 of yacc.c  */
#line 1889 "pdcpars.y"
    {
				(yyval.id_root)=pars_idlist_item((yyvsp[(1) - (1)].id),NULL);
			}
    break;

  case 366:
/* Line 1792 of yacc.c  */
#line 1899 "pdcpars.y"
    {
				(yyval.expptr)=pars_explist_item((yyvsp[(3) - (3)].exp),(yyvsp[(1) - (3)].expptr));
			}
    break;

  case 367:
/* Line 1792 of yacc.c  */
#line 1903 "pdcpars.y"
    {
				(yyval.expptr)=pars_explist_item((yyvsp[(1) - (1)].exp),NULL);
			}
    break;

  case 368:
/* Line 1792 of yacc.c  */
#line 1909 "pdcpars.y"
    {
				if ((yyvsp[(1) - (1)].cl).cmd<0)
					(yyval.pcl)=NULL;
				else
				{
					(yyval.pcl)=stat_dup(&(yyvsp[(1) - (1)].cl));
					(yyval.pcl)->ld=NULL;
				}
			}
    break;

  case 369:
/* Line 1792 of yacc.c  */
#line 1919 "pdcpars.y"
    {
				(yyval.pcl)=NULL;
			}
    break;

  case 371:
/* Line 1792 of yacc.c  */
#line 1926 "pdcpars.y"
    {
				(yyval.str)=NULL;
			}
    break;

  case 378:
/* Line 1792 of yacc.c  */
#line 1944 "pdcpars.y"
    {
				(yyval.inum)=read_onlySYM;
			}
    break;

  case 379:
/* Line 1792 of yacc.c  */
#line 1948 "pdcpars.y"
    {
				(yyval.inum)=0;
			}
    break;

  case 380:
/* Line 1792 of yacc.c  */
#line 1954 "pdcpars.y"
    {
				(yyval.inum)=closedSYM;
			}
    break;

  case 381:
/* Line 1792 of yacc.c  */
#line 1958 "pdcpars.y"
    {
				(yyval.inum)=0;
			}
    break;


/* Line 1792 of yacc.c  */
#line 4885 "pdcpars.tab.c"
      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", yyr1[yyn], &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);

  *++yyvsp = yyval;

  /* Now `shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */

  yyn = yyr1[yyn];

  yystate = yypgoto[yyn - YYNTOKENS] + *yyssp;
  if (0 <= yystate && yystate <= YYLAST && yycheck[yystate] == *yyssp)
    yystate = yytable[yystate];
  else
    yystate = yydefgoto[yyn - YYNTOKENS];

  goto yynewstate;


/*------------------------------------.
| yyerrlab -- here on detecting error |
`------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYEMPTY : YYTRANSLATE (yychar);

  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
#if ! YYERROR_VERBOSE
      yyerror (YY_("syntax error"));
#else
# define YYSYNTAX_ERROR yysyntax_error (&yymsg_alloc, &yymsg, \
                                        yyssp, yytoken)
      {
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = YYSYNTAX_ERROR;
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == 1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = (char *) YYSTACK_ALLOC (yymsg_alloc);
            if (!yymsg)
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = 2;
              }
            else
              {
                yysyntax_error_status = YYSYNTAX_ERROR;
                yymsgp = yymsg;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == 2)
          goto yyexhaustedlab;
      }
# undef YYSYNTAX_ERROR
#endif
    }



  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
	 error, discard it.  */

      if (yychar <= YYEOF)
	{
	  /* Return failure if at end of input.  */
	  if (yychar == YYEOF)
	    YYABORT;
	}
      else
	{
	  yydestruct ("Error: discarding",
		      yytoken, &yylval);
	  yychar = YYEMPTY;
	}
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:

  /* Pacify compilers like GCC when the user code never invokes
     YYERROR and the label yyerrorlab therefore never appears in user
     code.  */
  if (/*CONSTCOND*/ 0)
     goto yyerrorlab;

  /* Do not reclaim the symbols of the rule which action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;	/* Each real token shifted decrements this.  */

  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
	{
	  yyn += YYTERROR;
	  if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYTERROR)
	    {
	      yyn = yytable[yyn];
	      if (0 < yyn)
		break;
	    }
	}

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
	YYABORT;


      yydestruct ("Error: popping",
		  yystos[yystate], yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", yystos[yyn], yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;

/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;

#if !defined yyoverflow || YYERROR_VERBOSE
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  /* Fall through.  */
#endif

yyreturn:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule which action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
		  yystos[*yyssp], yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
#if YYERROR_VERBOSE
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
#endif
  /* Make sure YYID is used.  */
  return YYID (yyresult);
}


/* Line 2055 of yacc.c  */
#line 1963 "pdcpars.y"


PRIVATE void p_error(char *s) {
	pars_error(s);
	yyclearin;
}
	

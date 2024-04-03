%{

#define YYDEBUG 1

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */


/* The OpenComal parser */

#define OPENCOMAL_PARSER 1

// #include <stdlib.h>
// #include <string.h>
// #include <stdio.h>

#include "Global.h"
#include "Identifier.h"
#include "Line.h"
#include "Command.h"
#include "AllStatement.h"
#include "Array.h"
#include "Parser.h"

#define yyunion(x,y)	( (*(x)) = (*(y)) )

using namespace opencomal;
using namespace std;

/*
 *
 */
void p_error(const char *msg);

extern int yylex();
extern void yyerror(const char *s);


%}

%union
	{
		ParseItem		*parse_item;
		Command			*command;
		Statement		*statement;
		Expression		*exp;
		LValueExpression	*lval;
		Identifier		*id;
		String			*str;
		ExpressionList		*elist;
		LValueExpressionList	*llist;
		IdentifierList		*idlist;
		int			num;
		External		*external;
		ArrayDescriptor		*dim;
		ArrayDescriptorList	*dimlist;
		Parm			*parm;
		ParmList		*parmlist;
		Dubbel 			dubbel;
    OneDimension *onedim;
		FileDesignator		*file;
		PrintItemList		*plist;
		WhenItemList		*wlist;
		WhenItem		*witem;
		Assignment		*aitem;
		AssignmentList		*alist;
    SubStringExpression *substr_exp;
    SubStringSpec *substr_spec;
		struct { int num1; int num2; } twonum;
	}


%token absSYM
%token acsSYM
%token andSYM
%token andthenSYM
%token appendSYM
%token asnSYM
%token atnSYM
%token autoSYM
%token becminusSYM
%token becomesSYM
%token becplusSYM
%token caseSYM
%token chdirSYM
%token chrSYM
%token closeSYM
%token closedSYM
%token colonSYM
%token commaSYM
%token compileSYM
%token contSYM
%token cosSYM
%token cursorSYM
%token dataSYM
%token degSYM
%token delSYM
%token deleteSYM
%token dimSYM
%token dirSSYM
%token dirSYM
%token divSYM
%token divideSYM
%token doSYM
%token downtoSYM
%token dynamicSYM
%token editSYM
%token elifSYM
%token elseSYM
%token endSYM
%token endcaseSYM
%token endforSYM
%token endfuncSYM
%token endifSYM
%token endloopSYM
%token endmoduleSYM
%token endprocSYM
%token endtrapSYM
%token endwhileSYM
%token enterSYM
%token envSYM
%token eodSYM
%token eofSYM
%token eorSYM
%token eqlSYM
%token errSYM
%token errlineSYM
%token errtextSYM
%token escSYM
%token execSYM
%token exitSYM
%token expSYM
%token exportSYM
%token externalSYM
%token falseSYM
%token fileSYM
%token forSYM
%token fracSYM
%token funcSYM
%token geqSYM
%token getSYM
%token globalSYM
%token gtrSYM
%token handlerSYM
%token ifSYM
%token importSYM
%token inSYM
%token inkeySYM
%token inputSYM
%token intSYM
%token keySYM
%token lenSYM
%token leqSYM
%token letSYM
%token listSYM
%token lnSYM
%token loadSYM
%token localSYM
%token logSYM
%token loopSYM
%token lowerSYM
%token lparenSYM
%token lssSYM
%token minusSYM
%token mkdirSYM
%token modSYM
%token moduleSYM
%token nameSYM
%token neqSYM
%token newSYM
%token nextSYM
%token notSYM
%token nullSYM
%token ofSYM
%token openSYM
%token orSYM
%token ordSYM
%token orthenSYM
%token osSYM
%token otherwiseSYM
%token pageSYM
%token passSYM
%token piSYM
%token plusSYM
%token powerSYM
%token printSYM
%token procSYM
%token quitSYM
%token quitSYM
%token radSYM
%token randomSYM
%token readSYM
%token read_onlySYM
%token refSYM
%token renumSYM
%token renumberSYM
%token repeatSYM
%token restoreSYM
%token retrySYM
%token returnSYM
%token rmdirSYM
%token rndSYM
%token roundSYM
%token rparenSYM
%token runSYM
%token saveSYM
%token scanSYM
%token select_inputSYM
%token select_outputSYM
%token semicolonSYM
%token sgnSYM
%token sinSYM
%token spcSYM
%token sqrSYM
%token staticSYM
%token stepSYM
%token stopSYM
%token strSYM
%token sysSYM
%token syssSYM
%token tanSYM
%token thenSYM
%token timesSYM
%token toSYM
%token traceSYM
%token trapSYM
%token trueSYM
%token unitSSYM
%token unitSYM
%token untilSYM
%token upperSYM
%token useSYM
%token usingSYM
%token valSYM
%token whenSYM
%token whileSYM
%token writeSYM
%token eolnSYM
%token idSYM
%token floatnumSYM
%token intidSYM
%token stringidSYM
%token intnumSYM
%token remSYM
%token stringSYM

%token	<dubbel>	floatnumSYM
%token	<id>		idSYM intidSYM stringidSYM
%token	<num>		intnumSYM
%token	<str>		remSYM stringSYM

%left	andSYM orSYM eorSYM andthenSYM orthenSYM
%left	eqlSYM neqSYM lssSYM gtrSYM leqSYM geqSYM
%left	plusSYM minusSYM
%left	timesSYM divideSYM inSYM divSYM modSYM
%right	powerSYM
%left	USIGN

%type	<twonum>	line_range renumlines autolines
%type	<id>		opt_id numid id opt_id2
%type	<str>		opt_rem opt_filename
%type	<elist>		exp_list
%type	<llist>		lval_list
%type	<exp>		opt_step
%type	<lval>		lvalue numlvalue numlvalue2 strlvalue strlvalue2 opt_numlvalue
%type	<exp>		exp numexp stringexp xid numexp2 stringexp2
%type	<exp>		string_factor
%type	<external>	opt_external
%type	<substr_spec>	substr_spec substr_spec2
%type	<onedim>	dim_ension
%type	<file>		file_designator
%type	<num>		opt_closed opt_read_only relop pr_sep
%type	<num>		todownto nassign sassign assign1 assign2
%type	<num>		array_part
%type	<parmlist>	procfunc_head parmlist import_list
%type	<parm>		parmitem
%type	<plist>		print_list prnum_list prnum_list2 print_list2
%type	<wlist>		when_list when_numlist when_strlist
%type	<witem>		when_numitem when_stritem
%type	<alist>		assign_list 
%type	<aitem>		assign_item
%type	<idlist>	idlist idSYMlist
%type	<dimlist>	local_list
%type	<dim>		local_item dim_ensions opt_dim_ensions dim_item dim_ension_list
%type	<dimlist>	dim_list

%type	<parse_item>	comal_line command list_cmd

%type	<statement>	program_line complex_stat simple_stat complex_1word
%type	<statement>	simple_1word case_stat data_stat elif_stat for_stat
%type	<statement>	func_stat if_stat proc_stat until_stat when_stat
%type	<statement>	while_stat label_stat close_stat del_stat dim_stat
%type	<statement>	exec_stat import_stat input_stat open_stat os_stat
%type	<statement>	print_stat read_stat restore_stat return_stat run_stat
%type	<statement>	select_out_stat stop_stat sys_stat write_stat assign_stat
%type	<statement>	select_in_stat exit_stat trace_stat cursor_stat chdir_stat
%type	<statement>	rmdir_stat mkdir_stat repeat_stat
%type	<statement>	local_stat trap_stat dir_stat unit_stat static_stat
%type	<statement>	module_stat export_stat use_stat
%type	<statement>	opt_simple_stat

%start	a_comal_line

%%

a_comal_line	:	comal_line eolnSYM
			{
				Parser::setParseItem($1);
				YYACCEPT;
			}
		|	error eolnSYM
			{
				p_error("Syntax error");
				yyerrok;
				Parser::setParseItem(0);
				YYACCEPT;
			}
		;
		
comal_line	:	command 
		|	intnumSYM program_line opt_rem
			{
				$$=new(parse_pool) Line($1,$2,$3);

#ifdef COMAL_PARSER_DEBUG
        //std::stringstream buf;
				//$$->list(buf);
				//fprintf(stderr, "Parser debug: %s\n", buf.c_str());
#endif

			}
		|	simple_stat
			{
				$$=$1;
			}
		|	opt_rem
			{
				$$=0;
			}
		;
		
opt_rem		:	remSYM
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
	
		
command		:	quitSYM
			{
				$$=new(parse_pool) QuitCommand();
			}
		|	list_cmd
		|	saveSYM opt_filename
			{
				$$=new(parse_pool) SaveCommand($2);
			}
		|	loadSYM opt_filename
			{
				$$=new(parse_pool) LoadCommand($2);
			}
		|	enterSYM stringSYM
			{
				$$=new(parse_pool) EnterCommand($2);
			}
		|	envSYM opt_id2
			{
				$$=new(parse_pool) EnvCommand($2);
			}
		|	runSYM
			{
				$$=new(parse_pool) RunCommand();
			}
		|	compileSYM stringSYM
			{
				$$=new(parse_pool) CompileCommand($2);
			}
		|	newSYM
			{
				$$=new(parse_pool) NewCommand();
			}
		|	scanSYM
			{
				$$=new(parse_pool) ScanCommand();
			}
		|	autoSYM autolines
			{
				$$=new(parse_pool) AutoCommand($2.num1,$2.num2);
			}
		|	contSYM
			{
				$$=new(parse_pool) ContCommand();
			}
		|	delSYM line_range
			{
				$$=new(parse_pool) DelCommand($2.num1,$2.num2);
			}
		|	editSYM line_range
			{
				$$=new(parse_pool) EditCommand($2.num1,$2.num2);
			}
		|	renum renumlines
			{
				$$=new(parse_pool) RenumberCommand($2.num1,$2.num2);
			}
		;

renum		:	renumSYM
		|	renumberSYM
		;

list_cmd	:	listSYM line_range
			{
				$$=new(parse_pool) ListLinesCommand($2.num1,$2.num2);
			}
		|	listSYM stringSYM
			{
				$$=new(parse_pool) ListLinesCommand($2);
			}
		|	listSYM line_range commaSYM stringSYM
			{
				$$=new(parse_pool) ListLinesCommand($2.num1,$2.num2,$4);
			}
		|	listSYM id
			{
				$$=new(parse_pool) ListIdCommand($2);
			}
		|	listSYM id commaSYM stringSYM
			{
				$$=new(parse_pool) ListIdCommand($2,$4);
			}
		;

line_range	:	/* epsilon */
			{
				$$.num1=0;	$$.num2=COMAL_MAXINT;
			}
		|	intnumSYM
			{
				$$.num1=$1;	$$.num2=$1;
			}
		|	minusSYM intnumSYM
			{
				$$.num1=0;	$$.num2=$2;
			}
		|	intnumSYM minusSYM
			{
				$$.num1=$1;	$$.num2=COMAL_MAXINT;
			}
		|	intnumSYM minusSYM intnumSYM
			{
				$$.num1=$1;	$$.num2=$3;
			}
		;		
		
renumlines	:	intnumSYM
			{
				$$.num1=$1;	$$.num2=10;
			}
		|	intnumSYM commaSYM intnumSYM
			{
				$$.num1=$1;	$$.num2=$3;
			}
		|	commaSYM intnumSYM
			{
				$$.num1=10;	$$.num2=$2;
			}
		|	/* epsilon */
			{
				$$.num1=10;	$$.num2=10;
			}
		;

autolines	:	intnumSYM
			{
				$$.num1=$1;	$$.num2=10;
			}
		|	intnumSYM commaSYM intnumSYM
			{
				$$.num1=$1;	$$.num2=$3;
			}
		|	commaSYM intnumSYM
			{
				//TODO
				//$$.num1=prog_highest_line()+$2;	
				$$.num1=10;
				$$.num2=$2;
			}
		|	/* epsilon */
			{
				//TODO
				//$$.num1=prog_highest_line()+10;	
				$$.num1=10;
				$$.num2=10;
			}
		;
		
program_line	:	complex_stat
		|	simple_stat
		|	/* epsilon */
			{
				$$=0;
			}
		;
		
complex_stat	:	case_stat
		|	data_stat
		|	elif_stat
		|	exit_stat
		|	for_stat
		|	func_stat
		|	if_stat
		|	proc_stat
		|	module_stat
		|	until_stat
		|	when_stat
		|	while_stat
		|	repeat_stat
		|	label_stat
		|	complex_1word
		;
		
simple_stat	:	close_stat
		|	chdir_stat
		|	cursor_stat
		|	del_stat
		|	dim_stat
		|	dir_stat
		|	local_stat
		|	static_stat
		|	exec_stat
		|	export_stat
		|	import_stat
		|	input_stat
		|	mkdir_stat
		|	open_stat
		|	os_stat
		|	print_stat
		|	read_stat
		|	restore_stat
		|	return_stat
		|	rmdir_stat
		|	run_stat
		|	select_out_stat
		|	select_in_stat
		|	stop_stat
		|	sys_stat
		|	trace_stat
		|	trap_stat
		|	unit_stat
		|	use_stat
		|	write_stat
		|	xid
			{
				$$=new(parse_pool) ExecStatement($1);
			}
		|	assign_stat
		|	simple_1word
		;

complex_1word	:	elseSYM
			{
				$$=new(parse_pool) ElseStatement();
			}
		|	endcaseSYM
			{
				$$=new(parse_pool) EndcaseStatement();
			}
		|	endfuncSYM opt_id
			{
				$$=new(parse_pool) EndfuncStatement();
			}
		|	endifSYM
			{
				$$=new(parse_pool) EndifStatement();
			}
		|	loopSYM
			{
				$$=new(parse_pool) LoopStatement();
			}
		|	endloopSYM
			{
				$$=new(parse_pool) EndloopStatement();
			}
		|	endprocSYM opt_id2
			{
				$$=new(parse_pool) EndprocStatement();
			}
		|	endwhileSYM
			{
				$$=new(parse_pool) EndwhileStatement();
			}
		|	endfor opt_numlvalue
			{
				if ($2)
					delete $2;

				$$=new(parse_pool) EndforStatement();
			}
		|	otherwiseSYM
			{
				$$=new(parse_pool) OtherwiseStatement();
			}
		|	repeatSYM
			{
				$$=new(parse_pool) RepeatStatement();
			}
		|	trapSYM
			{
				$$=new(parse_pool) TrapStatement();
			}
		|	handlerSYM
			{
				$$=new(parse_pool) HandlerStatement();
			}
		|	endtrapSYM
			{
				$$=new(parse_pool) EndtrapStatement();
			}
		|	endmoduleSYM opt_id2
			{
				$$=new(parse_pool) EndModuleStatement();
			}
		;

endfor		:	endforSYM
		|	nextSYM
		;

simple_1word	:	nullSYM
			{
				$$=new(parse_pool) NullStatement();
			}
		|	endSYM
			{
				$$=new(parse_pool) EndStatement();
			}
		|	exitSYM
			{
				$$=new(parse_pool) ExitStatement();
			}
		|	pageSYM
			{
				$$=new(parse_pool) PageStatement();
			}
		|	retrySYM
			{
				$$=new(parse_pool) RetryStatement();
			}
		;
		
module_stat	:	moduleSYM idSYM opt_external
			{
				$$=new(parse_pool) ModuleStatement($2,$3);
			}
		;

use_stat	:	useSYM idSYMlist
			{
				$$=new(parse_pool) UseStatement($2);
			}
		;

export_stat	:	exportSYM idlist
			{
				$$=new(parse_pool) ExportStatement($2);
			}
		;

case_stat	:	caseSYM exp opt_of
			{
				$$=new(parse_pool) CaseStatement($2);
			}
		;
		
close_stat	:	closeSYM
			{
				$$=new(parse_pool) CloseStatement();
			}
		|	closeSYM opt_fileS exp_list
			{
				$$=new(parse_pool) CloseStatement($3);
			}
		;

cursor_stat	:	cursorSYM numexp commaSYM numexp
			{
				$$=new(parse_pool) CursorStatement($2,$4);
			}
		;
		
chdir_stat	:	chdirSYM stringexp
			{
				$$=new(parse_pool) ChdirStatement($2);
			}
		;

rmdir_stat	:	rmdirSYM stringexp
			{
				$$=new(parse_pool) RmdirStatement($2);
			}
		;

mkdir_stat	:	mkdirSYM stringexp
			{
				$$=new(parse_pool) MkdirStatement($2);
			}
		;

data_stat	:	dataSYM exp_list
			{
				$$=new(parse_pool) DataStatement($2);
			}
		;

del_stat	:	deleteSYM stringexp
			{
				$$=new(parse_pool) DelStatement($2);
			}
		;

dir_stat	:	dirSYM stringexp
			{
				$$=new(parse_pool) DirStatement();
			}
		|	dirSYM
			{
				$$=new(parse_pool) DirStatement();
			}
		;

unit_stat	:	unitSYM stringexp
			{
				$$=new(parse_pool) UnitStatement($2);
			}
		;

static_stat	:	staticSYM local_list
			{
				$$=new(parse_pool) StaticStatement($2);
			}
		;


local_stat	:	localSYM local_list
			{
				$$=new(parse_pool) LocalStatement($2);
			}
		;

local_list	:	local_list commaSYM local_item
			{
				$$=$1;
				$$->push_back($3);
			}
		|	local_item
			{
				$$=new(parse_pool) ArrayDescriptorList();
				$$->push_back($1);
			}
		;
		
local_item	:	numid opt_dim_ensions
			{
				if ($2) {
					$$=$2;
					$$->setId($1);
				} else
					$$=new(parse_pool) ArrayDescriptor($1);
			}
		|	stringidSYM
			{
				$$=new(parse_pool) ArrayDescriptor($1);
			}
		|	stringidSYM ofSYM numexp
			{
				$$=new(parse_pool) ArrayDescriptor($1,$3);
			}
		|	stringidSYM dim_ensions of numexp
			{
				$$=$2;
				$$->setId($1);
				$$->setStringLen($4);
			}
		|	stringidSYM dim_ensions
			{
				$$=$2;
				$$->setId($1);
			}
		;


dim_stat	:	dimSYM dim_list
			{
				$$=new(parse_pool) DimStatement($2);
			}
		;
		
dim_list	:	dim_list commaSYM dim_item
			{
				$$=$1;
				$$->push_back($3);
			}
		|	dim_item
			{
				$$=new(parse_pool) ArrayDescriptorList();
				$$->push_back($1);
			}
		;
		
dim_item	:	numid dim_ensions
			{
				$$=$2;
				$$->setId($1);
			}
		|	stringidSYM ofSYM numexp
			{
				$$=new(parse_pool) ArrayDescriptor($1, $3);
			}
		|	stringidSYM dim_ensions of numexp
			{
				$$=$2;
				$$->setId($1);
				$$->setStringLen($4);
			}
		|	stringidSYM dim_ensions
			{
				$$=$2;
				$$->setId($1);
			}
		;

of		:	ofSYM
		|	timesSYM
		;

opt_dim_ensions	:	dim_ensions
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
				
dim_ensions	:	lparenSYM dim_ension_list rparenSYM
			{
				$$=$2;
			}
		;
		
dim_ension_list	:	dim_ension_list commaSYM dim_ension
			{
				$$=$1;
				$$->addDimension($3);
			}
		|	dim_ension
			{
				$$=new(parse_pool) ArrayDescriptor($1);
			}
		;
		
dim_ension	:	numexp
			{
				$$=new(parse_pool) SimpleOneDimension($1);
			}
		|	numexp colonSYM numexp
			{
				$$=new(parse_pool) ComplexOneDimension($1,$3);
			}
		|	numexp becminusSYM numexp
			{
				$$=new(parse_pool) ComplexOneDimension($1,new(parse_pool) UnMinusExpression($3));
			}
		;

elif_stat	:	elifSYM numexp opt_then
			{
				$$=new(parse_pool) ElifStatement($2);
			}
		;

exit_stat	:	exitSYM ifwhen numexp
			{
				$$=new(parse_pool) ExitWhenStatement($3);
			}
		;
		
ifwhen		:	ifSYM
		|	whenSYM
		;
		
exec_stat	:	execSYM xid
			{
				$$=new(parse_pool) ExecStatement($2);
			}
		;

for_stat	:	forSYM numlvalue assign1 numexp todownto numexp opt_step opt_do simple_stat
			{
				$$=new(parse_pool) ForNestedStatement($2,$4,$5,$6,$7,$9);
			}
		|	forSYM numlvalue assign1 numexp todownto numexp opt_step opt_do
			{
				$$=new(parse_pool) ForStatement($2,$4,$5,$6,$7);
			}
		;

todownto	:	toSYM
			{
				$$=toSYM;
			}
		|	downtoSYM
			{
				$$=downtoSYM;
			}
		;
		
opt_step		:	stepSYM numexp
			{
				$$=$2;
			}
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
		
func_stat	:	funcSYM id procfunc_head opt_closed opt_external
			{
				$$=new(parse_pool) FuncStatement($2,$3,$4,$5);
			}
		;

if_stat		:	ifSYM numexp opt_then opt_simple_stat
			{
				if ($4)
					$$=new(parse_pool) IfNestedStatement($2,$4);
				else
					$$=new(parse_pool) IfStatement($2);
					
			}
		;
		
import_stat	:	import id colonSYM import_list
			{
				$$=new(parse_pool) ImportStatement($2,$4);
			}
		|	import import_list
			{
				$$=new(parse_pool) ImportStatement(0,$2);
			}
		;

import		:	importSYM
		|	globalSYM
		;
		
import_list	:	import_list commaSYM id array_part
			{
				$$=$1;
				$$->push_back(new(parse_pool) Parm($3,$4));
			}
		|	id array_part
			{
				$$=new(parse_pool) ParmList();
				$$->push_back(new(parse_pool) Parm($1,$2));
			}
		;

input_stat	:	inputSYM file_designator lval_list
			{
				$$=new(parse_pool) InputFileStatement($2,$3);
			}
		|	inputSYM lval_list
			{
				$$=new(parse_pool) InputStatement($2);
			}
		|	inputSYM stringSYM colonSYM lval_list
			{
				$$=new(parse_pool) InputStatement($2,$4);
			}
		;
		
open_stat	:	openSYM fileSYM numexp commaSYM stringexp commaSYM readSYM
			{
				$$=new(parse_pool) OpenReadStatement($3,$5);
			}
		|	openSYM fileSYM numexp commaSYM stringexp commaSYM writeSYM
			{
				$$=new(parse_pool) OpenWriteStatement($3,$5);
			}
		|	openSYM fileSYM numexp commaSYM stringexp commaSYM appendSYM
			{
				$$=new(parse_pool) OpenAppendStatement($3,$5);
			}
		|	openSYM fileSYM numexp commaSYM stringexp commaSYM randomSYM numexp opt_read_only
			{
				$$=new(parse_pool) OpenRandomStatement($3,$5,$8,$9);
			}
		;

os_stat		:	os stringexp
			{
				$$=new(parse_pool) OsStatement($2);
			}
		;

os		:	osSYM
		|	passSYM
		;

print_stat	:	printi
			{
				$$=new(parse_pool) PrintStatement();
			}
		|	printi print_list
			{
				$$=new(parse_pool) PrintStatement($2);
			}
		|	printi usingSYM stringexp colonSYM prnum_list
			{
				$$=new(parse_pool) PrintUsingStatement($3,$5);
			}
		|	printi file_designator print_list
			{
				$$=new(parse_pool) PrintFileStatement($2,$3);
			}
		;
		
printi		:	printSYM
		|	semicolonSYM
		;
		
prnum_list	:	prnum_list2
		|	prnum_list2 pr_sep
			{
				$$=$1;
				$$->back()->setSeparator($2);
			}
		;

prnum_list2	:	prnum_list2 pr_sep numexp
			{
				$$=$1;
				$$->push_back(new(parse_pool) PrintItem($3));
				$$->back()->setSeparator($2);
			}
		|	numexp
			{
				$$=new(parse_pool) PrintItemList();
				$$->push_back(new(parse_pool) PrintItem($1));
			}
		;
		
print_list	:	print_list2
		|	print_list2 pr_sep
			{
				$$=$1;
				$$->back()->setSeparator($2);
			}
		;

print_list2	:	print_list2 pr_sep exp
			{
				$$=$1;
				$$->push_back(new(parse_pool) PrintItem($3));
				$$->back()->setSeparator($2);
			}
		|	exp
			{
				$$=new(parse_pool) PrintItemList();
				$$->push_back(new(parse_pool) PrintItem($1));
			}
		;

pr_sep		:	commaSYM
			{
				$$=commaSYM;
			}
		|	semicolonSYM
			{
				$$=semicolonSYM;
			}
		;
		
proc_stat	:	procSYM idSYM procfunc_head opt_closed opt_external
			{
				$$=new(parse_pool) ProcStatement($2,$3,$4,$5);
			}
		;

read_stat	:	readSYM file_designator lval_list
			{
				$$=new(parse_pool) ReadFileStatement($2,$3);
			}
		|	readSYM lval_list
			{
				$$=new(parse_pool) ReadDataStatement($2);
			}
		;

restore_stat	:	restoreSYM opt_id2
			{
				$$=new(parse_pool) RestoreStatement($2);
			}
		;

return_stat	:	returnSYM
			{
				$$=new(parse_pool) ReturnStatement();
			}
		|	returnSYM exp
			{
				$$=new(parse_pool) ReturnExpressionStatement($2);
			}
		;

run_stat	:	runSYM stringexp
			{
				$$=new(parse_pool) RunStatement($2);
			}
		;		

select_out_stat	:	select_outputSYM stringexp
			{
				$$=new(parse_pool) SelectOutputStatement($2);
			}
		;


select_in_stat	:	select_inputSYM stringexp
			{
				$$=new(parse_pool) SelectInputStatement($2);
			}
		;

stop_stat	:	stopSYM exp
			{
				$$=new(parse_pool) StopExpressionStatement($2);
			}
		|	stopSYM
			{
				$$=new(parse_pool) StopStatement();
			}
		;

sys_stat	:	sysSYM exp_list
			{
				$$=new(parse_pool) SysStatement($2);
			}
		;

until_stat	:	untilSYM numexp
			{
				$$=new(parse_pool) UntilStatement($2);
			}
		;

trace_stat	:	traceSYM idSYM
			{
				if ($2->getName() == "on")
					$$=new(parse_pool) TraceOnStatement();
				else if ($2->getName() == "off")
					$$=new(parse_pool) TraceOffStatement();
				else
					Parser::pars_error("TRACE, on or off please");
			}
		;

trap_stat	:	trapSYM escSYM plusSYM
			{
				$$=new(parse_pool) TrapEscPlusStatement();
			}
		|	trapSYM escSYM minusSYM
			{
				$$=new(parse_pool) TrapEscMinusStatement();
			}
		;		

when_stat	:	whenSYM when_list
			{
				$$=new(parse_pool) WhenStatement($2);
			}
		;

when_list	:	when_numlist
		|	when_strlist
		;
				
when_numlist	:	when_numlist commaSYM when_numitem
			{
				$$=$1;
				$$->push_back($3);
			}
		|	when_numitem
			{
				$$=new(parse_pool) WhenItemList();
				$$->push_back($1);
			}
		;
		
when_numitem	:	relop numexp
			{
				$$=new(parse_pool) WhenItem($1,$2);
			}
		|	numexp
			{
				$$=new(parse_pool) WhenItem(eqlSYM,$1);
			}
		;
				
when_strlist	:	when_strlist commaSYM when_stritem
			{
				$$=$1;
				$$->push_back($3);
			}
		|	when_stritem
			{
				$$=new(parse_pool) WhenItemList();
				$$->push_back($1);
			}
		;
		
when_stritem	:	relop stringexp
			{
				$$=new(parse_pool) WhenItem($1,$2);
			}
		|	stringexp
			{
				$$=new(parse_pool) WhenItem(eqlSYM,$1);
			}
		|	inSYM stringexp
			{
				$$=new(parse_pool) WhenItem(inSYM,$2);
			}
		;
		
relop		:	gtrSYM
			{
				$$=gtrSYM;
			}
		|	lssSYM
			{
				$$=lssSYM;
			}
		|	eqlSYM
			{
				$$=eqlSYM;
			}
		|	neqSYM
			{
				$$=neqSYM;
			}
		|	geqSYM
			{
				$$=geqSYM;
			}
		|	leqSYM
			{
				$$=leqSYM;
			}
		;

while_stat	:	whileSYM numexp opt_do simple_stat
			{
				$$=new(parse_pool) WhileNestedStatement($2,$4);
			}
		|	whileSYM numexp opt_do
			{
				$$=new(parse_pool) WhileStatement($2);
			}
		;

repeat_stat	:	repeatSYM simple_stat untilSYM numexp
			{
				$$=new(parse_pool) RepeatNestedStatement($4,$2);
			}
		;

write_stat	:	writeSYM file_designator exp_list
			{
				$$=new(parse_pool) WriteStatement($2,$3);
			}
		;

assign_stat	:	assign_list
			{
				$$=new(parse_pool) AssignStatement($1);
			}
		;
		
assign_list	:	assign_list semicolonSYM assign_item
			{
				$$=$1;
				$$->push_back($3);
			}
		|	assign_item
			{
				$$=new(parse_pool) AssignmentList();
				$$->push_back($1);
			}
		;
		
assign_item	:	numlvalue nassign numexp
			{
				$$=new(parse_pool) Assignment($1,$2,$3);
			}
		|	strlvalue sassign stringexp
			{
				$$=new(parse_pool) Assignment($1,$2,$3);
			}
		;

nassign		:	assign1
		|	assign2
		;

sassign		:	assign1
		|	becplusSYM
			{
				$$=becplusSYM;
			}
		;
				
assign1		:	eqlSYM
			{
				$$=becomesSYM;
			}
		|	becomesSYM
			{
				$$=becomesSYM;
			}
		;
		
assign2		:	becplusSYM
			{
				$$=becplusSYM;
			}
		|	becminusSYM
			{
				$$=becminusSYM;
			}
		;
		
label_stat	:	idSYM colonSYM
			{
				$$=new(parse_pool) LabelStatement($1);
			}
		;
		
xid		:	idSYM
			{
				$$=new(parse_pool) IdExpression($1);
			}
		|	idSYM lparenSYM exp_list rparenSYM
			{
				$$=new(parse_pool) IdPlusListExpression($1,$3);
			}
		|	idSYM lparenSYM opt_commalist rparenSYM
			{
				$$=new(parse_pool) ArrayExpression($1);
			}
		;

exp		:	numexp
		|	stringexp
		;
				
numexp		:	numexp2
			{
				$$=new(parse_pool) NumExpression($1);
			}
		;
		
numexp2		:	numexp2 eqlSYM numexp2
			{
				$$=new(parse_pool) EqlExpression($1,$3);
			}
		|	numexp2 neqSYM numexp2		
			{
				$$=new(parse_pool) NeqExpression($1,$3);
			}
		|	numexp2 lssSYM numexp2		
			{
				$$=new(parse_pool) LssExpression($1,$3);
			}
		|	numexp2 gtrSYM numexp2		
			{
				$$=new(parse_pool) GtrExpression($1,$3);
			}
		|	numexp2 leqSYM numexp2		
			{
				$$=new(parse_pool) LeqExpression($1,$3);
			}
		|	numexp2 geqSYM numexp2		
			{
				$$=new(parse_pool) GeqExpression($1,$3);
			}
		|	numexp2 andSYM numexp2		
			{
				$$=new(parse_pool) AndExpression($1,$3);
			}
		|	numexp2 andthenSYM numexp2		
			{
				$$=new(parse_pool) AndThenExpression($1,$3);
			}
		|	numexp2 orSYM numexp2		
			{
				$$=new(parse_pool) OrExpression($1,$3);
			}
		|	numexp2 orthenSYM numexp2		
			{
				$$=new(parse_pool) OrThenExpression($1,$3);
			}
		|	numexp2 eorSYM numexp2		
			{
				$$=new(parse_pool) EorExpression($1,$3);
			}
		|	numexp2 plusSYM numexp2		
			{
				$$=new(parse_pool) PlusExpression($1,$3);
			}
		|	numexp2 minusSYM numexp2		
			{
				$$=new(parse_pool) MinusExpression($1,$3);
			}
		|	numexp2 timesSYM numexp2		
			{
				$$=new(parse_pool) TimesExpression($1,$3);
			}
		|	numexp2 divideSYM numexp2		
			{
				$$=new(parse_pool) DivideExpression($1,$3);
			}
		|	numexp2 powerSYM numexp2		
			{
				$$=new(parse_pool) PowerExpression($1,$3);
			}
		|	numexp2 divSYM numexp2		
			{
				$$=new(parse_pool) DivExpression($1,$3);
			}
		|	numexp2 modSYM numexp2		
			{
				$$=new(parse_pool) ModExpression($1,$3);
			}
		|	stringexp2 eqlSYM stringexp2
			{
				$$=new(parse_pool) StringEqlExpression($1,$3);
			}
		|	stringexp2 neqSYM stringexp2
			{
				$$=new(parse_pool) StringNeqExpression($1,$3);
			}
		|	stringexp2 lssSYM stringexp2
			{
				$$=new(parse_pool) StringLssExpression($1,$3);
			}
		|	stringexp2 gtrSYM stringexp2
			{
				$$=new(parse_pool) StringGtrExpression($1,$3);
			}
		|	stringexp2 leqSYM stringexp2
			{
				$$=new(parse_pool) StringLeqExpression($1,$3);
			}
		|	stringexp2 geqSYM stringexp2
			{
				$$=new(parse_pool) StringGeqExpression($1,$3);
			}
		|	stringexp2 inSYM stringexp2
			{
				$$=new(parse_pool) StringInExpression($1,$3);
			}
		|	minusSYM numexp2 %prec USIGN
			{
				$$=new(parse_pool) UnMinusExpression($2);
			}
		|	plusSYM numexp2 %prec USIGN
			{
				$$=new(parse_pool) UnPlusExpression($2);
			}
		|	intnumSYM
			{
				$$=new(parse_pool) IntConstExpression($1);
			}
		|	floatnumSYM
			{
				$$=new(parse_pool) FloatConstExpression($1.num, $1.text);
			}
		|	numlvalue2
			{
				$$=$1; // Prevent type clash
			}
		|	absSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) AbsExpression($3);
			}
		|	acsSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) AcsExpression($3);
			}
		|	asnSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) AsnExpression($3);
			}
		|	atnSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) AtnExpression($3);
			}
		|	cosSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) CosExpression($3);
			}
		|	degSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) DegExpression($3);
			}
		|	eofSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) EofExpression($3);
			}
		|	expSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) ExpExpression($3);
			}
		|	fracSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) FracExpression($3);
			}
		|	intSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) IntExpression($3);
			}
		|	lenSYM lparenSYM stringexp2 rparenSYM
			{
				$$=new(parse_pool) LenExpression($3);
			}
		|	lnSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) LnExpression($3);
			}
		|	logSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) LogExpression($3);
			}
		|	notSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) NotExpression($3);
			}
		|	ordSYM lparenSYM stringexp rparenSYM
			{
				$$=new(parse_pool) OrdExpression($3);
			}
		|	radSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) RadExpression($3);
			}
		|	roundSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) RoundExpression($3);
			}
		|	sgnSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) SgnExpression($3);
			}
		|	sinSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) SinExpression($3);
			}
		|	sqrSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) SqrExpression($3);
			}
		|	tanSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) TanExpression($3);
			}
		|	valSYM lparenSYM stringexp2 rparenSYM
			{
				$$=new(parse_pool) ValExpression($3);
			}
		|	rndSYM
			{
				$$=new(parse_pool) Rnd0Expression();
			}
		|	rndSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) Rnd1Expression($3);
			}
		|	rndSYM lparenSYM numexp2 commaSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) Rnd2Expression($3,$5);
			}
		|	eodSYM
			{
				$$=new(parse_pool) EodExpression();
			}
		|	errSYM
			{
				$$=new(parse_pool) ErrExpression();
			}
		|	errlineSYM
			{
				$$=new(parse_pool) ErrlineExpression();
			}
		|	falseSYM
			{
				$$=new(parse_pool) FalseExpression();
			}
		|	piSYM
			{
				$$=new(parse_pool) PiExpression();
			}
		|	trueSYM
			{
				$$=new(parse_pool) TrueExpression();
			}
		|	sysSYM lparenSYM exp_list rparenSYM
			{
				$$=new(parse_pool) SysExpression($3);
			}
		|	lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) SubExpression($2);
			}
		;

stringexp	:	stringexp2
		;

stringexp2	:	stringexp2 plusSYM string_factor
			{
				$$=new(parse_pool) StringPlusExpression($1,$3);
			}
		|	string_factor
		|	stringexp2 timesSYM numexp2
			{
				$$=new(parse_pool) StringTimesExpression($1,$3);
			}
		;

string_factor	:	strlvalue2
			{
				$$=$1; // Prevent type-clash
			}
		|	string_factor substr_spec
			{
				$$ = new(parse_pool) SubStringExpression($1, $2);
			}
		|	getSYM lparenSYM numexp2 commaSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) GetExpression($3,$5);
			}
		|	chrSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) ChrExpression($3);
			}
		|	dirSSYM
			{
				$$=new(parse_pool) DirExpression();
			}
		|	errtextSYM
			{
				$$=new(parse_pool) ErrtextExpression();
			}
		|	inkeySYM
			{
				$$=new(parse_pool) InkeyExpression(0);
			}
		|	inkeySYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) InkeyExpression($3);
			}
		|	keySYM
			{
				$$=new(parse_pool) KeyExpression();
			}
		|	lowerSYM lparenSYM stringexp2 rparenSYM
			{
				$$=new(parse_pool) LowerExpression($3);
			}
		|	spcSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) SpcExpression($3);
			}
		|	strSYM lparenSYM numexp2 rparenSYM
			{
				$$=new(parse_pool) StrExpression($3);
			}
		|	unitSSYM
			{
				$$=new(parse_pool) UnitExpression();
			}
		|	upperSYM lparenSYM stringexp2 rparenSYM
			{
				$$=new(parse_pool) UpperExpression($3);
			}
		|	stringSYM
			{
				$$=new(parse_pool) StringConstExpression($1);
			}
		|	syssSYM lparenSYM exp_list rparenSYM
			{
				$$=new(parse_pool) SysStringExpression($3);
			}
		|	lparenSYM stringexp2 rparenSYM
			{
				$$=new(parse_pool) SubExpression($2);
			}
		;

substr_spec	:	lparenSYM substr_spec2 rparenSYM
			{
				$$=$2;
			}
		;
		
substr_spec2	:	numexp colonSYM numexp
			{
				$$=new(parse_pool) SubStringSpecTwo($1,$3);
			}
		|	colonSYM numexp
			{
				$$=new(parse_pool) SubStringSpecTwo(0,$2);
			}
		|	numexp colonSYM
			{
				$$=new(parse_pool) SubStringSpecTwo($1,0);
			}
		|	colonSYM numexp colonSYM
			{
				$$=new(parse_pool) SubStringSpecOne($2);
			}
		;
	
opt_numlvalue	:	numlvalue
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
			
opt_id		:	id
		|	/* epsilon */
			{
				$$=NULL;
			}
		;

opt_id2		:	idSYM
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
		
opt_fileS	:	fileSYM
		|	/* epsilon */
		;
				
lval_list	:	lval_list commaSYM lvalue
			{
				$$=$1;
				$$->push_back($3);
			}
		|	lvalue
			{
				$$=new(parse_pool) LValueExpressionList();
				$$->push_back($1);
			}
		;
		
lvalue		:	numlvalue
		|	strlvalue
		;
	
numlvalue	:	numlvalue2
			{
				$$=$1;

				/* TODO
				if (!exp_list_of_nums($1->e.expid.exproot))
					pars_error("Indices of numeric lvalue \"%s\" must be numerics",$1->e.expid.id->id_name);
				*/
			}
		;
			
numlvalue2	:	xid
			{
				$$=(LValueExpression *)$1; // TODO: is this safe?
			}
		|	intidSYM
			{
				$$=new(parse_pool) IdExpression($1);
			}
		|	intidSYM lparenSYM exp_list rparenSYM
			{
				$$=new(parse_pool) IdPlusListExpression($1,$3);
			}
		|	intidSYM lparenSYM opt_commalist rparenSYM
			{
				$$=new(parse_pool) ArrayExpression($1);
			}
		;
		
strlvalue	:	strlvalue2
			{
				$$=$1;

				/* TODO
				if (!exp_list_of_nums($1->e.expsid.exproot))
					pars_error("Indices of string lvalue \"%s\" must be numerics",$1->e.expsid.id->id_name);
				*/
			}
		;
		
strlvalue2	:	stringidSYM
			{
				$$=new(parse_pool) IdExpression($1);
			}
		|	stringidSYM lparenSYM exp_list rparenSYM
			{
				$$=new(parse_pool) IdPlusListExpression($1,$3);
			}
		|	stringidSYM substr_spec
			{
				$$=new(parse_pool) SubStringLValue($1, $2);
			}
		|	stringidSYM lparenSYM exp_list rparenSYM substr_spec
			{
				$$=new(parse_pool) ArraySubStringLValue($1,$3,$5);
			}
		|	stringidSYM lparenSYM opt_commalist rparenSYM
			{
				$$=new(parse_pool) ArrayExpression($1);
			}
		;
		
file_designator	:	fileSYM numexp colonSYM
			{
				$$=new(parse_pool) FileDesignator($2);
			}
		|	fileSYM numexp commaSYM numexp colonSYM
			{
				$$=new(parse_pool) RandomFileDesignator($2,$4);
			}
		;

opt_external	:	externalSYM stringexp
			{
				$$=new(parse_pool) External($2);
			}
		|	dynamicSYM externalSYM stringexp
			{
				$$=new(parse_pool) External(dynamicSYM,$3);
			}
		|	staticSYM externalSYM stringexp
			{
				$$=new(parse_pool) External(staticSYM,$3);
			}
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
		
procfunc_head	:	lparenSYM parmlist rparenSYM
			{
				$$=$2;
			}
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
		
parmlist	:	parmlist commaSYM parmitem
			{
				$$=$1;
				$$->push_back($3);
			}
		|	parmitem
			{
				$$=new(parse_pool) ParmList();
				$$->push_back($1);
			}
		;
		
parmitem	:	id array_part
			{
				$$=new(parse_pool) Parm($1,$2);
			}
		|	refSYM id array_part
			{
				$$=new(parse_pool) RefParm($2,$3);
			}
		|	nameSYM id
			{
				$$=new(parse_pool) NameParm($2);
			}
		|	procSYM idSYM
			{
				$$=new(parse_pool) ProcParm($2);
			}
		|	funcSYM id
			{
				$$=new(parse_pool) FuncParm($2);
			}	
		;
		
array_part	:	lparenSYM opt_commalist rparenSYM 
			{
				$$=1;
			}
		|	/* epsilon */
			{
				$$=0;
			}
		;
		
id		:	numid
		|	stringidSYM
		;
				
numid		:	idSYM
		|	intidSYM
		;

idlist		:	idlist commaSYM id
			{
				$$=$1;
				$$->push_back($3);
			}
		|	id
			{
				$$=new(parse_pool) IdentifierList();
				$$->push_back($1);
			}
		;

idSYMlist	:	idSYMlist commaSYM idSYM
			{
				$$=$1;
				$$->push_back($3);
			}
		|	idSYM
			{
				$$=new(parse_pool) IdentifierList();
				$$->push_back($1);
			}
		;

opt_commalist	:	opt_commalist commaSYM
		|	/* epsilon */
		;

exp_list	:	exp_list commaSYM exp
			{
				$$=$1;
				$$->push_back($3);
			}
		|	exp
			{
				$$=new(parse_pool) ExpressionList();
				$$->push_back($1);
			}
		;
		
opt_simple_stat	:	simple_stat
		|	/* epsilon */
			{
				$$=NULL;
			}
		;

opt_filename	:	stringSYM
		|	/* epsilon */
			{
				$$=NULL;
			}
		;
		
opt_of		:	ofSYM
		|	/* epsilon */
		;

opt_do		:	doSYM
		|	/* epsilon */
		;

opt_then		:	thenSYM
		|	/* epsilon */
		;
		
opt_read_only	:	read_onlySYM
			{
				$$=read_onlySYM;
			}
		|	/* epsilon */
			{
				$$=0;
			}
		;	

opt_closed	:	closedSYM
			{
				$$=closedSYM;
			}
		|	/* epsilon */
			{
				$$=0;
			}
		;	

%%

void yyerror(const char *s) {
	Parser::pars_error(s);
}

void p_error(const char *s) {
	Parser::pars_error(s);
	yyclearin;
}

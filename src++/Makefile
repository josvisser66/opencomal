#
# OpenComal -- a free Comal implementation
#
# This file is part of the OpenComal package.
# (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
#
# The OpenComal package is covered by the GNU General Public
# License. See doc/LICENSE for more information.
#

include Makefile.inc

OBJ=Parser.tab.o Memory.o Object.o Interpreter.o SystemMac.o Identifier.o \
  Stack.o Value.o CString.o Expression.o Lexer.o Misc.o \
	Parser.o lex.yy.o Statement.o Line.o Segment.o Assignment.o \
	Array.o Case.o Parm.o CompilerStack.o Scanner.o Repeat.o Cursor.o Loop.o \
  Program.o For.o

%.o: %.c
		$(CC) -c $(CCOPTS) -o $@ $*.c

%.o: %.cpp
		$(CC) -c $(CCOPTS) -o $@ $*.cpp

target:   check_boost tests

tests:		$(LIBNAME)
		(cd t; make)

lex.yy.c:	Lexer.l
		flex Lexer.l

Parser.tab.c:	Parser.y
		bison -vd Parser.y

lib:	$(LIBNAME)

$(LIBNAME):	$(OBJ)
		ar crs $(LIBNAME) ${OBJ}

r:		clean target

check_boost:	$(BOOST)/include/boost/scoped_ptr.hpp

clean:
		-rm $(OBJ) $(LIBNAME) Parser.tab.c lex.yy.c
		(cd t; make clean)
		make dep

dep:	Parser.tab.c lex.yy.c
		@echo Calculating dependencies...
		@$(CC) -M $(CCOPTS) *.cpp *.c >.dependencies
		@echo Done

include .dependencies

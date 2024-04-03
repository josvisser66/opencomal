#
# OpenComal -- a free Comal implementation
#
# This file is part of the OpenComal package.
# (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
#
# The OpenComal package is covered by the GNU General Public
# License. See doc/LICENSE for more information.
#

include ../Makefile.inc

TESTS=GrandTest.t ScanTest.t SegmentTest.t MiscTest.t ParserTest.t \
      ExpListTest.t LexerTest.t ExpressionTest.t IdTest.t StringTest.t

%.o: %.cpp
		$(CC) -c $(CCOPTS) -I.. -I$(GTEST)/include -o $@ $<

%.q: %.o lib gtest.o TestMain.o
		$(CC) $(CCOPTS) -L$(BOOST)/lib -lboost_system -lboost_filesystem -L.. -l$(LIB) -o $@ gtest.o TestMain.o $<

%.t: %.q
		@echo Running $*...
		@./$*.q >&1 # | tee $@

tests:		clean $(TESTS)

gtest.o:		$(GTEST)/src/gtest-all.cc
		$(CC) -c -I$(GTEST) -I$(GTEST)/include -o $@ $<

lib:
		(cd ..; make lib)

clean:
		@-rm *.q *.o *.t
		@-rm -rf *.q.dSYM
		@make dep

dep:
		@echo Calculation dependencies...
		$(CC) -I.. -I$(GTEST)/include $(CCOPTS) -M *.cpp >.dependencies
		@echo Done

include .dependencies


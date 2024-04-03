#
# OpenComal -- a free Comal implementation
#
# This file is part of the OpenComal package.
# (c) Copyright 1992-2011 Jos Visser <josvisser66@gmail.com>
#
# The OpenComal package is covered by the GNU General Public
# License. See doc/LICENSE for more information.
#

BOOST=/Users/josv/boost/release
GTEST=/Users/josv/gtest/gtest-1.6.0

LIB=OpenComal
LIBNAME=lib$(LIB).a

CC=g++
#CCOPTS=-g -DFLEX -DOPENCOMAL_PARSER_DEBUG -D_GLIBCXX_DEBUG -Werror
CCOPTS=-g -DFLEX -Werror -I$(BOOST)/include

# TODO: Add -Wall

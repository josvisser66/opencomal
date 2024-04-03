//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#include "For.h"

void ForStatement::list(ostream &stream) {
  stream << Lexer::getToken(forSYM) << ' '
         << lvalue << Lexer::getToken(becomesSYM)
         << start << ' ' << Lexer::getToken(todownto)
         << ' ' << finish << ' ';

  if (step != NULL)
    stream << Lexer::getToken(stepSYM) << ' ' << step << ' ';

  stream << Lexer::getToken(doSYM);
}

void ForNestedStatement::list(ostream &stream) {
  ForStatement::list(stream);
  stream << ' ' << stmt;
}

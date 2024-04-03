/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_CURSOR
#define OPENCOMAL_CURSOR

#include "boost/scoped_ptr.hpp"

#include "Statement.h"
#include "Scanner.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class CursorStatement: public Statement {
  scoped_ptr<Expression> x;
  scoped_ptr<Expression> y;

 protected:
  virtual int getSym() const {
    return cursorSYM;
  }

 public:
  CursorStatement(Expression *x, Expression *y) : x(x), y(y) {
  }

  void list(ostream &stream) {
    Statement::list(stream);
    stream << ' ' << x << ", " << y;
  }
};

}  // namespace opencomal

#endif

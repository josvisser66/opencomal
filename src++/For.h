/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_FOR
#define OPENCOMAL_FOR

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class ForStatement : public Statement {
  scoped_ptr<LValueExpression> lvalue;
  scoped_ptr<Expression> start;
  scoped_ptr<Expression> finish;
  scoped_ptr<Expression> step;
  int todownto;

 protected:
  virtual int getSym() const {
    return forSYM;
  }

 public:
  ForStatement(LValueExpression * lvalue, Expression * start,
                     int todownto, Expression * finish,
                     Expression * step)
      : lvalue(lvalue), start(start), finish(finish),
        step(step), todownto(todownto) {
  }

  virtual void list(ostream &stream);
};

/*
 *
 */
class ForNestedStatement: public ForStatement {
  scoped_ptr<Statement> stmt;

 public:
  ForNestedStatement(LValueExpression *lvalue, Expression *start, int todownto,
                     Expression *finish, Expression *step, Statement *stmt)
      : ForStatement(lvalue, start, todownto, finish, step), stmt(stmt) {
  }

  virtual void list(ostream &stream);

  virtual void scan(Scanner *scanner, const Line *line) const {
    stmt->scan(scanner, line);
  }
};


/*
 *
 */
class EndforStatement : public Statement {
 protected:
  virtual int getSym() const {
    return endforSYM;
  }
};

}  // namespace opencomal

#endif

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_IF
#define OPENCOMAL_IF

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class IfStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return ifSYM;
  }

 public:
  IfStatement(Expression *exp): ExpressionStatement(exp) {
  }
};

/*
 *
 */
class IfNestedStatement: public ExpressionStatement {
  scoped_ptr<Statement> stmt;

 protected:
  virtual int getSym() const {
    return ifSYM;
  }

 public:
  IfNestedStatement(Expression *exp, Statement *stmt)
      : ExpressionStatement(exp), stmt(stmt) {
  }

  void scan(Scanner *scanner, const Line *line) const {
    stmt->scan(scanner, line);
  }

  void list(ostream &stream);
};


/*
 *
 */
class ElifStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return elifSYM;
  }

 public:
  ElifStatement(Expression *exp): ExpressionStatement(exp) {
  }
};

/*
 *
 */
class ElseStatement: public Statement {
 protected:
  virtual int getSym() const {
    return elseSYM;
  }
};



/*
 *
 */
class EndifStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endifSYM;
  }
};

}  // namespace opencomal

#endif


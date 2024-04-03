/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_REPEAT
#define OPENCOMAL_REPEAT

#include "boost/scoped_ptr.hpp"

#include "Statement.h"
#include "Scanner.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class RepeatStatement: public Statement {
 protected:
  virtual int getSym() const {
    return repeatSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const {
    scanner->push(line, repeatSYM, untilSYM);
  }

  COMAL_INC_INDENT()
};

/*
 *
 */
class RepeatNestedStatement: public ExpressionStatement {
  scoped_ptr<Statement> stmt;

 protected:
  virtual int getSym() const {
    return repeatSYM;
  }

 public:
  RepeatNestedStatement(Expression *exp, Statement *stmt)
      : ExpressionStatement(exp), stmt(stmt) {
  }

  void list(ostream &stream) const;
};

/*
 *
 */
class UntilStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return untilSYM;
  }

 public:
  UntilStatement(Expression *exp): ExpressionStatement(exp) {
  }

  void scan(Scanner *scanner, const Line *line) const;
  void list(ostream &stream) const;

  COMAL_DEC_INDENT()
};

}  // namespace opencomal

#endif


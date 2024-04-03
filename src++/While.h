/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_WHILE
#define OPENCOMAL_WHILE

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class WhileStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return whileSYM;
  }

 public:
  WhileStatement(Expression *exp): ExpressionStatement(exp) {
  }

  virtual void list(ostream &stream) {
    ExpressionStatement::list(stream);
    stream << ' ' << Lexer::getToken(doSYM);
  }

  virtual void scan(Scanner *scanner, const Line *line) const {
    scanner->push(line, whileSYM, endwhileSYM);
  }

  COMAL_INC_INDENT()
};

/*
 *
 */
class WhileNestedStatement: public ExpressionStatement {
  scoped_ptr<Statement> stmt;

 protected:
  virtual int getSym() const {
    return whileSYM;
  }

 public:
  WhileNestedStatement(Expression *exp, Statement *stmt)
      : ExpressionStatement(exp), stmt(stmt) {
  }

  virtual void list(ostream &stream) {
    ExpressionStatement::list(stream);
    stream << ' ' << Lexer::getToken(doSYM) << ' ' << stmt;
  }

  virtual void scan(Scanner *scanner, const Line *line) const {
    stmt->scan(scanner, line);
  }
};

/*
 *
 */
class EndwhileStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endwhileSYM;
  }

 public:
  virtual void scan(Scanner *scanner, const Line *line) const {
    scanner->check(line, whileSYM, endwhileSYM);
  }

  COMAL_DEC_INDENT()
};

}  // namespace opencomal

#endif

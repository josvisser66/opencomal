/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_LOOP
#define OPENCOMAL_LOOP

#include "Statement.h"
#include "Scanner.h"

namespace opencomal {

/*
 *
 */
class LoopStatement: public Statement {
 protected:
  virtual int getSym() const {
    return loopSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const {
    scanner->push(line, loopSYM, endloopSYM);
  }

  COMAL_INC_INDENT()
};


/*
 *
 */
class ExitStatement: public Statement {
 protected:
  virtual int getSym() const {
    return exitSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const {
    scanner->check_deep(line, exitSYM, loopSYM, endloopSYM);
  }
};


/*
 *
 */
class ExitWhenStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return exitSYM;
  }

 public:
  ExitWhenStatement(Expression *exp): ExpressionStatement(exp) {
  }

  void scan(Scanner *scanner, const Line *line) const {
    scanner->check_deep(line, exitSYM, loopSYM, endloopSYM);
  }

  void list(ostream &stream) {
    Statement::list(stream);
    stream << ' ' << Lexer::getToken(whenSYM) << ' ' << exp;
  }
};


/*
 *
 */
class EndloopStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endloopSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const {
    scanner->check(line, loopSYM, endloopSYM);
  }

  COMAL_DEC_INDENT()
};

}  // namespace opencomal

#endif


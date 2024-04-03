/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_STATEMENT
#define HEADER_STATEMENT

//#include <stdio.h>

#include <list>
#include <sstream>

#include "boost/scoped_ptr.hpp"

#include "Object.h"
#include "MyList.h"
#include "CString.h"
#include "Expression.h"
#include "Global.h"
#include "Parser.h"
#include "System.h"
#include "Runtime.h"
#include "Program.h"

using namespace boost;
using namespace std;

namespace opencomal {

class Scanner;
class Line;

/*
 *
 */
class Statement: public ParseItem {
  friend ostream &operator<<(ostream &stream, const Statement *);

 protected:
  virtual int getSym() const =0;

 public:
  virtual ~Statement() {
  }

  virtual void list(ostream &stream) const {
    stream << Lexer::getToken(getSym());
  }

  void defaultScan(Scanner *scanner, const Line *line) const;

  virtual void scan(Scanner *scanner, const Line *line) const {
  }

  virtual void compile(Scanner *scanner, Program *program) const;

  virtual int indent(int *n) {
    return *n;
  }

  virtual bool allowedInCase() const {
    return false;
  }

  virtual void execute(Runtime *runtime) const {
    // TODO: Make fatal???
    ostringstream stream;

    stream << this;
    system->warning("default execute() called for statement: %s",
                    stream.str().c_str());
  }
};

inline ostream &operator<<(ostream &stream, const Statement *stmt) {
  stmt->list(stream);

  return stream;
}

// Two convenience macros for setting the indent for control structures.

#define COMAL_INC_INDENT() \
  virtual int indent(int *n) { \
    return (*n)++; \
  }

#define COMAL_DEC_INDENT() \
  virtual int indent(int *n) { \
    return --(*n); \
  }

/*
 *
 */
class StatementInstruction: public Instruction {
  const Statement *stmt;

 public:
  StatementInstruction(const Statement *stmt) : stmt(stmt) {
  }

  void list(ostream &stream) const {
    stream << "statement " << stmt;
  }

  void execute(Runtime *runtime) const {
    stmt->execute(runtime);
  }
};


/*
 *
 */
class ExpressionStatement: public Statement {
 protected:
  scoped_ptr<Expression> exp;

  ExpressionStatement(Expression *exp) : exp(exp) {
  }

 public:
  virtual void list(ostream &stream) {
    Statement::list(stream);
    stream << ' ' << exp;  
  }

  virtual void compile(Scanner *scanner, Program *program) const {
    exp->compile(scanner, program);
    program->append(new StatementInstruction(this));
  }
};

/*
 *
 */
class ExpressionListStatement: public Statement {
 protected:
  scoped_ptr<ExpressionList> explist;

  ExpressionListStatement(ExpressionList *explist)
      : explist(explist) {
  }
};


/*
 *
 */
class IdStatement: public Statement {
 protected:
  Identifier *id;

  IdStatement(Identifier *id) : id(id) {
  }
};

}  // namespace opencomal

#endif


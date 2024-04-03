/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_CASE
#define OPENCOMAL_CASE

#include "boost/scoped_ptr.hpp"

#include "Statement.h"
#include "Scanner.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class CaseStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return caseSYM;
  }

 public:
  CaseStatement(Expression *exp) : ExpressionStatement(exp) {
  }

  void scan(Scanner *scanner, const Line *line) const { 
    scanner->push(line,caseSYM,whenSYM); 
  }

  void list(ostream &stream);

  COMAL_INC_INDENT()
};

/*
 *
 */
class WhenItem: public PooledObject {
  int op;
  scoped_ptr<Expression> exp;

 public:
  WhenItem(int op, Expression *exp) : op(op), exp(exp) {
  }

  void list(ostream &stream);
};

/*
 *
 */
typedef std::list<WhenItem *, PoolAllocator<WhenItem *, ReturnParsePool> > WhenItemListBase;

class WhenItemList: public PooledObject, public WhenItemListBase {
 public:
  ~WhenItemList() {
    list_delete_values<WhenItemList>(this);
  }

  void list(ostream &stream) {
    list_join<WhenItemList, const char *>(stream, this, ", ");
  }
};

/*
 *
 */
class WhenStatement: public Statement {
  using Statement::list;

  scoped_ptr<WhenItemList> wlist;

 protected:
  virtual int getSym() const {
    return whenSYM;
  }

 public:
  WhenStatement(WhenItemList *wlist) : wlist(wlist) {
  }

  void scan(Scanner *scanner, const Line *line) const;
  void list(ostream &stream) const;

  virtual int indent(int *n) {
    return (*n) - 1;
  }

  virtual bool allowedInCase() const {
    return true;
  }
};

/*
 *
 */
class OtherwiseStatement: public Statement {
 protected:
  virtual int getSym() const {
    return otherwiseSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const;

  int indent(int *n) {
    return (*n)-1;
  }
};


/*
 *
 */
class EndcaseStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endcaseSYM;
  }

 public:
  void scan(Scanner *scanner, const Line *line) const;

  COMAL_DEC_INDENT()
};

}  // namespace opencomal

#endif


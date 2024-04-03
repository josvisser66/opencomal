/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_READDATA
#define OPENCOMAL_READDATA

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class ReadDataStatement: public Statement {
  scoped_ptr<LValueExpressionList> llist;

 protected:
  virtual int getSym() const {
    return readSYM;
  }

 public:
  ReadDataStatement(LValueExpressionList *llist) : llist(llist) {
  }
};

/*
 *
 */
class RestoreStatement: public IdStatement {
 protected:
  virtual int getSym() const {
    return restoreSYM;
  }

 public:
  RestoreStatement(Identifier *id) : IdStatement(id) {
  }

  void list(ostream &stream) {
    Statement::list(stream);

    if (id != NULL)
      stream << ' ' << id;
  }
};

/*
 *
 */
class LabelStatement: public IdStatement {
 protected:
  virtual int getSym() const {
    return 0;
  }

 public:
  LabelStatement(Identifier *id) : IdStatement(id) {
  }

  void list(ostream &stream) {
    stream << id << ':';
  }
};

/*
 *
 */
class DataStatement: public ExpressionListStatement {
 protected:
  virtual int getSym() const {
    return dataSYM;
  }

 public:
  DataStatement(ExpressionList *explist) : ExpressionListStatement(explist) {
  }
};

}  // namespace opencomal

#endif


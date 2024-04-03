/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_OPEN
#define OPENCOMAL_OPEN

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class OpenStatement: public Statement {
 protected:
  scoped_ptr<Expression> filenum;
  scoped_ptr<Expression> filename;

  virtual int getSym() const {
    return openSYM;
  }


 public:
  OpenStatement(Expression *filenum, Expression *filename)
      : filenum(filenum), filename(filename) {
  }
};

/*
 *
 */
class OpenReadStatement: public OpenStatement {
 public:
  OpenReadStatement(Expression *filenum, Expression *filename)
      : OpenStatement(filenum, filename) {
  }
};

/*
 *
 */
class OpenWriteStatement: public OpenStatement {
 public:
  OpenWriteStatement(Expression *filenum, Expression *filename)
      : OpenStatement(filenum, filename) {
  }
};

/*
 *
 */
class OpenAppendStatement: public OpenStatement {
 public:
  OpenAppendStatement(Expression *filenum, Expression *filename)
      : OpenStatement(filenum, filename) {
  }
};

/*
 *
 */
class OpenRandomStatement: public OpenStatement {
  scoped_ptr<Expression> reclen;
  int read_only;

 public:
  OpenRandomStatement(Expression *filenum, Expression *filename,
                      Expression *reclen, int read_only)
      : OpenStatement(filenum, filename), reclen(reclen),
        read_only(read_only) {
  }
};

/*
 *
 */
class CloseStatement: public Statement {
  scoped_ptr<ExpressionList> explist;

 protected:
  virtual int getSym() const {
    return closeSYM;
  }

 public:
  CloseStatement() {
  }

  CloseStatement(ExpressionList *explist) : explist(explist) {
  }
};

}  // namespace opencomal

#endif


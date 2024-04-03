/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_PRINT
#define OPENCOMAL_PRINT

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class PrintItem: public PooledObject {
  scoped_ptr<Expression> exp;
  int separator;

 public:
  PrintItem(Expression *exp, int separator)
      : exp(exp), separator(separator) {
  }

  PrintItem(Expression *exp)
      : exp(exp), separator(0) {
  }
  void setSeparator(int sep) {
    separator=sep;
  }

  void list(ostream &stream);
};


/*
 *
 */
typedef std::list<PrintItem *, PoolAllocator<PrintItem *, ReturnParsePool> > PrintItemListBase;

class PrintItemList: public PooledObject, public PrintItemListBase {
 public:
  ~PrintItemList() {
    list_delete_values<PrintItemList>(this);
  }

  void list(ostream &stream);
};

/*
 *
 */
class PrintStatement: public Statement {
 protected:
  scoped_ptr<PrintItemList> plist;

 protected:
  virtual int getSym() const {
    return printSYM;
  }

 public:
  PrintStatement() {
  }

  PrintStatement(PrintItemList *plist) : plist(plist) {
  };

  void list(ostream &stream);
};

/*
 *
 */
class PrintUsingStatement: public PrintStatement {
  scoped_ptr<Expression> pattern;

 public:
  PrintUsingStatement(Expression *pattern, PrintItemList *plist)
      : PrintStatement(plist), pattern(pattern) {
  }
};

}  // namespace opencomal

#endif


/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_SUBROUTINE
#define OPENCOMAL_SUBROUTINE

#include "boost/scoped_ptr.hpp"

#include "Statement.h"
#include "Parm.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class External: public PooledObject {
  int dynamic;
  scoped_ptr<Expression> filename;
 public:
  External(Expression *filename)
      : dynamic(0), filename(filename) {
  }

  External(int dynamic, Expression *filename)
      : dynamic(dynamic), filename(filename) {
  }
};

/*
 *
 */
class SubroutineStatement: public Statement {
 protected:
  Identifier *id;
  scoped_ptr<ParmList> parmlist;
  int closed;
  scoped_ptr<External> ext;

 public:
  SubroutineStatement(Identifier *id, ParmList *parmlist, int closed, External *ext)
      : id(id), parmlist(parmlist), closed(closed), ext(ext)  {
  }
};

/*
 *
 */
class FuncStatement: public SubroutineStatement {
 protected:
  virtual int getSym() const {
    return funcSYM;
  }

 public:
  FuncStatement(Identifier *id, ParmList *parmlist, int closed, External *ext)
      : SubroutineStatement(id, parmlist, closed, ext) {
  }
};

/*
 *
 */
class ProcStatement: public SubroutineStatement {
 protected:
  virtual int getSym() const {
    return procSYM;
  }

 public:
  ProcStatement(Identifier *id, ParmList *parmlist, int closed, External *ext)
      : SubroutineStatement(id, parmlist, closed, ext) {
  }
};



/*
 *
 */
class EndfuncStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endfuncSYM;
  }
};

/*
 *
 */
class EndprocStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endprocSYM;
  }
};

}  // namespace opencomal

#endif


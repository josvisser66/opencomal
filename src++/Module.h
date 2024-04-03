/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_MODULE
#define OPENCOMAL_MODULE

#include "boost/scoped_ptr.hpp"

#include "Statement.h"
#include "Subroutine.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
class ModuleStatement: public Statement {
  Identifier *id;
  scoped_ptr<External> ext;

 protected:
  virtual int getSym() const {
    return moduleSYM;
  }

 public:
  ModuleStatement(Identifier *id, External *ext) : id(id), ext(ext) {
  }
};

/*
 *
 */
class ExportStatement: public Statement {
  scoped_ptr<IdentifierList> idlist;

 protected:
  virtual int getSym() const {
    return exportSYM;
  }

 public:
  ExportStatement(IdentifierList *idlist) : idlist(idlist) { 
  }
};


/*
 *
 */
class EndModuleStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endmoduleSYM;
  }
};

/*
 *
 */
class UseStatement: public Statement {
  scoped_ptr<IdentifierList> idlist;

 protected:
  virtual int getSym() const {
    return useSYM;
  }

 public:
  UseStatement(IdentifierList *idlist) : idlist(idlist) {
  }
};

}  // namespace opencomal

#endif


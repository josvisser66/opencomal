/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_TRAP
#define OPENCOMAL_TRAP

#include "Statement.h"

namespace opencomal {

/*
 *
 */
class TrapEscPlusStatement: public Statement {
 protected:
  virtual int getSym() const {
    return trapSYM;
  }
};

/*
 *
 */
class TrapEscMinusStatement: public Statement {
 protected:
  virtual int getSym() const {
    return trapSYM;
  }
};


/*
 *
 */
class TrapStatement: public Statement {
 protected:
  virtual int getSym() const {
    return trapSYM;
  }
};

/*
 *
 */
class HandlerStatement: public Statement {
 protected:
  virtual int getSym() const {
    return handlerSYM;
  }
};

/*
 *
 */
class RetryStatement: public Statement {
 protected:
  virtual int getSym() const {
    return retrySYM;
  }
};


/*
 *
 */
class EndtrapStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endtrapSYM;
  }
};

}  // namespace opencomal

#endif


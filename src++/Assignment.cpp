/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Assignment.h"

namespace opencomal {

/*
 *
 */
void Assignment::list(ostream &stream) {
  stream << lvalue << Lexer::getToken(op) << rvalue;
}

}  // namespace opencomal

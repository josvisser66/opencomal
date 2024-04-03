/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Array.h"

namespace opencomal {

/*
 *
 */
void ArrayDescriptor::list(ostream &stream) {
  bool first = true;

  stream << id << '(';

  for (std::vector<OneDimension *>::iterator walk = dim.begin();
       walk != dim.end(); ++walk) {
    if (!first)
      stream << ',';

    (*walk)->list(stream);
    first = false;
  }

  stream << ')';

  if (stringlen != NULL)
    stream << ' ' << Lexer::getToken(ofSYM) << ' ' << stringlen;
}

}  // namespace opencomal

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <stdio.h>

#include "Value.h"

namespace opencomal {

/*
 *
 */
void IntValue::list(ostream &stream) {
  stream << value;
}

/*
 *
 */
void FloatValue::list(ostream &stream) {
  stream << value;
}

/*
 *
 */
void StringValue::list(ostream &stream) {
  stream << value->getValue();
}

}  // namespace opencomal

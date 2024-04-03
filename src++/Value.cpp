/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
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

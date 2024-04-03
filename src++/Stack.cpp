/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <assert.h>

#include "Stack.h"
#include "Value.h"
#include "System.h"
#include "Interpreter.h"

namespace opencomal {

/*
 *
 */
void *StackElement::operator new(size_t size, Stack *stack) {
  void *p = new char[size];

  stack->push((StackElement *)p);

  return p;
}

/*
 *
 */
void Stack::dump() {
  interpreter->debug("Dump of stack %p",this);

  IterableStack<StackElement *>::const_iterator walk = iterator_top();
  int n = 0;

  while (walk != bottom()) {
    stringstream buf;

    buf << n << ": " << *walk;
    interpreter->debug(buf.str().c_str());
    --n;
  }
}

}  // namespace opencomal

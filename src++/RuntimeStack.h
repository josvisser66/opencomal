//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#ifndef OPENCOMAL_HEADER_RUNTIME_STACK
#define OPENCOMAL_HEADER_RUNTIME_STACK

#include "Object"
#include "IterableStack.h"

namespace opencomal {

// Forward declaration
class RuntimeStack;

class RuntimeStackElement: public Object {
 public:
  void *operator new(size_t size, Stack *stack);
};

class Stack {
  IterableStack<StackElement *> stk;

 public:
  Runtime Stack() {
  }
};

}  // namespace opencomal

#endif  // OPENCOMAL_HEADER_RUNTIME_STACK

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_STACK
#define HEADER_STACK

#include <stdlib.h>

#include <sstream>

#include "Object.h"
#include "IterableStack.h"
#include "Types.h"

namespace opencomal {

// Forward declaration
class Stack;

class StackElement: public Object {
  friend class Stack;

 public:
  void *operator new(size_t size, Stack *stack);

  // virtual StringBuffer *list(StringBuffer *buf) =0;
  virtual DataType getType() =0;
};

class Stack: public IterableStack<StackElement *> {
  static bool debug;

 public:
  StackElement *peek() {
    return top();
  }

  StackElement *peek2() {
    const_iterator iter=iterator_top();

    ++iter;

    return *iter;
  }

  void dump();
};

}  // namespace opencomal

#endif


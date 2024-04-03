/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "System.h"
#include "CompilerStack.h"

namespace opencomal {

/**
 *
 */
bool CompilerStack::pop(const Line **line, int *open_sym, int *close_sym) {
  if (peek(line, open_sym, close_sym)) {
    pop();

    return true;
  }

  return false;
}

/**
 *
 */
bool CompilerStack::peek(const Line **line, int *open_sym, int *close_sym) {
  if (empty())
    return false;

  return (top()).assign(line, open_sym, close_sym);
}

}  // namespace opencomal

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
#include <stdarg.h>

#include "Interpreter.h"

namespace opencomal {

Interpreter *interpreter = new Interpreter();

/*
 * Issue a debug message through the interpreter
 */
void Interpreter::debug(const char *msg, ...) {
  char buf[160];
  va_list ap;
  
  va_start(ap, msg);
  vsprintf(buf, msg, ap);
  va_end(ap);
  puts(buf);
}

}  // namespace opencomal

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_INTERPRETER
#define HEADER_INTERPRETER

#include "Memory.h"

namespace opencomal {

class Interpreter {
  bool debugFlag;
  MemoryPool run_pool;

 public:
  Interpreter() {
  }

  void debug(const char *msg, ...);

  bool getDebug() {
    return debugFlag;
  }

  void setDebug(bool flag) {
    debugFlag=flag;
  }

  MemoryPool *getRunPool() {
    return &run_pool;
  }
};

extern Interpreter *interpreter;

}  // namespace opencomal

#endif


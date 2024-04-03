/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SCANNER
#define HEADER_SCANNER

#include <string>

#include "Line.h"
#include "Segment.h"
#include "CompilerStack.h"

using namespace std;

namespace opencomal {

class Scanner {
  CompilerStack stk;
  const Line *errorLine;
  string errorMessage;

 public:
  Scanner() { 
    errorLine = NULL; 
  }

  void scan(Segment *seg);

  void setError(const Line *line, int open_sym, int close_sym);
  void setError(const Line *line, const char *msg);

  bool getError() {
    return errorLine != NULL;
  }

  const Line *getErrorLine() {
    return errorLine;
  }

  string getErrorMessage() {
    return errorMessage;
  }

  void push(const Line *line, int open_sym, int close_sym) {
    stk.push(line,open_sym,close_sym);
  }

  bool pop(const Line **line, int *open_sym, int *close_sym) {
    return stk.pop(line,open_sym,close_sym);
  }

  bool peek(const Line **line, int *open_sym, int *close_sym) {
    return stk.peek(line,open_sym,close_sym);
  }

  void giveError();
  void check(const Line *line, int open_sym, int close_sym);
  void check_deep(const Line *line, int sym, int open_sym, int close_sym);
};

}  // namespace opencomal

#endif

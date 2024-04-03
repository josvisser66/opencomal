/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_COMPILERSTACK
#define HEADER_COMPILERSTACK

#include "IterableStack.h"
#include "Line.h"

namespace opencomal {

class CompilerStackEntry {
	friend class Scanner;

	int open_sym;
	int close_sym;
	const Line *line;

 public:
  CompilerStackEntry(const Line *line, int open_sym, int close_sym) {
    this->line = line;
    this->open_sym = open_sym;
    this->close_sym = close_sym;
  }

  bool assign(const Line **line, int *open_sym, int *close_sym) {
    *line = this->line;
    *open_sym = this->open_sym;
    *close_sym = this->close_sym;

    return true;
  }
};

class CompilerStack: public IterableStack<CompilerStackEntry> {
  using std::stack<CompilerStackEntry>::push;
  using std::stack<CompilerStackEntry>::pop;

public:
	void push(const Line *line, int open_sym, int close_sym) {
    push(CompilerStackEntry(line, open_sym, close_sym));
  }

	bool pop(const Line **line, int *close_sym, int *close_sym);
	bool peek(const Line **line, int *open_sym, int *close_sym);
  bool find(const Line **line, int open_sym, int close_sym);
};

}  // namespace opencomal

#endif  // HEADER_COMPILERSTACK


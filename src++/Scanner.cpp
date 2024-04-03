/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <iostream>

#include "Scanner.h"

using namespace std;

namespace opencomal {

/*
 *
 */
void Scanner::scan(Segment *seg) {
	seg->scan(this);

	if (!getError() && stk.size()>0) {
    printf("Stack size is %ld\n", stk.size());
		setError(seg->getLastLine(), "Open control structures at the end of the program");
  }
}

/*
 *
 */
void Scanner::giveError() {
  if (!getError())
    return;

  std::stringstream buf;

  buf << "Scanner error: " << errorMessage << endl
      << "at line: " << errorLine << endl << endl;
  system->warning("%s", buf.str().c_str());
}

/*
 *
 */
void Scanner::check(const Line *line, int expect_open_sym, int expect_close_sym) {
	int open_sym, close_sym;
	const Line *line2;
  bool b = pop(&line2, &open_sym, &close_sym);

	if (!b || open_sym != expect_open_sym)
		setError(line, close_sym, expect_close_sym);
}

/*
 *
 */
void Scanner::check_deep(const Line *line, int sym, int expect_open_sym,
                         int expect_close_sym) {
  cout << "Check deep for " << line << endl;
  if (!stk.empty()) {
    IterableStack<CompilerStackEntry>::const_iterator iter = stk.iterator_top();

    while (iter != stk.bottom()) {
      if (iter->open_sym == expect_open_sym && iter->close_sym == expect_close_sym)
        return;

      ++iter;
    }
  }

  errorLine = line;
  errorMessage.clear();
  errorMessage.append(Lexer::getToken(sym)).append(" not allowed here");
}

/*
 *
 */
void Scanner::setError(const Line *line, const char *msg) {
	errorLine = line;
	errorMessage = msg;
}

/*
 *
 */
void Scanner::setError(const Line *line, int close_sym, int expect_close_sym) {
	errorLine=line;
  errorMessage.clear();
  errorMessage.append(Lexer::getToken(close_sym)).append(" not allowed here.");
	
	if (expect_close_sym != 0)
		errorMessage.append(" Expected ").append(Lexer::getToken(expect_close_sym));
}

}  // namespace opencomal

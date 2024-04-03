/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_LINE
#define HEADER_LINE

#include <sstream>

#include "boost/scoped_ptr.hpp"

#include "Parser.h"
#include "Types.h"
#include "CString.h"
#include "Statement.h"
#include "Program.h"

using namespace boost;
using namespace std;

namespace opencomal {

class Scanner;

/*
 *
 */
class Line: public ParseItem {
  friend ostream &operator<<(ostream &stream, const Line *);

  int number;
  Statement *stmt;
  scoped_ptr<String> comment;
  int m_indent;

 public:
  Line(int number, Statement *stmt, String *comment);

  ~Line() {
    delete stmt;
  }

  int getLineNumber() const {
    return number;
  }

  const Statement *getStatement() const {
    return stmt;
  }

  void scan(Scanner *scanner) const;
  void compile(Scanner *scanner, Program *program) const;
  void indent(int *n);
  void list(ostream &stream) const;
};

inline ostream &operator<<(ostream &stream, const Line *line) {
  line->list(stream);

  return stream;
}

}  // namespace opencomal

#endif

//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#include "boost/format.hpp"

#include "Line.h"
#include "Scanner.h"
#include "Instruction.h"

using namespace boost;

namespace opencomal {

/*
 *
 */
Line::Line(int number, Statement *stmt, String *comment)
    : number(number), stmt(stmt), comment(comment), m_indent(0) {
}

/*
 *
 */
void Line::list(ostream &stream) const {
  int i;

  if (number > 0)
    stream << format("%6d") % number << ' ';

  for (int i = 0; i < m_indent; i++)
    stream << "  ";

  if (stmt != NULL)
    stream << stmt;

  if (comment != NULL) {
    if (stmt != NULL)
      stream << ' ';

    stream << "//" << comment;
  }
}

/*
 *
 */
void Line::indent(int *n) {
  if (stmt != NULL)
    m_indent = stmt->indent(n);
  else
    m_indent = *n;
}

/*
 *
 */
void Line::scan(Scanner *scanner) const { 
  if (stmt != NULL) {
    stmt->defaultScan(scanner, this);

    if (!scanner->getError())
      stmt->scan(scanner, this);
  }
}

/*
 *
 */
class LineInstruction: public Instruction {
  const Line *line;

 public:
  LineInstruction(const Line *line) : line(line) {
  }

  virtual void execute(Runtime *runtime) const {
  }

  virtual void list(ostream &stream) const {
    stream << "line " << line->getLineNumber();
  }
};

/*
 *
 */
void Line::compile(Scanner *scanner, Program *program) const {
  if (stmt == NULL)
    return;

  program->append(new LineInstruction(this));
  stmt->compile(scanner, program);
}

}  // namespace opencomal

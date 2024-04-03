/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "AllStatement.h"
#include "Instruction.h"

namespace opencomal {

/*
 *
 */
void Statement::defaultScan(Scanner *scanner, const Line *line) const {
	const Line *line2;
	int sym1, sym2;

	if (scanner->peek(&line2, &sym1, &sym2))
	  if (sym1 == caseSYM && !allowedInCase())
		  scanner->setError(line, "Statement not allowed here (in CASE but before first WHEN)");
}

// ------------------------------------------------------------------------
// Print statement
// ------------------------------------------------------------------------

/*
 *
 */
void PrintStatement::list(ostream &stream) {
	Statement::list(stream);

	if (plist)
    stream << ' ' << plist;
}

/*
 *
 */
void PrintItem::list(ostream &stream) {
  stream << exp;

	if (separator)
    stream << Lexer::getToken(separator);
}

/*
 *
 */
void PrintItemList::list(ostream &stream) {
	for (iterator iter=begin(); iter!=end(); iter++)
		(*iter)->list(stream);
}

// ------------------------------------------------------------------------
// If statements
// ------------------------------------------------------------------------

/*
 *
 */
void IfNestedStatement::list(ostream &stream) {
	Statement::list(stream);
  stream << ' ' << exp << ' ' << Lexer::getToken(thenSYM) << ' ' << stmt;
}

// ------------------------------------------------------------------------
// Compiler
// ------------------------------------------------------------------------


/*
 *
 */
void Statement::compile(Scanner *scanner, Program *program) const {
  program->append(new StatementInstruction(this));
}

}  // namespace opencomal

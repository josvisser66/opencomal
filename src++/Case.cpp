/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Case.h"

namespace opencomal {

/*
 *
 */
void WhenItem::list(ostream &stream) {
	if (op && op!=eqlSYM)
		stream << Lexer::getToken(op);

  stream << exp;
}

/*
 *
 */
void WhenStatement::scan(Scanner *scanner, const Line *line) const {
	int sym1, sym2;
	const Line *line2;

	if (scanner->peek(&line2, &sym1, &sym2)) {
	  if (sym1 == caseSYM) {
		  scanner->pop(&line2, &sym1, &sym2);
		  scanner->push(line, whenSYM, whenSYM);
	  } else if (sym1 != whenSYM)
		  scanner->setError(line, whenSYM, sym2);
  } else
    scanner->setError(line, whenSYM, 0);
}

/*
 *
 */
void OtherwiseStatement::scan(Scanner *scanner, const Line *line) const {
	int sym1,sym2;
	const Line *line2;

	scanner->pop(&line2,&sym1,&sym2);

	if (sym1!=whenSYM)
		scanner->setError(line,otherwiseSYM,sym2);
	else
		scanner->push(line,otherwiseSYM,endcaseSYM);
}

/*
 *
 */
void EndcaseStatement::scan(Scanner *scanner, const Line *line) const {
	int sym1,sym2;
	const Line *line2;

	scanner->pop(&line2,&sym1,&sym2);

	if (sym1!=whenSYM && sym1!=otherwiseSYM)
		scanner->setError(line,endcaseSYM,sym2);
}

/*
 *
 */
void CaseStatement::list(ostream &stream) {
	Statement::list(stream);
  stream << ' ' << exp << ' ' << Lexer::getToken(ofSYM);
}

/*
 *
 */
void WhenStatement::list(ostream &stream) const {
	Statement::list(stream);
  stream << ' ';
  wlist->list(stream);
}

}  // namespace opencomal

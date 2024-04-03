/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Repeat.h"

namespace opencomal {

/*
 *
 */
void UntilStatement::list(ostream &stream) const {
	Statement::list(stream);
  stream << ' ' << exp;
}

/*
 *
 */
void RepeatNestedStatement::list(ostream &stream) const {
  stream << Lexer::getToken(repeatSYM) << ' ';
  Statement::list(stream);
  stream << ' ' << exp;
}

/*
 *
 */
void UntilStatement::scan(Scanner *scanner, const Line *line) const {
  scanner->check(line, repeatSYM, untilSYM);
}

}  // namespace opencomal

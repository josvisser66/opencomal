/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Parm.h"

namespace opencomal {

/*
 *
 */
void Parm::list(ostream &stream, int token) {
	if (token)
    stream << Lexer::getToken(token) << ' ';
    
  stream << id;
}

}  // namespace opencomal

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

#include "Program.h"

using namespace boost;

namespace opencomal {

void Program::list(ostream &stream) const {
  std::vector<const Instruction *>::const_iterator walk;
  int n = 0;

  for (n = 0, walk = program.begin(); walk != program.end(); ++walk, ++n)
    stream << format("%6d") % n << ": " << *walk << endl;
}

}  // namespace opencomal

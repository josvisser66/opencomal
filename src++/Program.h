//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#ifndef OPENCOMAL_HEADER_PROGRAM
#define OPENCOMAL_HEADER_PROGRAM

#include <vector>

#include "Instruction.h"
#include "MyList.h"

namespace opencomal {

class Program {
  std::vector<const Instruction *> program;

 public:
  Program *append(const Instruction *instruction) {
    program.push_back(instruction);

    return this;
  }

  ~Program() {
    list_delete_values<std::vector<const Instruction *> >(&program);
  }

  int getPc() {
    return program.size();
  }

  void list(ostream &stream) const;
};

}  // namespace opencomal

#endif  // OPENCOMAL_HEADER_PROGRAM

//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#ifndef OPENCOMAL_HEADER_INSTRUCTION
#define OPENCOMAL_HEADER_INSTRUCTION

#include <sstream>

#include "Runtime.h"

using namespace std;

namespace opencomal {

/*
 *
 */
class Instruction {
 friend ostream &operator<<(ostream &stream, const Instruction *instr);

 public:
  virtual ~Instruction() {
  }

  virtual void execute(Runtime *runtime) const =0;
  virtual void list(ostream &stream) const =0;
};

inline ostream &operator<<(ostream &stream, const Instruction *instr) {
  instr->list(stream);

  return stream;
}

/*
 *
 */
class GotoInstruction: public Instruction {
  int new_pc;

 public:
  GotoInstruction(int new_pc) : new_pc(new_pc) {
  }

  virtual void list(ostream &stream) const {
    stream << "goto " << new_pc;
  }

  void setPc(int new_pc) {
    this->new_pc = new_pc;
  }

  virtual void execute(Runtime *runtime) const {
    runtime->setPc(new_pc);
  }
};

}  // namespace opencomal

#endif  // OPENCOMAL_HEADER_INSTRUCTION

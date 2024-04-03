//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#ifndef OPENCOMAL_HEADER_RUNTIME
#define OPENCOMAL_HEADER_RUNTIME

namespace opencomal {

class Runtime {
  int pc;

 public:
  Runtime() : pc(0) {
  }

  void setPc(int new_pc) {
    pc = new_pc;
  }
};

}  // namespace opencomal

#endif  // OPENCOMAL_HEADER_RUNTIME

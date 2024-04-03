/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2011 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_IDENTIFIER_H_
#define OPENCOMAL_IDENTIFIER_H_

#include <iostream>
#include <string>

#include "boost/utility.hpp"

#include "Memory.h"
#include "Types.h"

using namespace boost;
using namespace std;

namespace opencomal {

/*
 * Base class of the identifiers used in the Comal program
 */
class Identifier : noncopyable {
  string id_;

  static Identifier *create(const string &name);

 protected:
  Identifier(const string &name) : id_(name) {
  }

public:
  virtual DataType getType() =0;

  static Identifier *search(const string &name);

  const string &getName() const {
    return id_;
  }
};

/*
 * Encapsulates an integer identifier (e.g. a#)
 */
class IntIdentifier: public Identifier {
  friend class Identifier;

  IntIdentifier(const string &name) : Identifier(name) {
  }

public:
  DataType getType() {
    return INTEGER;
  }
};

/*
 * Encapsulates a floating point identifier (e.g. a)
 */
class FloatIdentifier: public Identifier {
  friend class Identifier;

  FloatIdentifier(const string &name) : Identifier(name) {
  }

public:
  DataType getType() {
    return FLOAT;
  }
};

/*
 * Encapsulates a string identifier (e.g. a$)
 */
class StringIdentifier: public Identifier {
  friend class Identifier;

  StringIdentifier(const string &name) : Identifier(name) {
  }

public:
  DataType getType() { 
    return STRING;
  }
};

// Allows sending identifiers to an output stream.
ostream &operator<<(ostream &stream, const Identifier *id);

}  // namespace opencomal

#endif  // OPENCOMAL_IDENTIFIER_H_

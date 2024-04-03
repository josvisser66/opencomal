/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2011 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <map>

#include "boost/algorithm/string.hpp"

#include "Identifier.h"

using namespace boost;
using namespace std;

namespace opencomal {

/*
 * This map keeps track of all identifiers in the system
 */
typedef map<string, Identifier *> IdMap;
static IdMap idMap;

/*
 * Creates a new identifier of the correct type.
 */
Identifier *Identifier::create(const string &name) {
  string lower = name;

  to_lower(lower);

  switch (lower[name.size() - 1]) {
    case '#':
      return new IntIdentifier(lower);

    case '$':
      return new StringIdentifier(lower);
  }

  return new FloatIdentifier(name);
}

/*
 * Searches an identifier and returns the identifier record
 * Creates a new identifier in the map if it does not * exist already
 */
Identifier *Identifier::search(const string &name) {
  string lower = name;

  boost::to_lower(lower);

  IdMap::iterator iter = idMap.find(lower);

  if (iter != idMap.end())
    return iter->second;
  
  Identifier *id = create(lower);

  idMap[lower] = id;

  return id;
}

// Allows sending identifiers to an output stream.
ostream &operator<<(ostream &stream, const Identifier *id) {
  return stream << id->getName();
}


}  // namespace opencomal

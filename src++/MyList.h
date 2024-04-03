
/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_MYLIST
#define HEADER_MYLIST

#include <sstream>

using namespace std;

namespace opencomal {

/*
 *
 */
template <class T>
void list_delete_values(T *list) {
  typename T::iterator walk;

  if (!list)
    return;

  for (walk = list->begin(); walk != list->end(); ++walk)
    delete *walk;

  list->erase(list->begin(), list->end());
}

/*
 *
 */
template <typename T, typename S>
ostream &list_join(ostream &stream, T *list, S separator) {
  typename T::iterator iter;
  bool first = true;

  for (iter=list->begin(); iter!=list->end(); iter++) {
    if (!first)
      stream << separator;

    stream << *iter;
    first = false;
  }

  return stream;
}

}  // namespace opencomal

#endif

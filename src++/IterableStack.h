//
// OpenComal -- a free Comal implementation in C++
//
// This file is part of the OpenComal package.
// (c) Copyright 1992-2010 Jos Visser <josvisser66@gmail.com>
//
// The OpenComal package is covered by the GNU General Public
// License version 3. See doc/LICENSE for more information.
//

#ifndef OPENCOMAL_HEADER_ITERABLE_STACK
#define OPENCOMAL_HEADER_ITERABLE_STACK

#include <stack>

using namespace std;

namespace opencomal {

template<typename T>
class IterableStack: public stack<T, deque<T> > {
  using stack<T>::container_type;

 public:
  typedef typename stack<T>::container_type::const_reverse_iterator const_iterator;

  const_iterator iterator_top() {
    return this->c.rbegin();
  }

  const_iterator bottom() {
    return this->c.rend();
  }
};

}  // namespace opencomal

#endif  // OPENCOMAL_HEADER_ITERABLE_STACK

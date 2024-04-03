/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_OBJECT
#define HEADER_OBJECT

#include "boost/utility.hpp"

#include "Memory.h"

namespace opencomal {

class Object: boost::noncopyable {
 public:
  virtual ~Object() {
  }
};

class PooledObject: public Object {
  // Private default operator new to prevent it
  // from being called.
  void *operator new(size_t size);

public:
  void *operator new(size_t size, MemoryPool *pool);
  void operator delete(void *block);

  MemoryPool *getPool() {
    return MemoryPool::getPool(this);
  }

  void shiftToPool(PooledObject *other) {
    other->getPool()->import(this);
  }
};

}  // namespace opencomal

#endif


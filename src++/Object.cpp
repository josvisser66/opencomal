
/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Object.h"

namespace opencomal {

/*
 * Allocate a new object in a pool
 */
void *PooledObject::operator new(size_t size, MemoryPool *pool) {
	return pool->alloc(size);
}

/*
 * Release a object from a pool
 */
void PooledObject::operator delete(void *block) {
	MemoryPool::free(block);
}

}  // namespace opencomal

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_MEMORY
#define HEADER_MEMORY

#include <stdlib.h>
#include <limits>

#include "linux_list.h"

namespace opencomal {

// Forward declaration
class MemoryPool;

/*
 * Private definition of the MemoryBlock structure
 * used to keep track of allocated memory in a pool
 */
class MemoryBlock {
	friend class MemoryPool;

	list_head	list;
	int		marker;
	size_t		size;
	MemoryPool	*pool;

	static MemoryBlock *get(void *block);
};

/*
 * A pool of memory
 */
class MemoryPool {
	static int	debug;

	list_head	root;
	size_t 		size;
public:
	MemoryPool();

	static void setDebug(int flag) { debug=flag; };
	static MemoryPool *getPool(void *block) { return MemoryBlock::get(block)->pool; }
	size_t getSize() { return size; }
	void *alloc(size_t size);
	void import(void *block);
	void import(MemoryPool *fromPool);
	static void free(void *block);
	void dump();
};

/*
 *
 */
template <class T, class P>
class PoolAllocator {
public:
	// Type definitions
	typedef size_t    size_type;
	typedef T*        pointer;
	typedef const T*  const_pointer;
	typedef T&        reference;
	typedef const T&  const_reference;
	typedef T         value_type;

	//rebind allocator to type U
	template <class U>
	struct rebind {
		typedef PoolAllocator<U,P> other;
	};

	/*
	 * Constructors, destructors
	 */
	PoolAllocator() {}
	~PoolAllocator() {}

	template <class U>
	PoolAllocator(const PoolAllocator<U,P>&) { }

		//return address of values
	pointer address (reference value) const {
    		return &value;
	}

	const_pointer address (const_reference value) const {
    		return &value;
	}

	// return maximum number of elements that can be allocated
	size_type max_size () const {
    		return std::numeric_limits<size_t>::max() / sizeof(T);
	}

	//allocate but don't initialize num elements of type T
	pointer allocate (size_type num, const void *hint = 0) {
    		return (pointer)(P::getPool()->alloc(num*sizeof(T)));
	}

	//initialize elements of allocated storage p with value value
	void construct (pointer p, const T& value) {
    		new((void*)p)T(value);
	}

	//destroy elements of initialized storage p
	void destroy (pointer p) {
    		p->~T();
	}

	//deallocate storage p of deleted elements
	void deallocate (pointer p, size_type num) {
		MemoryPool::free((void *)p);
	}
};

/*
 * return that all specializations of this allocator are interchangeable
template <class T1, class T2>
bool operator== (const PoolAllocator<T1>&, const PoolAllocator<T2>&) {
          return true;
}

template <class T1, class T2>
bool operator!= (const PoolAllocator<T1>&, const PoolAllocator<T2>&) {
          return false;
}
*/

/*
 *
 */
class ReturnParsePool {
public:
	static MemoryPool *getPool() {
		extern MemoryPool *parse_pool;

		return parse_pool;
	}
};


}  // namespace opencomal

#endif


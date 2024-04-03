/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SYSTEM
#define HEADER_SYSTEM

#include <sys/types.h>

namespace opencomal {

class System {
public:
	virtual ~System() {};

	virtual void init(int argc, char *argv[]) =0;

	virtual void fatal(const char *msg, ...) =0;
	virtual void warning(const char *msg, ...) =0;
	virtual void *alloc(size_t size) =0;
	virtual void *realloc(void *buf, size_t size) =0;
	virtual void free(void *block) =0;
};

extern System *system;

}  // namespace opencomal

#endif


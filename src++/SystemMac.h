/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SYSTEM_MAC
#define HEADER_SYSTEM_MAC

#include "System.h"

namespace opencomal {

class SystemMac: public System {
public:
	~SystemMac();

	void init(int argc, char *argv[]);

	void fatal(const char *msg, ...);
	void warning(const char *msg, ...);
	void *alloc(size_t size);
	void *realloc(void *buf,size_t size);
	void free(void *block);
};

}  // namespace opencomal

#endif


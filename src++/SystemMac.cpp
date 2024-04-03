
/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>

#include "SystemMac.h"

namespace opencomal {

/*
 * The global system object
 */
System *system=new SystemMac();

/*
 * Initialize the system object
 */
void SystemMac::init(int argc, char *argv[]) {
}

/*
 * Destructor
 */
SystemMac::~SystemMac() {
}

/*
 * Allocate a new memory area
 */
void *SystemMac::alloc(size_t size) {
	void *p=::malloc(size);

	if (!p)
		fatal("Failed to allocate %d bytes!",size);

	return p;
}

/*
 * Reallocate an exisiting memory area
 */
void *SystemMac::realloc(void *buf, size_t size) {
	void *p=::realloc(buf,size);

	if (!p)
		fatal("Failed to reallocate to %d bytes!",size);

	return p;
}

/*
 * Release a memory area
 */
void SystemMac::free(void *block) {
	::free(block);
}

/*
 * Give a fatal error and quit the system
 */
void SystemMac::fatal(const char *msg, ...) {
	char buf[160];
	va_list ap;
	
	va_start(ap, msg);
	vsprintf(buf, msg, ap);
	va_end(ap);
	puts(buf);
  abort();
}

/*
 * Give a warning message
 */
void SystemMac::warning(const char *msg, ...) {
	char buf[160];
	va_list ap;
	
	va_start(ap, msg);
	vsprintf(buf, msg, ap);
	va_end(ap);
	puts(buf);
}

}  // namespace opencomal

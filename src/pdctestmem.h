/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal test driver. Count raw allocations owned by the compiler and
 * VM separately from OpenComal's pools, even on systems without LeakSanitizer.
 * The driver also transfers ownership of a reloaded CSAVE buffer to the VM. */
#include <stdlib.h>

extern long test_vm_blocks;

static inline void *test_vm_alloc(void *block) {
    if (block)
        test_vm_blocks++;
    return block;
}

#ifdef TEST_VM_ALLOCATIONS
static inline void *test_vm_realloc(void *block, size_t size) {
    if (!block)
        return test_vm_alloc(malloc(size));
    if (!size) {
        test_vm_blocks--;
        free(block);
        return NULL;
    }
    return realloc(block, size);
}

static inline void test_vm_free(void *block) {
    if (block)
        test_vm_blocks--;
    free(block);
}

#define malloc(n) test_vm_alloc(malloc(n))
#define calloc(n, s) test_vm_alloc(calloc(n, s))
#define realloc(p, n) test_vm_realloc(p, n)
#define free(p) test_vm_free(p)
#endif

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */


/* OpenComal header file for Linux */

#define HUGE_POINTER        /* no need for this in real OS's */
#define O_BINARY    0

#define HOST_OS        "MacOS"
#define HOST_OS_CODE    6 /* Change when adding another OS! */
#define VERSION        "0.1"
#define CLI        ""    /* Command Line Interpreter */
#define PATH_MAX 260

#define UNIX
#define MACOS
#define FLEX

#define HAS_ROUND

#define MAXINT        (~(1L<<(8*sizeof(long)-1)))
#define MININT        (-MAXINT-1)

/*#include <values.h>*/
#include <unistd.h>
#include <errno.h>

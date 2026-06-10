/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* PDComal header file for Msdos, Turbo C */

#define HOST_OS        "MsDos"
#define HOST_OS_CODE    2    /* Change when adding another OS! */
#define VERSION        "0.1"
#define CLI        ""            /* Command Line Interpreter */

#define HUGE_POINTER    huge

#ifndef MSDOS
#define MSDOS
#endif

#define TURBOC

#define FLEX
#define HAS_STRLWR
#define HAS_STRUPR
#define PATH_MAX (260)

#ifdef FLEX
#define bcopy(x, y, z) memcpy((x),(y),(z))
#endif

//#include <values.h>

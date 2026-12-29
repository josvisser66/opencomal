/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifdef _WIN64
#define HOST_OS "Win64"
#else
#define HOST_OS "Win32"
#endif
#define HOST_OS_CODE 3
#define CLI ""
#define HUGE_POINTER
#define HAS_STRUPR
#define HAS_STRLWR
#define FLEX
#define HAS_ROUND
#ifndef PATH_MAX
#define PATH_MAX 260
#endif

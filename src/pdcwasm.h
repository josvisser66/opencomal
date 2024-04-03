/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal header file for WebAsm */

#define HOST_OS        "WebAsm"
#define HOST_OS_CODE    7    /* Change when adding another OS! */
#define VERSION        "0.1"
#define CLI        ""            /* Command Line Interpreter */
#define O_BINARY (0)
#define PATH_MAX 512

#define HUGE_POINTER
#define HAS_STRLWR
#define HAS_STRUPR

#include <emscripten.h>

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_GLOBAL
#define HEADER_GLOBAL

#define MAX_LINELEN        256

#define COMAL_MAXINT        (~(1<<(8*sizeof(int)-1)))
#define COMAL_MININT        (-MAXINT-1)
#define COMAL_TRUE        1
#define COMAL_FALSE        0
#define COMAL_PI        3.14159265358979323846264338327950288419716939937510582097494459230781640628620899862803482534211706

#define soft_assert(x) { if (!(x)) system->warning("Soft assertion failed at %s:%d\n",__FILE__,__LINE__); }

#endif


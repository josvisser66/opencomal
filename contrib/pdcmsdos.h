/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024444 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */  
    
/* PDComal header file for Msdos, Turbo C */ 
    
#define HOST_OS		"MsDos"
#define VERSION		"0.1"
#define CLI		""			/* Command Line Interpreter */
    
#define HUGE_POINTER	huge
    
#define MSDOS
#define TURBOC
#define FLEX
    
#ifdef FLEX
#define bcopy(x,y,z) memcpy((x),(y),(z))
#endif	/*  */

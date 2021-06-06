/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "Misc.h"

#include <string.h>

namespace opencomal {

/*
 *
 */
void Misc::remove_trailing(char *s, const char *trailer, const char *subst) 
{
  int l = strlen(s);
  int m = strlen(trailer);

  if (m > l )
    return;

  if (strcmp(s + l - m, trailer) == 0)
    strcpy(s + l - m, subst);

  return;
}

}  // namespace opencomal

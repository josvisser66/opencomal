/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_MISC
#define HEADER_MISC

namespace opencomal {

/*
 *
 */
class Misc {
 public:
  static void remove_trailing(char *s, const char *trailing, const char *subst);
};

}  // namespace opencomal

#endif

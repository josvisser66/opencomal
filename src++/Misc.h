/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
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

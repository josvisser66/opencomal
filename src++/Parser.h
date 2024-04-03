/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal Command & data structure definitions */

#ifndef HEADER_PARSER
#define HEADER_PARSER

#include "Object.h"
#include "Memory.h"
#include "Types.h"

namespace opencomal {

/*
 *
 */
extern MemoryPool *parse_pool;

/*
 *
 */
class ParseItem: public PooledObject {
 public:
  virtual ~ParseItem() {} ;
};


/*
 *
 */
class Parser {
  static ParseItem *parse_item;
 public:
  static void pars_error(const char *s, ...);
  static int parse(const char *line);
  static void setParseItem(ParseItem *p) { parse_item=p; }
  static ParseItem *getParseItem() { return parse_item; }
};

/*
 * Strange though it sounds, we need this struct to encapsulate a
 * double value in the parse tree.
 * "Why?" you might ask. Well, the issue is that values that can
 * be represented with infinite precision in the decimal system (like 
 * for instance 5.3) can not be represented as accurately in most binary
 * representations of floating point. The proof of this is left as an
 * exercise to the reader, but look up the relevant chapters in Donald 
 * Knuth's magnum opus "The Art of Computing" if you want some help.
 * Because of this, if we want to be able to accurately LIST a program
 * we need to keep track of the string that the user entered into the
 * program. The binary value is maintained as well for performing the
 * calculations
 */
struct Dubbel {
  Float num;
  char *text;
};

}  // namespace opencomal

#endif

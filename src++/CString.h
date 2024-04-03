/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_STRING
#define HEADER_STRING

#include <string>

#include "Global.h"
#include "Object.h"
#include "Types.h"

using namespace std;

namespace opencomal {

/*
 *
 */
class StringSegment: public PooledObject {
  friend class String;
  int refcount;
  int len;
  char *s;

  StringSegment(int length);
  StringSegment(const char *value);
  StringSegment(const char *value, int maxlen);
  ~StringSegment();
  void setValue(const char *value, int maxlen);
  void attach() { refcount++; }
  static void release(StringSegment *seg);
};

/*
 *
 */
class String: public PooledObject {
  StringSegment *seg;
  int maxlen;

 public:
  String(String *str);
  String(String &str);
  String(const char *str);
  String(const char *value, int len);
  ~String();

  String &operator=(const String &str);
  const char *getValue() const { return seg->s; }
  string getValueAsString() const { return seg->s; }
  void setValue(const char *s);
  void setValue(String *s);
  void append(const char *s);
  void append(String *s);
  void multiply(int n);
  int getLength() const { return seg->len; }
};

}  // namespace opencomal

#endif


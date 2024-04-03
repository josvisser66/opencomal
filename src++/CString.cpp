/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <string.h>
#include <assert.h>

#include "System.h"
#include "Memory.h"
#include "CString.h"

namespace opencomal {

/*
 *
 */
StringSegment::StringSegment(int len) {
  refcount=0;
  s=(char *)getPool()->alloc(len+1);
  *s=0;
  len=0;
}

/*
 *
 */
StringSegment::StringSegment(const char *value) {
  refcount = 0;
  s = NULL;
  setValue(value, 0);
}

/*
 *
 */
StringSegment::StringSegment(const char *value, int maxlen) {
  refcount=0;
  s=0;
  setValue(value,maxlen);
}

/*
 *
 */
StringSegment::~StringSegment() {
  if (refcount)
    system->warning("Releasing string segment with refcount!=0");

  if(s)
    getPool()->free(s);
}

/*
 *
 */
void StringSegment::release(StringSegment *seg) {
  if (!seg)
    return;

  seg->refcount--;

  if (!seg->refcount)
    delete seg;
}

/*
 *
 */
void StringSegment::setValue(const char *value, int maxlen) {
  int l;

  if (refcount>1)
    system->warning("setValue() on StringSegment with refcount>1");

  if (s)
    MemoryPool::free(s);

  if (value) {
    l=strlen(value);

    if (maxlen==0) {
      len=l;
      s=(char *)getPool()->alloc(len+1);
      strcpy(s,value);
    } else {
      len=(l<=maxlen)?l:maxlen;
      s=(char *)getPool()->alloc(len+1);
      strncpy(s,value,len);
      s[maxlen]=0;
    }
  } else
    s=0;
}

/*
 *
 */
String::String(String *str) {
  maxlen=0;
  seg=0;
  setValue(str);
}

/*
 *
 */
String::String(String &str) {
  maxlen=0;
  seg=0;
  setValue(&str);
}

/*
 *
 */
String::String(const char *str) {
  maxlen = 0;
  seg = new(getPool()) StringSegment(str);
  seg->attach();
}

/*
 *
 */
String::String(const char *value, int len) {
  maxlen=len;
  seg=new(getPool()) StringSegment(value,len);
  seg->attach();
}

/*
 *
 */
String::~String() {
  StringSegment::release(seg);
}

/*
 *
 */
String &String::operator=(const String &str) {
  if (this==&str)
    return *this;

  StringSegment::release(seg);
  maxlen=str.maxlen;
  seg=str.seg;
  seg->attach();

  return *this;
}

/*
 *
 */
void String::setValue(const char *s) {
  if (seg && seg->refcount==1)
    seg->setValue(s,maxlen);
  else {
    StringSegment::release(seg);
    seg=new(getPool()) StringSegment(s,maxlen);
    seg->attach();
  }
}

/*
 *
 */
void String::setValue(String *s) {
  if (getPool()==s->getPool())
    if (maxlen==0 ||  maxlen>=s->seg->len) {
      StringSegment::release(seg);
      seg=s->seg;
      seg->attach();
    } else
      setValue(s->seg->s);
  else 
    setValue(s->seg->s);
}

/*
 *
 */
void String::append(const char *s) {
  int l;
  StringSegment *work;

  if (!s) return;

  l=seg->len+strlen(s);
  work=new(getPool()) StringSegment(l);
  strcpy(work->s,seg->s);
  strcpy(work->s+seg->len,s);
  work->len=l;
  work->refcount=1;
  StringSegment::release(seg);
  seg=work;
}

/*
 *
 */
void String::append(String *s) {
  if (!s) return;

  append(s->seg->s);
}

/*
 *
 */
void String::multiply(int n) {
  int l=seg->len*n;
  StringSegment *work;
  char *s;

  if (l<0) l=0;

  work=new(getPool()) StringSegment(l);
  s=work->s;

  while (n>0) {
    strcpy(s,seg->s);
    s+=seg->len;
    n--;
  }

  *s=0;
  work->len=l;
  work->refcount=1;
  StringSegment::release(seg);
  seg=work;
}

}  // namespace opencomal

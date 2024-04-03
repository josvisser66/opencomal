/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_PARM
#define OPENCOMAL_PARM

#include <list>

#include "Statement.h"

using namespace std;

namespace opencomal {

/*
 *
 */
class Parm: public PooledObject {
  Identifier      *id;
  int       array;
public:
  Parm(Identifier *id, int array) { this->id=id; this->array=array; }
  Parm(Identifier *id) { this->id=id; this->array=0; }
  Identifier *getId() { return id; }
  int getArray() { return array; }

  virtual void list(ostream &stream) { 
    list(stream, 0); 
  }

  void list(ostream &stream, int token);
};

/*
 *
 */
class RefParm: public Parm {
  using Parm::list;
public:
  RefParm(Identifier *id, int array): Parm(id,array) {}
  RefParm(Identifier *id): Parm(id) {};

  void list(ostream &stream) { 
    list(stream, refSYM);
  }
};

/*
 *
 */
class ProcParm: public Parm {
  using Parm::list;
public:
  ProcParm(Identifier *id): Parm(id) {};

  void list(ostream &stream) { 
    return list(stream, procSYM);
  }
};

/*
 *
 */
class FuncParm: public Parm {
  using Parm::list;
public:
  FuncParm(Identifier *id): Parm(id) {};

  void list(ostream &stream) { 
    return list(stream, funcSYM);
  }
};

/*
 *
 */
class NameParm: public Parm {
  using Parm::list;
public:
  NameParm(Identifier *id): Parm(id) {};

  void list(ostream &stream) { 
    list(stream, nameSYM);
  }
};

/*
 *
 */
typedef list<Parm *, PoolAllocator<Parm *, ReturnParsePool> > ParmListBase;

class ParmList: public PooledObject, public ParmListBase {
public:
  ~ParmList() { list_delete_values<ParmList>(this); }

  void list(ostream &stream) {
    list_join<ParmList, const char *>(stream, this, ", ");
  }
};

}  // namespace opencomal

#endif

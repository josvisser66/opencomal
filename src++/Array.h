/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_ARRAY
#define OPENCOMAL_ARRAY

#include <sstream>
#include <vector>

#include "boost/scoped_ptr.hpp"

#include "Expression.h"

using namespace boost;
using namespace std;

namespace opencomal {

/*
 *
 */
class OneDimension: public PooledObject {
 public:
  virtual ~OneDimension() {
  }

  virtual void list(ostream &stream) =0;
};

/*
 *
 */
class SimpleOneDimension: public OneDimension {
  scoped_ptr<Expression> exp;

 public:
  SimpleOneDimension(Expression *exp) : exp(exp) {
  }

  virtual void list(ostream &stream) {
    stream << exp;
  }
};

/*
 *
 */
class ComplexOneDimension: public OneDimension {
  scoped_ptr<Expression> bottom;
  scoped_ptr<Expression> top;

 public:
  ComplexOneDimension(Expression *bottom, Expression *top)
      : bottom(bottom), top(top) {
  }

  virtual void list(ostream &stream) {
    stream << bottom << ',' << top;
  }
};

/*
 *
 */
class ArrayDescriptor: public PooledObject {
  Identifier *id;
  scoped_ptr<Expression> stringlen;
  std::vector<OneDimension *> dim;

public:
  // ArrayDescriptor();

  ArrayDescriptor(OneDimension *dim) {
    addDimension(dim);
  }

  ArrayDescriptor(Identifier *id) : id(id) {
  }

  ArrayDescriptor(Identifier *id, Expression *stringlen)
      : id(id), stringlen(stringlen) {
  }

  ~ArrayDescriptor() {
    list_delete_values<std::vector<OneDimension *> >(&dim);
  }

  void setId(Identifier *id) {
    this->id = id;
  }

  void setStringLen(Expression *exp) { 
    delete stringlen.get();
    stringlen.reset(exp);
  }

  void addDimension(OneDimension *dim) {
    this->dim.push_back(dim);
  }

  void list(ostream &stream);
};

/*
 *
 */
typedef std::list<ArrayDescriptor *, PoolAllocator<ArrayDescriptor *, ReturnParsePool> > ArrayDescriptorListBase;

class ArrayDescriptorList: public PooledObject, public ArrayDescriptorListBase {
public:
  ~ArrayDescriptorList() {
    list_delete_values<ArrayDescriptorList>(this);
  }

  void list(ostream &stream) { 
    list_join<ArrayDescriptorList, const char *>(stream, this, ", ");
  }
};

}  // namespace opencomal

#endif

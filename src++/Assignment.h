/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_ASSIGNMENT
#define OPENCOMAL_ASSIGNMENT

#include <list>
#include <sstream>

#include "boost/scoped_ptr.hpp"

#include "Statement.h"

using namespace boost;
using namespace std;

namespace opencomal {

/*
 *
 */
class Assignment: public PooledObject {
	scoped_ptr<LValueExpression> lvalue;
	int op;
	scoped_ptr<Expression> rvalue;

public:
	Assignment(LValueExpression *lvalue, int op, Expression *rvalue)
      : lvalue(lvalue), op(op), rvalue(rvalue) {
  }
      
	void list(ostream &stream);
};

/*
 *
 */
typedef list<Assignment *, PoolAllocator<Assignment *, ReturnParsePool> > AssignmentListBase;

class AssignmentList: public PooledObject, public AssignmentListBase {
public:
	~AssignmentList() { list_delete_values<AssignmentList>(this); }

	void list(ostream &stream) {
    list_join<AssignmentList, const char *>(stream, this, "; "); 
  }
};

/*
 *
 */
class AssignStatement: public Statement {
	scoped_ptr<AssignmentList> alist;

protected:
 virtual int getSym() const {
  return letSYM;
 }

public:
	AssignStatement(AssignmentList *alist) : alist(alist) {
  }

	void list(ostream &stream) {
    return alist->list(stream);
  }
};

}  // namespace opencomal

#endif

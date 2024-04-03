/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_FILEDESIGNATOR
#define OPENCOMAL_FILEDESIGNATOR

#include "Statement.h"

namespace opencomal {

/*
 *
 */
class FileDesignator: public PooledObject {
protected:
	Expression *exp;
public:
	FileDesignator(Expression *exp) { this->exp=exp; }
	virtual ~FileDesignator() { delete exp; }
};

/*
 *
 */
class RandomFileDesignator: public FileDesignator {
	Expression *record;
public:
	RandomFileDesignator(Expression *file, Expression *rec): FileDesignator(file), record(rec) {}
	~RandomFileDesignator() { delete record; }
};

}  // namespace opencomal

#endif


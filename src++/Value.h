/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_VALUE
#define HEADER_VALUE

#include <sstream>

#include "Stack.h"
#include "Types.h"
#include "Interpreter.h"
#include "CString.h"
#include "Stack.h"

namespace opencomal {

/*
 *
 */
class Value: public StackElement {
public:
	virtual ~Value() {};
	virtual bool isRef() { return false; }
};

/*
 *
class RefValue {
	Value *ref;

public:
	RefValue(Value *ref) { this->ref=ref; }
	DataType getType() { return ref->getType(); }
	StringBuffer *list(StringBuffer *buf) { ref->list(buf); }
	Value *getRef() { return ref; }
	virtual bool isRef() { return true; }
};
 */

/*
 *
 */
class IntValue: public Value {
	int value;

public:
	IntValue(long value) { this->value=value; };
	int getValue() { return value; };
	void setValue(long value) { this->value=value; };
	void list(ostream &stream);
  DataType getType() { return INTEGER; }
};

/*
 *
 */
class FloatValue: public Value {
	Float value;

public:
	FloatValue(Float value) { this->value=value; };
	Float getValue() { return value; };
	void setValue(Float value) { this->value=value; };
	void list(ostream &stream);
  DataType getType() { return FLOAT; }
};

/*
 *
 */
class StringValue: public Value {
	String *value;

public:
	StringValue(String *s) { value=new(interpreter->getRunPool()) String(s); }
	~StringValue() { delete value; }
	String *getValue() { return value; }
	void list(ostream &stream);
  DataType getType() { return STRING; }
};

}  // namespace opencomal

#endif


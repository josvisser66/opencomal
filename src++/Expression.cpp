/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>

#include "Array.h"
#include "Interpreter.h"
#include "Value.h"

#include "Expression.h"

namespace opencomal {

/*
 *
 */
static int isNumericType(DataType t) {
  return t == INTEGER || t == FLOAT;
}

/*
 *
 */
void Expression::compile(Scanner *scanner, Program *program) const {
  program->append(new ExpressionInstruction(this));
}

// ------------------------------------------------------------------------
// BinaryExpression
// ------------------------------------------------------------------------

/*
 *
 */
Value *BinaryExpression::calc(Stack *stk, Value **v1, Value **v2) const {
  *v1=exp1->calc(stk);
  *v2=exp2->calc(stk);

  return *v2;
}

/*
 *
 */
Value *BinaryNumExpression::funCalc(Stack *stk, BinaryOperatorInt *f1, BinaryOperatorFloat *f2) const {
  Value *v1;
  Value *v2;
  Float d;

  calc(stk,&v1,&v2);
  assert(isNumericType(stk->peek()->getType()));
  assert(isNumericType(stk->peek2()->getType()));

  if (v1->getType()==INTEGER && v2->getType()==INTEGER) {
    ((IntValue *)v1)->setValue(f1(((IntValue *)v1)->getValue(),((IntValue *)v2)->getValue()));
    stk->pop();
  } else if (v1->getType()==FLOAT && v2->getType()==FLOAT) {
    ((FloatValue *)v1)->setValue(f2(((FloatValue *)v1)->getValue(),((FloatValue *)v2)->getValue()));
    stk->pop();
  } else if (v1->getType()==FLOAT) {
    ((FloatValue *)v1)->setValue(f2(((FloatValue *)v1)->getValue(),(Float)((IntValue *)v2)->getValue()));
    stk->pop();
  } else {
    d=f2(((IntValue *)v1)->getValue(),((FloatValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) FloatValue(d);
  }

  return v1;
}

/*
 *
 */
Value *BinaryNumExpression::funCalc(Stack *stk, BinaryOperatorInt *f1, BinaryIntOperatorFloat *f2) const {
  Value *v1;
  Value *v2;
  int n;

  calc(stk,&v1,&v2);
  assert(isNumericType(stk->peek()->getType()));
  assert(isNumericType(stk->peek2()->getType()));

  if (v1->getType()==INTEGER && v2->getType()==INTEGER) {
    ((IntValue *)v1)->setValue(f1(((IntValue *)v1)->getValue(),((IntValue *)v2)->getValue()));
    stk->pop();
  } else if (v1->getType()==FLOAT && v2->getType()==FLOAT) {
    n=f2(((FloatValue *)v1)->getValue(),((FloatValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) IntValue(n);
  } else if (v1->getType()==FLOAT) {
    n=f2(((FloatValue *)v1)->getValue(),(Float)((IntValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) IntValue(n);
  } else {
    ((IntValue *)v1)->setValue(f2(((IntValue *)v1)->getValue(),((FloatValue *)v2)->getValue()));
    stk->pop();
  }

  return v1;
}

/*
 *
 */
Value *BinaryNumExpression::funCalc(Stack *stk, BinaryFloatOperatorInt *f1, BinaryOperatorFloat *f2) const {
  Value *v1;
  Value *v2;
  Float d;

  calc(stk,&v1,&v2);
  assert(isNumericType(stk->peek()->getType()));
  assert(isNumericType(stk->peek2()->getType()));

  if (v1->getType()==INTEGER && v2->getType()==INTEGER) {
    d=f1(((IntValue *)v1)->getValue(),((IntValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) FloatValue(d);
  } else if (v1->getType()==FLOAT && v2->getType()==FLOAT) {
    ((FloatValue *)v1)->setValue(f2(((FloatValue *)v1)->getValue(),((FloatValue *)v2)->getValue()));
    stk->pop();
  } else if (v1->getType()==FLOAT) {
    ((FloatValue *)v1)->setValue(f2(((FloatValue *)v1)->getValue(),(Float)((IntValue *)v2)->getValue()));
    stk->pop();
  } else {
    d=f2(((IntValue *)v1)->getValue(),((FloatValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) FloatValue(d);
  }

  return v1;
}

/*
 *
 */
IntValue *BinaryCompareNumExpression::funCalc(Stack *stk, BinaryCompareOperatorInt *f1, BinaryCompareOperatorFloat *f2) const {
  Value *v1;
  Value *v2;
  int n;

  calc(stk,&v1,&v2);
  assert(isNumericType(stk->peek()->getType()));
  assert(isNumericType(stk->peek2()->getType()));

  if (v1->getType()==INTEGER && v2->getType()==INTEGER) {
    ((IntValue *)v1)->setValue(f1(((IntValue *)v1)->getValue(),((IntValue *)v2)->getValue()));
    stk->pop();
  } else if (v1->getType()==FLOAT && v2->getType()==FLOAT) {
    n=f2(((FloatValue *)v1)->getValue(),((FloatValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) IntValue(n);
  } else if (v1->getType()==FLOAT) {
    n=f2(((FloatValue *)v1)->getValue(),(Float)((IntValue *)v2)->getValue());
    stk->pop();
    stk->pop();
    v1=new(stk) IntValue(n);
  } else {
    ((IntValue *)v1)->setValue(f2(((IntValue *)v1)->getValue(),((FloatValue *)v2)->getValue()));
    stk->pop();
  }

  return (IntValue *)v1;
}

/*
 *
 */
IntValue *topOfStackToInt(Stack *stk) {
  Value *v=(Value *)stk->peek();
  Float d;

  if (v->getType()==INTEGER)
    return (IntValue *)v;

  assert(v->getType()==FLOAT);
  d=((FloatValue *)v)->getValue();
  
  return new(stk) IntValue((int)d);
}

/*
 *
 */
Value *BinaryLogOpExpression::funCalc(Stack *stk, BinaryOperatorInt *f1) const {
  IntValue *v1;
  IntValue *v2;

  exp1->calc(stk);
  v1=topOfStackToInt(stk);
  exp2->calc(stk);
  v2=topOfStackToInt(stk);

  v1->setValue(f1(v1->getValue(),v2->getValue()));
  stk->pop();

  return v1;
}


// ------------------------------------------------------------------------
// PlusExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funPlus1(int arg1, int arg2) {
  return arg1 + arg2;
}

/*
 *
 */
Float funPlus2(Float arg1, Float arg2) {
  return arg1 + arg2;
}

/*
 *
 */
Value *PlusExpression::calc(Stack *stk) const {
  return funCalc(stk,funPlus1,funPlus2);
}

// ------------------------------------------------------------------------
// EqlExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funEql1(int arg1, int arg2) {
  return arg1 == arg2;
}

/*
 *
 */
int funEql2(Float arg1, Float arg2) {
  return arg1 == arg2;
}

/*
 *
 */
Value *EqlExpression::calc(Stack *stk) const {
  return funCalc(stk,funEql1,funEql2);
}

// ------------------------------------------------------------------------
// NeqExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funNeq1(int arg1, int arg2) {
  return arg1 != arg2;
}

/*
 *
 */
int funNeq2(Float arg1, Float arg2) {
  return arg1 != arg2;
}

/*
 *
 */
Value *NeqExpression::calc(Stack *stk) const {
  return funCalc(stk,funNeq1,funNeq2);
}

// ------------------------------------------------------------------------
// LssExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funLss1(int arg1, int arg2) {
  return arg1 < arg2;
}

/*
 *
 */
int funLss2(Float arg1, Float arg2) {
  return arg1 < arg2;
}

/*
 *
 */
Value *LssExpression::calc(Stack *stk) const {
  return funCalc(stk,funLss1,funLss2);
}

// ------------------------------------------------------------------------
// GtrExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funGtr1(int arg1, int arg2) {
  return arg1 > arg2;
}

/*
 *
 */
int funGtr2(Float arg1, Float arg2) {
  return arg1 > arg2;
}

/*
 *
 */
Value *GtrExpression::calc(Stack *stk) const {
  return funCalc(stk,funGtr1,funGtr2);
}

// ------------------------------------------------------------------------
// LeqExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funLeq1(int arg1, int arg2) {
  return arg1 <= arg2;
}

/*
 *
 */
int funLeq2(Float arg1, Float arg2) {
  return arg1 <= arg2;
}

/*
 *
 */
Value *LeqExpression::calc(Stack *stk) const {
  return funCalc(stk,funLeq1,funLeq2);
}

// ------------------------------------------------------------------------
// GeqExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funGeq1(int arg1, int arg2) {
  return arg1 >= arg2;
}

/*
 *
 */
int funGeq2(Float arg1, Float arg2) {
  return arg1 >= arg2;
}

/*
 *
 */
Value *GeqExpression::calc(Stack *stk) const {
  return funCalc(stk,funGeq1,funGeq2);
}

// ------------------------------------------------------------------------
// AndExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funAnd1(int arg1, int arg2) {
  return arg1 & arg2;
}

/*
 *
 */
Value *AndExpression::calc(Stack *stk) const {
  return funCalc(stk,funAnd1);
}

// ------------------------------------------------------------------------
// OrExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funOr1(int arg1, int arg2) {
  return arg1 | arg2;
}

/*
 *
 */
Value *OrExpression::calc(Stack *stk) const {
  return funCalc(stk,funOr1);
}

// ------------------------------------------------------------------------
// EorExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funEor1(int arg1, int arg2) {
  return arg1 ^ arg2;
}

/*
 *
 */
Value *EorExpression::calc(Stack *stk) const {
  return funCalc(stk,funEor1);
}

// ------------------------------------------------------------------------
// MinusExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funMinus1(int arg1, int arg2) {
  return arg1 - arg2;
}

/*
 *
 */
Float funMinus2(Float arg1, Float arg2) {
  return arg1 - arg2;
}

/*
 *
 */
Value *MinusExpression::calc(Stack *stk) const {
  return funCalc(stk,funMinus1,funMinus2);
}

// ------------------------------------------------------------------------
// TimesExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funTimes1(int arg1, int arg2) {
  return arg1 * arg2;
}

/*
 *
 */
Float funTimes2(Float arg1, Float arg2) {
  return arg1 * arg2;
}

/*
 *
 */
Value *TimesExpression::calc(Stack *stk) const {
  return funCalc(stk,funTimes1,funTimes2);
}

// ------------------------------------------------------------------------
// DivideExpression
// ------------------------------------------------------------------------

/*
 *
 */
Float funDivide1(int arg1, int arg2) {
  return (Float)arg1 / (Float)arg2;
}

/*
 *
 */
Float funDivide2(Float arg1, Float arg2) {
  return arg1 / arg2;
}

/*
 *
 */
Value *DivideExpression::calc(Stack *stk) const {
  return funCalc(stk,funDivide1,funDivide2);
}

// ------------------------------------------------------------------------
// PowerExpression
// ------------------------------------------------------------------------

/*
 *
 */
Float funPower1(int arg1, int arg2) {
  return pow((Float)arg1,(Float)arg2);
}

/*
 *
 */
Float funPower2(Float arg1, Float arg2) {
  return pow(arg1,arg2);
}

/*
 *
 */
Value *PowerExpression::calc(Stack *stk) const {
  return funCalc(stk,funPower1,funPower2);
}

// ------------------------------------------------------------------------
// DivExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funDiv1(int arg1, int arg2) {
  return arg1 / arg2;
}

/*
 *
 */
int funDiv2(Float arg1, Float arg2) {
  return (int)arg1 / (int)arg2;
}

/*
 *
 */
Value *DivExpression::calc(Stack *stk) const {
  return funCalc(stk,funDiv1,funDiv2);
}

// ------------------------------------------------------------------------
// ModExpression
// ------------------------------------------------------------------------

/*
 *
 */
int funMod1(int arg1, int arg2) {
  return arg1 % arg2;
}

/*
 *
 */
int funMod2(Float arg1, Float arg2) {
  return (int)arg1 % (int)arg2;
}

/*
 *
 */
Value *ModExpression::calc(Stack *stk) const {
  return funCalc(stk,funMod1,funMod2);
}

// ------------------------------------------------------------------------
// BinaryStringExpression
// ------------------------------------------------------------------------

/*
 *
 */
StringValue *BinaryStringExpression::strCalc(Stack *stk, StringValue **v1, StringValue **v2) const {
  calc(stk,(Value **)v1,(Value **)v2);

  assert((*v1)->getType()==STRING);
  assert((*v2)->getType()==STRING);

  return *v2;
  
}

// ------------------------------------------------------------------------
// String compare expressions
// ------------------------------------------------------------------------

/*
 *
 */
IntValue *BinaryCompareStringExpression::funCalc(Stack *stk, BinaryCompareOperatorString *f1) const {
  StringValue *v1;
  StringValue *v2;
  int n;

  strCalc(stk,&v1,&v2);
  n=f1(v1->getValue(),v2->getValue());
  stk->pop();
  stk->pop();

  return new(stk) IntValue(n);
}

// ------------------------------------------------------------------------
// String equality expression
// ------------------------------------------------------------------------

/*
 *
 */
int strEql(String *s1, String *s2) {
  if (s1->getLength()!=s2->getLength())
    return 0;

  return strcmp(s1->getValue(),s2->getValue())==0;
}

/*
 *
 */
Value *StringEqlExpression::calc(Stack *stk) const {
  return funCalc(stk,strEql);
}

// ------------------------------------------------------------------------
// String inequality expression
// ------------------------------------------------------------------------

/*
 *
 */
int strNeq(String *s1, String *s2) {
  if (s1->getLength()!=s2->getLength())
    return 1;

  return strcmp(s1->getValue(),s2->getValue())!=0;
}

/*
 *
 */
Value *StringNeqExpression::calc(Stack *stk) const {
  return funCalc(stk,strNeq);
}

// ------------------------------------------------------------------------
// String > expression
// ------------------------------------------------------------------------

/*
 *
 */
int strGtr(String *s1, String *s2) {
  return strcmp(s1->getValue(),s2->getValue())>0;
}

/*
 *
 */
Value *StringGtrExpression::calc(Stack *stk) const {
  return funCalc(stk,strGtr);
}

// ------------------------------------------------------------------------
// String < expression
// ------------------------------------------------------------------------

/*
 *
 */
int strLss(String *s1, String *s2) {
  return strcmp(s1->getValue(),s2->getValue())<0;
}

/*
 *
 */
Value *StringLssExpression::calc(Stack *stk) const {
  return funCalc(stk,strLss);
}

// ------------------------------------------------------------------------
// String >= expression
// ------------------------------------------------------------------------

/*
 *
 */
int strGeq(String *s1, String *s2) {
  return strcmp(s1->getValue(),s2->getValue())>=0;
}

/*
 *
 */
Value *StringGeqExpression::calc(Stack *stk) const {
  return funCalc(stk,strGeq);
}

// ------------------------------------------------------------------------
// String <= expression
// ------------------------------------------------------------------------

/*
 *
 */
int strLeq(String *s1, String *s2) {
  return strcmp(s1->getValue(),s2->getValue())<=0;
}

/*
 *
 */
Value *StringLeqExpression::calc(Stack *stk) const {
  return funCalc(stk,strLeq);
}

// ------------------------------------------------------------------------
// Misc. binary string expressions
// ------------------------------------------------------------------------

/*
 *
 */
Value *StringInExpression::calc(Stack *stk) const {
  StringValue *v1;
  StringValue *v2;
  int n=0;
  char *s;

  strCalc(stk,&v1,&v2);
  
  s=strstr(v2->getValue()->getValue(),v1->getValue()->getValue());

  if (s)
    n=s-v2->getValue()->getValue()+1;

  stk->pop();
  stk->pop();

  return new(stk) IntValue(n);
}


/*
 *
 */
Value *StringPlusExpression::calc(Stack *stk) const {
  StringValue *v1;
  StringValue *v2;

  strCalc(stk,&v1,&v2);
  v1->getValue()->append(v2->getValue());
  stk->pop();

  return v1;
}

/*
 *
 */
Value *StringTimesExpression::calc(Stack *stk) const {
  StringValue *v1;
  Value *v2;

  calc(stk,(Value **)&v1,&v2);
  assert(v1->getType()==STRING);
  assert(isNumericType(v2->getType()));

  if (v2->getType()==FLOAT)
    v1->getValue()->multiply((int)(((FloatValue *)v2)->getValue()));
  else
    v1->getValue()->multiply((((IntValue *)v2)->getValue()));

  stk->pop();

  return v1;
}

// ------------------------------------------------------------------------
// Unary mathemathical functions
// ------------------------------------------------------------------------

Value *UnaryExpression::funCalc(Stack *stk, FloatFunction *fun) const {
  Value *v;
  int n;
  FloatValue *f;

  v=exp->calc(stk);

  if (v->getType()==FLOAT) {
    f=(FloatValue *)v;
    f->setValue(fun(f->getValue()));
  } else if (v->getType()==INTEGER) {
    n=((IntValue *)v)->getValue();
    stk->pop();
    f=new(stk) FloatValue(fun((Float)n));
  } else {
    // TODO: give error
    stk->pop();
    f=new(stk) FloatValue(0);
  }
}

/*
 *
 */
Value *IdExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ChrExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *DegExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *DirExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *EodExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *EofExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ErrExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *IntExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *KeyExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *LenExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *NotExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *OrdExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *RadExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SgnExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SpcExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *StrExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SubExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SysExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ValExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *FracExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *Rnd0Expression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *Rnd1Expression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *Rnd2Expression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *UnitExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ArrayExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *InkeyExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *LowerExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SubStringLValue::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *UpperExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *OrThenExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *UnPlusExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *AndThenExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ErrlineExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ErrtextExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *UnMinusExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SubStringExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *SysStringExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *ArraySubStringLValue::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

/*
 *
 */
Value *IdPlusListExpression::calc(Stack *stk) const {
  abort();
  // TODO: implementation please
}

// ------------------------------------------------------------------------
// File related stuff
// ------------------------------------------------------------------------
Value *GetExpression::calc(Stack *stk) const {
  abort();
  // TODO: Implementation please
}

}  // namespace opencomal

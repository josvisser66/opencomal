/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josv@ostk.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_EXPRESSION
#define HEADER_EXPRESSION

#include <math.h>

#include <list>
#include <sstream>

#include "boost/scoped_ptr.hpp"

#include "CString.h"
#include "Global.h"
#include "Instruction.h"
#include "Lexer.h"
#include "MyList.h"
#include "Object.h"
#include "ParserTab.h"
#include "Program.h"
#include "Stack.h"
#include "Value.h"

using namespace boost;
using namespace std;

namespace opencomal {

class Scanner;
class Program;

/*
 *
 */
typedef int (BinaryOperatorInt)(int, int);
typedef Float (BinaryFloatOperatorInt)(int, int);
typedef Float (BinaryOperatorFloat)(Float,Float);
typedef int (BinaryIntOperatorFloat)(Float,Float);
typedef int (BinaryCompareOperatorInt)(int, int);
typedef int (BinaryCompareOperatorFloat)(Float,Float);
typedef int (BinaryCompareOperatorString)(String *, String *);
typedef Float (FloatFunction)(Float);


/*
 *
 */
class Expression: public PooledObject {
  friend ostream &operator<<(ostream &stream, const Expression *exp);

 public:
  virtual ~Expression() {};

  virtual void execute(Runtime *runtime) const {
    ostringstream buf;

    buf << this;
    // TODO: system->warning("Expression default execute for %s", buf.str().c_str());
  }

  virtual Value *calc(Stack *stk) const =0;
  virtual void compile(Scanner *scanner, Program *program) const;
  virtual void list(ostream &stream) const =0;

  void list(ostream &stream, int sym) const { 
    stream << Lexer::getToken(sym);
  }
};

inline ostream &operator<<(ostream &stream, const Expression *exp) {
  exp->list(stream);

  return stream;
}

/*
 *
 */
typedef list<Expression *, PoolAllocator<Expression *, ReturnParsePool> > ExpressionListBase;

class ExpressionList: public PooledObject, public ExpressionListBase {
 public:
  ~ExpressionList() { list_delete_values<ExpressionListBase>(this); }

  void list(ostream &stream, char separator) {
    stream << '(';
    list_join<ExpressionList, char>(stream, this, separator);
    stream << ')';
  }
};

/*
 *
 */
class ExpressionInstruction: public Instruction {
  const Expression *exp;

 public:
  ExpressionInstruction(const Expression *exp) : exp(exp) {
  }

  virtual void execute(Runtime *runtime) const {
    exp->execute(runtime);
  }

  virtual void list(ostream &stream) const {
    stream << "expression " << exp;
  }
};


// ------------------------------------------------------------------------
// special expressions (lvalues, id, array)
// ------------------------------------------------------------------------

/*
 *
 */
class LValueExpression: public Expression {
 public:
};

/*
 *
 */
typedef list<LValueExpression *, PoolAllocator<LValueExpression *, ReturnParsePool> > LValueExpressionListBase;

class LValueExpressionList: public PooledObject, public LValueExpressionListBase {
 public:
  ~LValueExpressionList() { list_delete_values<LValueExpressionListBase>(this); }
};

/*
 *
 */
class IdExpression: public LValueExpression {
  Identifier *id;

 public:
  IdExpression(Identifier *id): id(id) {
  }

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const { 
    stream << id;
  }
};

/*
 *
 */
class ArrayExpression: public LValueExpression {
  Identifier *id;

 public:
  ArrayExpression(Identifier *id) : id(id) {
  }

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << id << "()";
  }
};


/*
 *
 */
class IdPlusListExpression: public LValueExpression {
  Identifier *id;
  scoped_ptr<ExpressionList> explist;

 public:
  IdPlusListExpression(Identifier *id, ExpressionList *list)
      : id(id), explist(list) {
  }
  
  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << id << explist;
  }
};

/*
 *
 */
class SysExpression: public Expression {
  using Expression::list;

protected:
  scoped_ptr<ExpressionList> elist;

 public:
  SysExpression(ExpressionList *elist) : elist(elist) {
  }
  
  Value *calc(Stack *stk) const;

  void list(ostream &stream) const { 
    stream << Lexer::getToken(sysSYM) << elist;
  }
};

/*
 *
 */
class SysStringExpression: public SysExpression {
 public:
  SysStringExpression(ExpressionList *elist): SysExpression(elist) {
  }

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << Lexer::getToken(syssSYM) << elist;
  }
};


// ------------------------------------------------------------------------
// Constant expressions
// ------------------------------------------------------------------------

/*
 *
 */
class IntConstExpression: public Expression {
  int n;

 public:
  IntConstExpression(int n) : n(n) {
  }
  
  Value *calc(Stack *stk) const {
    return new(stk) IntValue(n);
  }

  void list(ostream &stream) const {
    stream << n;
  }
};

/*
 *
 */
class FloatConstExpression: public Expression {
  Float d;
  string s;

 public:
  FloatConstExpression(Float d, const string &s)
      : d(d), s(s) {
  }

  Value *calc(Stack *stk) const {
    return new(stk) FloatValue(d);
  }

  void list(ostream &stream) const {
    stream << s;
  }
};

/*
 *
 */
class StringConstExpression: public Expression {
  scoped_ptr<String> s;

 public:
  StringConstExpression(String *s) : s(s) {
  }
  
  Value *calc(Stack *stk) const {
    return new(stk) StringValue(s.get());
  }

  void list(ostream &stream) const {
    // TODO: proper escaping
    stream << '"' << s << '"';
  }
};


// ------------------------------------------------------------------------
// Dummy type checking expression nodes
// ------------------------------------------------------------------------

/*
 *
 */
class NumExpression: public Expression {
  scoped_ptr<Expression> exp;

 public:
  NumExpression(Expression *exp) : exp(exp) {
  }
  
  Value *calc(Stack *stk) const {
    exp->calc(stk);
  }

  void list(ostream &stream) const { 
    stream << exp;
  }
};

/*
 *
 */
class SubStringSpec: public PooledObject {
 public:
  virtual ~SubStringSpec() {
  }

  virtual void list(ostream &stream) const =0;
};

class SubStringSpecOne: public SubStringSpec {
  scoped_ptr<Expression> exp;

 public:
  SubStringSpecOne(Expression *exp) : exp(exp) {
  }

  void list(ostream &stream) const {
    stream <<  "(:" << exp << ":)";
  }
};

class SubStringSpecTwo: public SubStringSpec {
  scoped_ptr<Expression> bottom;
  scoped_ptr<Expression> top;

 public:
  SubStringSpecTwo(Expression *bottom, Expression *top)
      : bottom(bottom), top(top) {
  }

  void list(ostream &stream) const {
    stream << '(';

    if (bottom != NULL)
      stream << bottom;
      
    stream << ':';

    if (top != NULL)
      stream << top;
    
    stream << ')';
  }
};

/*
 *
 */
class SubStringExpression: public Expression {
  scoped_ptr<Expression> exp;
  scoped_ptr<SubStringSpec> spec;

 public:
  SubStringExpression(Expression *exp, SubStringSpec *spec)
      : exp(exp), spec(spec) {
  }

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << exp << spec;
  }
};

/*
 *
 */
class SubStringLValue: public LValueExpression {
 protected:
  Identifier *id;
  scoped_ptr<SubStringSpec> substr;

 public:
  SubStringLValue(Identifier *id, SubStringSpec *substr) : id(id), substr(substr) {
  }

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << id << substr;
  }
};

/*
 *
 */
class ArraySubStringLValue: public SubStringLValue {
  scoped_ptr<ExpressionList> elist;

 public:
  ArraySubStringLValue(Identifier *id, ExpressionList *elist, SubStringSpec *substr)
      : SubStringLValue(id, substr), elist(elist) {
  }
  
  Value *calc(Stack *stk) const;

  void list(ostream &stream) const {
    stream << id << elist << substr;
  }
};



/*
enum optype { T_UNUSED, T_CONST, T_UNARY, T_BINARY, T_INTNUM, T_FLOAT,
  T_SUBSTR, T_STRING, T_ID, T_SID, T_SYS, T_SYSS,
  T_EXP_IS_NUM, T_EXP_IS_STRING, T_ARRAY, T_SARRAY
};
*/

// ------------------------------------------------------------------------
// Keyword only expressions: constants or functions without arguments
// ------------------------------------------------------------------------

/*
 *
 */
class KeywordExpression: public Expression {
  using Expression::list;

 protected:
  virtual int getSym() const =0;

 public:
  void list(ostream &stream) const {
    stream << Lexer::getToken(getSym());
  }
};

/*
 *
 */
class EodExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return eodSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class ErrExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return errSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class ErrlineExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return errlineSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class FalseExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return falseSYM;
  }

 public:
  Value *calc(Stack *stk) const {
    return new(stk) IntValue(COMAL_FALSE);
  }
};

/*
 *
 */
class PiExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return piSYM;
  }

 public:
  Value *calc(Stack *stk) const {
    return new(stk) IntValue(COMAL_PI);
  }
};

/*
 *
 */
class TrueExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return trueSYM;
  }

 public:
  Value *calc(Stack *stk) const {
    return new(stk) IntValue(COMAL_TRUE);
  }
};

/*
 *
 */
class DirExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return dirSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class ErrtextExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return errtextSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class KeyExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return keySYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class UnitExpression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return unitSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

// ------------------------------------------------------------------------
// Unary expressions, including built-in functions
// ------------------------------------------------------------------------

/*
 *
 */
class UnaryExpression: public Expression {
 protected:
  scoped_ptr<Expression> exp;
 public:
  UnaryExpression(Expression *exp) : exp(exp) {
  }
  
  Value *funCalc(Stack *stk, FloatFunction *fun) const;

  virtual void compile(Scanner *scanner, Program *program) const {
    exp->compile(scanner, program);
    program->append(new ExpressionInstruction(this));
  }

  virtual void list(ostream &stream, const char *s) const {
    stream << s << exp;
  }

  virtual void list(ostream &stream, int sym) const {
    stream << Lexer::getToken(sym) << '(' << exp << ')';
  }
};


/*
 *
 */
class UnMinusExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  UnMinusExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const { 
    list(stream, "-"); 
  }
};

/*
 *
 */
class UnPlusExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  UnPlusExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;

  void list(ostream &stream) const { 
    list(stream, "+"); 
  }
};

/*
 *
 */
class AbsExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  AbsExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const {
    return funCalc(stk,(FloatFunction *)fabs); 
  }
  
  void list(ostream &stream) const { 
    list(stream, absSYM); 
  }
};

/*
 *
 */
class AcsExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  AcsExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)acos); }
  
  void list(ostream &stream) const { 
    list(stream, acsSYM); 
  }
};

/*
 *
 */
class AsnExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  AsnExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)asin); }
  
  void list(ostream &stream) const { 
    list(stream, asnSYM); 
  }
};

/*
 *
 */
class AtnExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  AtnExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)atan); }
  
  void list(ostream &stream) const { 
    list(stream, atnSYM); 
  }
};

/*
 *
 */
class CosExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  CosExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)cos); }
  
  void list(ostream &stream) const { 
    list(stream, cosSYM); 
  }
};

/*
 *
 */
class DegExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  DegExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, degSYM); 
  }
};

/*
 *
 */
class EofExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  EofExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, eofSYM); 
  }
};

/*
 *
 */
class ExpExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  ExpExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)exp.get()); }
  
  void list(ostream &stream) const { 
    list(stream, expSYM); 
  }
};

/*
 *
 */
class FracExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  FracExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, fracSYM); 
  }
};

/*
 *
 */
class IntExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  IntExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, intSYM); 
  }
};

/*
 *
 */
class LnExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  LnExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)log); }
  
  void list(ostream &stream) const { 
    list(stream, lnSYM); 
  }
};

/*
 *
 */
class LogExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  LogExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)log10); }
  
  void list(ostream &stream) const { 
    list(stream, logSYM); 
  }
};

/*
 *
 */
class NotExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  NotExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, notSYM); 
  }
};

/*
 *
 */
class RadExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  RadExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, radSYM); 
  }
};

/*
 *
 */
class RoundExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  RoundExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)round); }
  
  void list(ostream &stream) const { 
    list(stream, roundSYM); 
  }
};

/*
 *
 */
class SgnExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  SgnExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, sgnSYM); 
  }
};

/*
 *
 */
class SinExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  SinExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)sin); }
  
  void list(ostream &stream) const { 
    list(stream, sinSYM); 
  }
};

/*
 *
 */
class SqrExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  SqrExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)sqrt); }
  
  void list(ostream &stream) const { 
    list(stream, sqrSYM); 
  }
};

/*
 *
 */
class TanExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  TanExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const { return funCalc(stk,(FloatFunction *)tan); }
  
  void list(ostream &stream) const { 
    list(stream, tanSYM); 
  }
};

/*
 *
 */
class ChrExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  ChrExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, chrSYM); 
  }
};

/*
 *
 */
class SpcExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  SpcExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, spcSYM); 
  }
};

/*
 *
 */
class StrExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  StrExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, strSYM); 
  }
};

/*
 *
 */
class InkeyExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  InkeyExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, inkeySYM); 
  }
};

/*
 *
 */
class LenExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  LenExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, lenSYM); 
  }
};

/*
 *
 */
class OrdExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  OrdExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, ordSYM); 
  }
};

/*
 *
 */
class ValExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  ValExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, valSYM); 
  }
};

/*
 *
 */
class LowerExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  LowerExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, lowerSYM); 
  }
};

/*
 *
 */
class UpperExpression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  UpperExpression(Expression *exp): UnaryExpression(exp) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, upperSYM); 
  }
};

// ------------------------------------------------------------------------
// Binary expressions
// ------------------------------------------------------------------------

/*
 *
 */
class BinaryExpression: public Expression {
 protected:
  scoped_ptr<Expression> exp1;
  scoped_ptr<Expression> exp2;
 public:
  BinaryExpression(Expression *exp1, Expression *exp2) : exp1(exp1), exp2(exp2) {
  }

  Value *calc(Stack *stk, Value **v1, Value **v2) const;

  virtual void compile(Scanner *scanner, Program *program) const {
    exp1->compile(scanner, program);
    exp2->compile(scanner, program);
    program->append(new ExpressionInstruction(this));
  }

  void list(ostream &stream, const char *s) const {
    stream << exp1 << s << exp2;
  }

  void list(ostream &stream, int sym) const { 
    stream << exp1 << ' ' << Lexer::getToken(sym) << ' ' << exp2;
 }
};

/*
 *
 */
class BinaryStringExpression: public BinaryExpression {
  using BinaryExpression::calc;
 public:
  BinaryStringExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {}

  StringValue *strCalc(Stack *stk, StringValue **v1, StringValue **v2) const;
};

/*
 *
 */
class BinaryNumExpression: public BinaryExpression {
  using BinaryExpression::calc;
 public:
  BinaryNumExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {}

  Value *funCalc(Stack *stk, BinaryOperatorInt *f1, BinaryOperatorFloat *f2) const;
  Value *funCalc(Stack *stk, BinaryFloatOperatorInt *f1, BinaryOperatorFloat *f2) const;
  Value *funCalc(Stack *stk, BinaryOperatorInt *f1, BinaryIntOperatorFloat *f2) const;
};

// ------------------------------------------------------------------------
// Binary expressions that compare numbers
// ------------------------------------------------------------------------

/*
 *
 */
class BinaryCompareNumExpression: public BinaryExpression {
 public:
  BinaryCompareNumExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {}

  IntValue *funCalc(Stack *stk, BinaryCompareOperatorInt *f1, BinaryCompareOperatorFloat *f2) const;
};

/*
 *
 */
class EqlExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  EqlExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {}

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "="); 
  }
};

/*
 *
 */
class NeqExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  NeqExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<>"); 
  }
};

/*
 *
 */
class LssExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  LssExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<"); 
  }
};

/*
 *
 */
class GtrExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  GtrExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, ">"); 
  }
};

/*
 *
 */
class LeqExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  LeqExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<="); 
  }
};

/*
 *
 */
class GeqExpression: public BinaryCompareNumExpression {
  using BinaryExpression::list;
 public:
  GeqExpression(Expression *exp1, Expression *exp2): BinaryCompareNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, ">="); 
  }
};

// ------------------------------------------------------------------------
// Binary expressions that compare strings
// ------------------------------------------------------------------------

/*
 *
 */
class BinaryCompareStringExpression: public BinaryStringExpression {
 public:
  BinaryCompareStringExpression(Expression *exp1, Expression *exp2): BinaryStringExpression(exp1,exp2) {}

  IntValue *funCalc(Stack *stk, BinaryCompareOperatorString *f1) const;
};

/*
 *
 */
class StringEqlExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringEqlExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "="); 
  }
};

/*
 *
 */
class StringNeqExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringNeqExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<>"); 
  }
};

/*
 *
 */
class StringLssExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringLssExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<"); 
  }
};

/*
 *
 */
class StringGtrExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringGtrExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, ">"); 
  }
};

/*
 *
 */
class StringLeqExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringLeqExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "<="); 
  }
};

/*
 *
 */
class StringGeqExpression: public BinaryCompareStringExpression {
  using BinaryExpression::list;
 public:
  StringGeqExpression(Expression *exp1, Expression *exp2): BinaryCompareStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, ">="); 
  }
};

// ------------------------------------------------------------------------
// Other binary string operations
// ------------------------------------------------------------------------

/*
 *
 */
class StringPlusExpression: public BinaryStringExpression {
  using BinaryExpression::list;
 public:
  StringPlusExpression(Expression *exp1, Expression *exp2): BinaryStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "+"); 
  }
};

/*
 *
 */
class StringTimesExpression: public BinaryExpression {
  using BinaryExpression::list;
  using BinaryExpression::calc;
 public:
  StringTimesExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "*"); 
  }
};

/*
 *
 */
class GetExpression: public BinaryExpression {
  using BinaryExpression::list;
  using BinaryExpression::calc;
 public:
  GetExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {}

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream,  "TODO"); 
  }
};


// ------------------------------------------------------------------------
// Logical binary expressions
// ------------------------------------------------------------------------

/*
 *
 */
class BinaryLogOpExpression: public BinaryExpression {
 public:
  BinaryLogOpExpression(Expression *exp1, Expression *exp2): BinaryExpression(exp1,exp2) {}

  Value *funCalc(Stack *stk, BinaryOperatorInt *f1) const;
};


/*
 *
 */
class AndExpression: public BinaryLogOpExpression {
  using BinaryExpression::list;
 public:
  AndExpression(Expression *exp1, Expression *exp2): BinaryLogOpExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, andSYM); 
  }
};

/*
 *
 */
class AndThenExpression: public BinaryLogOpExpression {
  using BinaryExpression::list;
 public:
  AndThenExpression(Expression *exp1, Expression *exp2): BinaryLogOpExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, andthenSYM); 
  }
};

/*
 *
 */
class OrExpression: public BinaryLogOpExpression {
  using BinaryExpression::list;
 public:
  OrExpression(Expression *exp1, Expression *exp2): BinaryLogOpExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, orSYM); 
  }
};

/*
 *
 */
class OrThenExpression: public BinaryLogOpExpression {
  using BinaryExpression::list;
 public:
  OrThenExpression(Expression *exp1, Expression *exp2): BinaryLogOpExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, orthenSYM); 
  }
};

/*
 *
 */
class EorExpression: public BinaryLogOpExpression {
  using BinaryExpression::list;
 public:
  EorExpression(Expression *exp1, Expression *exp2): BinaryLogOpExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, eorSYM); 
  }
};

// ------------------------------------------------------------------------
// Binary numeric expressions (the "normal" operators)
// ------------------------------------------------------------------------

/*
 *
 */
class PlusExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  PlusExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "+"); 
  }
};

/*
 *
 */
class MinusExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  MinusExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "-"); 
  }
};

/*
 *
 */
class TimesExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  TimesExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "*"); 
  }
};

/*
 *
 */
class DivideExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  DivideExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "/"); 
  }
};

/*
 *
 */
class PowerExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  PowerExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, "^"); 
  }
};

/*
 *
 */
class DivExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  DivExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {}

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, divSYM); 
  }
};

/*
 *
 */
class ModExpression: public BinaryNumExpression {
  using BinaryExpression::list;
 public:
  ModExpression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, modSYM); 
  }
};

/*
 *
 */
class StringInExpression: public BinaryStringExpression {
  using BinaryExpression::list;
 public:
  StringInExpression(Expression *exp1, Expression *exp2): BinaryStringExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, inSYM); 
  }
};

// ------------------------------------------------------------------------
// stkecial cases: the RND function
// ------------------------------------------------------------------------

/*
 *
 */
class Rnd0Expression: public KeywordExpression {
 protected:
  virtual int getSym() const {
    return rndSYM;
  }

 public:
  Value *calc(Stack *stk) const;
};

/*
 *
 */
class Rnd1Expression: public UnaryExpression {
  using UnaryExpression::list;
 public:
  Rnd1Expression(Expression *exp1): UnaryExpression(exp1) {};

  Value *calc(Stack *stk) const;
  
  void list(ostream &stream) const { 
    list(stream, rndSYM); 
  }
};

/*
 *
 */
class Rnd2Expression: public BinaryNumExpression {
 public:
  Rnd2Expression(Expression *exp1, Expression *exp2): BinaryNumExpression(exp1,exp2) {};

  Value *calc(Stack *stk) const;
  void list(ostream &stream) const {
    stream << Lexer::getToken(rndSYM) << '(' << exp1 << ',' << exp2 << ')';
  }
};

/*
 *
 */
class SubExpression: public UnaryExpression {
 public:
  SubExpression(Expression *exp1): UnaryExpression(exp1) {};

  Value *calc(Stack *stk) const;
    
  void list(ostream &stream) const { 
    stream << '(' << exp << ')';
  }
};


}  // namespace opencomal

#endif


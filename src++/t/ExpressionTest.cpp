/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <math.h>
#include <setjmp.h>
#include <signal.h>

#include <iostream>
#include <sstream>

#include "gtest/gtest.h"

#include "Expression.h"
#include "Scanner.h"
#include "Stack.h"
#include "Value.h"

using namespace std;

namespace comal {

Stack *stk;
MemoryPool *p;
Float errormargin=1.0e-12;
jmp_buf gogo;

Expression *integer(const char *s) {
  int n=atoi(s);
  Expression *e1=new(p) IntConstExpression(n);
  int depth=stk->size();
  Value *v;
  IntValue *iv;
  ostringstream buf;

  e1->list(buf);
  EXPECT_EQ(buf.str(), s);
  e1->calc(stk);
  EXPECT_EQ(stk->size()-depth, 1);
  v=(Value *)stk->peek();
  EXPECT_EQ(v->getType(), INTEGER);
  iv=(IntValue *)v;
  EXPECT_EQ(iv->getValue(), n);
  stk->pop();

  return e1;
}

bool compare(Float d, Float e) {
  if (fabs(d-e)<errormargin)
    return true;

  printf("compare %Lg and %Lg returns %Lg\n",d,e,d-e);
  return false;
}

Expression *floot(const char *s) {
  Float n=strtod(s,0);
  Expression *e1=new(p) FloatConstExpression(n,s);
  int depth=stk->size();
  Value *v;
  FloatValue *fv;
  ostringstream buf;

  e1->list(buf);
  EXPECT_EQ(buf.str(), s);
  e1->calc(stk);
  EXPECT_EQ(stk->size()-depth, 1);
  v=(Value *)stk->peek();
  EXPECT_EQ(v->getType(), FLOAT);
  fv=(FloatValue *)v;
  EXPECT_TRUE(compare(fv->getValue(), n));
  stk->pop();

  return e1;
}

Expression *string(const char *s) {
  Expression *e1=new(p) StringConstExpression(new(p) String(s));
  int depth=stk->size();
  Value *v;
  StringValue *sv;

  e1->calc(stk);
  EXPECT_EQ(stk->size()-depth, 1);
  v=(Value *)stk->peek();
  EXPECT_EQ(v->getType(), STRING);
  sv=(StringValue *)v;
  EXPECT_EQ(strcmp(sv->getValue()->getValue(),s), 0);
  stk->pop();

  return e1;
}

void intBinOp(Expression *e1, int result) {
  Value *v;
  IntValue *iv;
  ostringstream buf;

  v=e1->calc(stk);
  e1->list(buf);
  buf << '=';
  v->list(buf);
  buf << " should be: ";
  buf << result;
  cout << buf.str();
  EXPECT_EQ(v->getType(), INTEGER);
  iv=(IntValue *)v;
  EXPECT_EQ(iv->getValue(), result);
  stk->pop();

  Program program;
  Scanner scanner;
  ostringstream buf2;

  e1->compile(&scanner, &program);
  program.list(buf2);
  cout << buf2.str();

  delete e1;
  EXPECT_EQ(p->getSize(), 0);
  EXPECT_TRUE(stk->empty());

}

void strBinOp(Expression *e1, const char * result) {
  Value *v;
  StringValue *sv;
  ostringstream buf;

  v=e1->calc(stk);
  e1->list(buf);
  buf << '=';
  v->list(buf);
  buf << " should be: ";
  buf << result;
  cout << buf.str();
  EXPECT_EQ(v->getType(), STRING);
  sv=(StringValue *)v;
  EXPECT_EQ(strcmp(sv->getValue()->getValue(),result), 0);
  stk->pop();
  delete e1;
  EXPECT_EQ(p->getSize(), 0);
  EXPECT_TRUE(stk->empty());
}

void floatBinOp(Expression *e1, Float result) {
  Value *v;
  FloatValue *fv;
  ostringstream buf;

  v=e1->calc(stk);
  e1->list(buf);
  buf << '=';
  v->list(buf);
  buf << " should be: ";
  buf << result;
  cout << buf;
  EXPECT_EQ(v->getType(), FLOAT);
  fv=(FloatValue *)v;
  EXPECT_TRUE(compare(fv->getValue(),result));
  stk->pop();
  delete e1;
  EXPECT_EQ(p->getSize(), 0);
  EXPECT_TRUE(stk->empty());
}

void dontabort(int) {
  longjmp(gogo,1);
}

TEST(ExpressionTest, One) {
  Expression *e;

  //Stack::setDebug(1);

  stk=new Stack();
  p=new MemoryPool();

  signal(SIGABRT,dontabort);

  if (setjmp(gogo)) goto aap;

  intBinOp(e=new(p)   PlusExpression(integer("42"),string("-10")),32);
aap:
  signal(SIGABRT,SIG_DFL);
  delete e;
  delete stk;
  stk=new Stack();

  intBinOp(new(p)   PlusExpression(integer("42"),integer("-10")),32);
  floatBinOp(new(p) PlusExpression(floot("20"),integer("-10")),10);
  floatBinOp(new(p) PlusExpression(floot("20.5"),integer("-10")),10.5);
  floatBinOp(new(p) PlusExpression(integer("100"),floot("-10")),90);
  floatBinOp(new(p) PlusExpression(integer("90"),floot("0.175")),90.175);
  floatBinOp(new(p) PlusExpression(floot("1.6"),floot("-2.5")),-0.9);

  intBinOp(new(p)   MinusExpression(integer("42"),integer("-10")),52);
  floatBinOp(new(p) MinusExpression(floot("20"),integer("-10")),30);
  floatBinOp(new(p) MinusExpression(floot("20.5"),integer("-10")),30.5);
  floatBinOp(new(p) MinusExpression(integer("100"),floot("-10")),110);
  floatBinOp(new(p) MinusExpression(integer("90"),floot("0.175")),89.825);
  floatBinOp(new(p) MinusExpression(floot("1.6"),floot("-2.5")),4.1);

  intBinOp(new(p)   TimesExpression(integer("42"),integer("-10")),-420);
  floatBinOp(new(p) TimesExpression(floot("20"),integer("-10")),-200);
  floatBinOp(new(p) TimesExpression(floot("20.5"),integer("-10")),-205);
  floatBinOp(new(p) TimesExpression(integer("100"),floot("-10")),-1000);
  floatBinOp(new(p) TimesExpression(integer("90"),floot("0.175")),15.75);
  floatBinOp(new(p) TimesExpression(floot("1.6"),floot("-2.5")),-4);

  floatBinOp(new(p) DivideExpression(integer("42"),integer("-10")),-4.2);
  floatBinOp(new(p) DivideExpression(floot("20"),integer("-10")),-2);
  floatBinOp(new(p) DivideExpression(floot("20.5"),integer("-10")),-2.05);
  floatBinOp(new(p) DivideExpression(integer("100"),floot("-10")),-10);
  floatBinOp(new(p) DivideExpression(integer("90"),floot("0.175")),90/0.175);
  floatBinOp(new(p) DivideExpression(floot("1.6"),floot("-2.5")),1.6/-2.5);

  floatBinOp(new(p) PowerExpression(integer("2"),integer("3")),8);
  floatBinOp(new(p) PowerExpression(integer("2"),integer("-1")),pow(2.0,-1));
  floatBinOp(new(p) PowerExpression(floot("0.5"),integer("2")),0.25);
  floatBinOp(new(p) PowerExpression(floot("-0.5"),integer("2")),0.25);
  floatBinOp(new(p) PowerExpression(floot("-3"),floot("3")),-27);

  intBinOp(new(p)   DivExpression(integer("42"),integer("10")),4);
  intBinOp(new(p)   DivExpression(integer("-12"),integer("5")),-2);
  intBinOp(new(p)   DivExpression(integer("-20"),integer("-10")),2);
  intBinOp(new(p)   DivExpression(floot("-21.5"),integer("-4")),5);
  intBinOp(new(p)   DivExpression(floot("-21.5"),floot("-4.8")),5);

  intBinOp(new(p)   ModExpression(integer("42"),integer("10")),2);
  intBinOp(new(p)   ModExpression(integer("-12"),integer("5")),-2);
  intBinOp(new(p)   ModExpression(integer("-20"),integer("-10")),0);
  intBinOp(new(p)   ModExpression(floot("-21.5"),integer("-4")),-1);
  intBinOp(new(p)   ModExpression(floot("-21.5"),floot("-4.8")),-1);

  intBinOp(new(p)   EqlExpression(integer("42"),integer("-10")),0);
  intBinOp(new(p)   EqlExpression(integer("42"),integer("42")),1);
  intBinOp(new(p)   EqlExpression(floot("42"),integer("2")),0);
  intBinOp(new(p)   EqlExpression(floot("42"),floot("2")),0);
  intBinOp(new(p)   EqlExpression(floot("42"),floot("42")),1);
  intBinOp(new(p)   EqlExpression(floot("2"),floot("42")),0);
  intBinOp(new(p)   EqlExpression(floot("42.12345"),floot("42.12345")),1);
  intBinOp(new(p)   EqlExpression(floot("0"),floot("-0")),1);
  intBinOp(new(p)   EqlExpression(floot("-2"),floot("-42")),0);
  intBinOp(new(p)   EqlExpression(integer("-42"),floot("-42")),1);

  intBinOp(new(p)   NeqExpression(integer("42"),integer("-10")),1);
  intBinOp(new(p)   NeqExpression(integer("42"),integer("42")),0);
  intBinOp(new(p)   NeqExpression(floot("42"),integer("2")),1);
  intBinOp(new(p)   NeqExpression(floot("42"),floot("2")),1);
  intBinOp(new(p)   NeqExpression(floot("42"),floot("42")),0);
  intBinOp(new(p)   NeqExpression(floot("2"),floot("42")),1);
  intBinOp(new(p)   NeqExpression(floot("42.12345"),floot("42.12345")),0);
  intBinOp(new(p)   NeqExpression(floot("0"),floot("-0")),0);
  intBinOp(new(p)   NeqExpression(floot("-2"),floot("-42")),1);
  intBinOp(new(p)   NeqExpression(integer("-42"),floot("-42")),0);

  intBinOp(new(p)   LssExpression(integer("42"),integer("-10")),0);
  intBinOp(new(p)   LssExpression(integer("42"),integer("42")),0);
  intBinOp(new(p)   LssExpression(floot("42"),integer("2")),0);
  intBinOp(new(p)   LssExpression(floot("2"),floot("42")),1);
  intBinOp(new(p)   LssExpression(floot("42"),floot("42")),0);
  intBinOp(new(p)   LssExpression(floot("2"),floot("42")),1);
  intBinOp(new(p)   LssExpression(floot("42.12345"),floot("42.12345")),0);
  intBinOp(new(p)   LssExpression(floot("0"),floot("-0")),0);
  intBinOp(new(p)   LssExpression(floot("-2"),floot("-42")),0);
  intBinOp(new(p)   LssExpression(integer("-42"),floot("-42")),0);

  intBinOp(new(p)   GtrExpression(integer("42"),integer("-10")),1);
  intBinOp(new(p)   GtrExpression(integer("42"),integer("42")),0);
  intBinOp(new(p)   GtrExpression(floot("42"),integer("2")),1);
  intBinOp(new(p)   GtrExpression(floot("2"),floot("42")),0);
  intBinOp(new(p)   GtrExpression(floot("42"),floot("42")),0);
  intBinOp(new(p)   GtrExpression(floot("2"),floot("42")),0);
  intBinOp(new(p)   GtrExpression(floot("42.12345"),floot("42.12345")),0);
  intBinOp(new(p)   GtrExpression(floot("0"),floot("-0")),0);
  intBinOp(new(p)   GtrExpression(floot("-2"),floot("-42")),1);
  intBinOp(new(p)   GtrExpression(integer("-42"),floot("-42")),0);

  intBinOp(new(p)   GeqExpression(integer("42"),integer("-10")),1);
  intBinOp(new(p)   GeqExpression(integer("42"),integer("42")),1);
  intBinOp(new(p)   GeqExpression(floot("42"),integer("2")),1);
  intBinOp(new(p)   GeqExpression(floot("2"),floot("42")),0);
  intBinOp(new(p)   GeqExpression(floot("42"),floot("42")),1);
  intBinOp(new(p)   GeqExpression(floot("2"),floot("42")),0);
  intBinOp(new(p)   GeqExpression(floot("42.12345"),floot("42.12345")),1);
  intBinOp(new(p)   GeqExpression(floot("0"),floot("-0")),1);
  intBinOp(new(p)   GeqExpression(floot("-2"),floot("-42")),1);
  intBinOp(new(p)   GeqExpression(integer("-42"),floot("-42")),1);

  intBinOp(new(p)   LeqExpression(integer("42"),integer("-10")),0);
  intBinOp(new(p)   LeqExpression(integer("42"),integer("42")),1);
  intBinOp(new(p)   LeqExpression(floot("42"),integer("2")),0);
  intBinOp(new(p)   LeqExpression(floot("2"),floot("42")),1);
  intBinOp(new(p)   LeqExpression(floot("42"),floot("42")),1);
  intBinOp(new(p)   LeqExpression(floot("2"),floot("42")),1);
  intBinOp(new(p)   LeqExpression(floot("42.12345"),floot("42.12345")),1);
  intBinOp(new(p)   LeqExpression(floot("0"),floot("-0")),1);
  intBinOp(new(p)   LeqExpression(floot("-2"),floot("-42")),0);
  intBinOp(new(p)   LeqExpression(integer("-42"),floot("-42")),1);

  strBinOp(new(p) StringPlusExpression(string("Hello"), new(p) StringPlusExpression(string(" "),string("World"))),"Hello World");
  strBinOp(new(p) StringPlusExpression(string(""), string("")),"");
  strBinOp(new(p) StringPlusExpression(string("aap"), string("")),"aap");
  strBinOp(new(p) StringPlusExpression(string(""), string("xml")),"xml");

  strBinOp(new(p) StringTimesExpression(string(""), integer("5")),"");
  strBinOp(new(p) StringTimesExpression(string("a"), integer("0")),"");
  strBinOp(new(p) StringTimesExpression(string("a"), integer("-10")),"");
  strBinOp(new(p) StringTimesExpression(string("a"), integer("5")),"aaaaa");
  strBinOp(new(p) StringTimesExpression(string("Ab"), integer("2")),"AbAb");

  intBinOp(new(p) StringInExpression(string(""),string("")),1);
  intBinOp(new(p) StringInExpression(string(""),string("aap")),1);
  intBinOp(new(p) StringInExpression(string("p"),string("aap")),3);
  intBinOp(new(p) StringInExpression(string("a"),string("aap")),1);
  intBinOp(new(p) StringInExpression(string("b"),string("aap")),0);
  intBinOp(new(p) StringInExpression(string("merel"),string("aap")),0);
  intBinOp(new(p) StringInExpression(string("visser"),string("merel Visser")),0);
  intBinOp(new(p) StringInExpression(string("Visser"),string("merel Visser")),7);

  intBinOp(new(p) StringEqlExpression(string(""),string("")),1);
  intBinOp(new(p) StringEqlExpression(string("aap"),string("aap")),1);
  intBinOp(new(p) StringEqlExpression(string("Aap"),string("aap")),0);
  intBinOp(new(p) StringEqlExpression(string("Aap"),string("")),0);
  intBinOp(new(p) StringEqlExpression(string(""),string("aap")),0);
  intBinOp(new(p) StringEqlExpression(string("Arfle"),string("Arfle")),1);

  intBinOp(new(p) StringNeqExpression(string(""),string("")),0);
  intBinOp(new(p) StringNeqExpression(string("aap"),string("aap")),0);
  intBinOp(new(p) StringNeqExpression(string("Aap"),string("aap")),1);
  intBinOp(new(p) StringNeqExpression(string("Aap"),string("")),1);
  intBinOp(new(p) StringNeqExpression(string(""),string("aap")),1);
  intBinOp(new(p) StringNeqExpression(string("Arfle"),string("Arfle")),0);

  intBinOp(new(p) StringLssExpression(string(""),string("")),0);
  intBinOp(new(p) StringLssExpression(string("aap"),string("aap")),0);
  intBinOp(new(p) StringLssExpression(string("Aap"),string("aap")),1);
  intBinOp(new(p) StringLssExpression(string("Aap"),string("")),0);
  intBinOp(new(p) StringLssExpression(string(""),string("aap")),1);
  intBinOp(new(p) StringLssExpression(string("a"),string("b")),1);
  intBinOp(new(p) StringLssExpression(string("b"),string("a")),0);

  intBinOp(new(p) StringGtrExpression(string("a"),string("b")),0);
  intBinOp(new(p) StringGtrExpression(string("b"),string("a")),1);
  intBinOp(new(p) StringGtrExpression(string("a"),string("a")),0);
  intBinOp(new(p) StringGtrExpression(string("Aap"),string("aap")),0);
  intBinOp(new(p) StringGtrExpression(string("aap"),string("Aap")),1);
  intBinOp(new(p) StringGtrExpression(string(""),string("Aap")),0);
  intBinOp(new(p) StringGtrExpression(string("Aap"),string("")),1);

  intBinOp(new(p) StringLeqExpression(string("a"),string("b")),1);
  intBinOp(new(p) StringLeqExpression(string("b"),string("a")),0);
  intBinOp(new(p) StringLeqExpression(string("a"),string("a")),1);
  intBinOp(new(p) StringLeqExpression(string("Aap"),string("aap")),1);
  intBinOp(new(p) StringLeqExpression(string("aap"),string("Aap")),0);
  intBinOp(new(p) StringLeqExpression(string(""),string("Aap")),1);
  intBinOp(new(p) StringLeqExpression(string("Aap"),string("")),0);

  intBinOp(new(p) StringGeqExpression(string("a"),string("b")),0);
  intBinOp(new(p) StringGeqExpression(string("b"),string("a")),1);
  intBinOp(new(p) StringGeqExpression(string("a"),string("a")),1);
  intBinOp(new(p) StringGeqExpression(string("Aap"),string("aap")),0);
  intBinOp(new(p) StringGeqExpression(string("aap"),string("Aap")),1);
  intBinOp(new(p) StringGeqExpression(string(""),string("Aap")),0);
  intBinOp(new(p) StringGeqExpression(string("Aap"),string("")),1);
}

}  // namespace comal

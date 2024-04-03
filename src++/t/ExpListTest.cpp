/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <sstream>

#include "gtest/gtest.h"

#include "Expression.h"

using namespace boost;
using namespace std;

namespace comal {

class ExpressionListTest: public ::testing::Test {
 protected:
  void SetUp() {
    list = new(&pool) ExpressionList();
  }

  void TearDown() {
    delete list;
  }

  ExpressionList *list;
  MemoryPool pool;
  ostringstream buf;
};

TEST_F(ExpressionListTest, BasicTest) {
	list->list(buf, ',');
	EXPECT_EQ(buf.str(), "()");
}

TEST_F(ExpressionListTest, FormatSingleExpression) {
	list->push_back(new(&pool) PlusExpression(
      new(&pool) IntConstExpression(42),
      new(&pool) IntConstExpression(-10)));
	
	list->list(buf, ',');
	EXPECT_EQ(buf.str(), "(42+-10)");
}

TEST_F(ExpressionListTest, FormatMultipleExpressions) {
	list->push_back(new(&pool) PlusExpression(
      new(&pool) IntConstExpression(42),
      new(&pool) IntConstExpression(-10)));
	list->push_back(new(&pool) TimesExpression(
      new(&pool) IntConstExpression(5),
      new(&pool) IntConstExpression(8)));

	list->list(buf, ':');
	EXPECT_EQ(buf.str(),"(42+-10:5*8)");
}

}  // namespace comal

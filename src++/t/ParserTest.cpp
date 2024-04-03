/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2011 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <sstream>
#include <string>

#include "gtest/gtest.h"

#include "Parser.h"
#include "Line.h"

using namespace std;

namespace comal {

static const string line10("10   print      \"Hello World\"//test");
static const string check10("    10 PRINT \"Hello World\" //test");

TEST(ParserTest, SimeplTest) {
	Parser::parse(line10.c_str());

  ostringstream buf;
	Line *line = (Line *)Parser::getParseItem();

	EXPECT_TRUE(line != NULL);

	buf << line;

	EXPECT_EQ(check10, buf.str());
	EXPECT_EQ(10, line->getLineNumber());
}

}  // namespace comal

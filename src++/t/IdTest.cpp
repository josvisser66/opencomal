/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <string.h>

#include "gtest/gtest.h"

#include "Identifier.h"
#include "System.h"

using namespace comal;

TEST(IdentifierTest, IdentifierEquality) {
  EXPECT_EQ(Identifier::search("a#"),
	          Identifier::search("a#"));

  EXPECT_EQ(Identifier::search("test$"),
	          Identifier::search("TEST$"));
}

TEST(IdentifierTest, IdentifierOnAndOff) {
  Identifier *on = Identifier::search("ON");
  Identifier *off = Identifier::search("OFF");

  EXPECT_EQ(on->getName(), "on");
  EXPECT_EQ(off->getName(), "off");
}

TEST(IdentifierTest, IdentifierInequality) {
  EXPECT_NE(Identifier::search("a"),
	          Identifier::search("a#"));

  EXPECT_NE(Identifier::search("a$"),
	          Identifier::search("a#"));

  EXPECT_NE(Identifier::search("a"),
	          Identifier::search("a$"));
}

TEST(IdentifierTest, IdentifierTypes) {
  EXPECT_EQ(INTEGER, Identifier::search("a#")->getType());
  EXPECT_EQ(STRING, Identifier::search("a$")->getType());
  EXPECT_EQ(FLOAT, Identifier::search("a")->getType());
}

TEST(IdentifierTest, IdentifierNames) {
  EXPECT_EQ(Identifier::search("a$")->getName(), "a$");
}

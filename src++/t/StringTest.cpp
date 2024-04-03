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
#include <string.h>

#include "gtest/gtest.h"
#include "CString.h"

namespace comal {

#define SEGMENT (sizeof(StringSegment))
#define STRING (sizeof(String))

TEST(StringTest, One) {
	MemoryPool p;

	EXPECT_EQ(p.getSize(), 0);

	String *s1 = new(&p) String("Hello there",5);

	EXPECT_EQ(p.getSize(), SEGMENT + STRING + 6);
	EXPECT_EQ(s1->getValueAsString(), "Hello");

	String *s2 = new(&p) String(s1);

	EXPECT_EQ(p.getSize(), SEGMENT + 2 * STRING + 6);
	EXPECT_EQ(strcmp(s2->getValue(),"Hello"), 0);

	s2->setValue("World");
	EXPECT_EQ(s1->getValueAsString(), "Hello");
	EXPECT_EQ(s2->getValueAsString(), "World");
	EXPECT_EQ(p.getSize(), 2 * SEGMENT + 2 * STRING + 2 * 6);

	delete s1;
	EXPECT_EQ(p.getSize(), SEGMENT + STRING + 6);

	String *s3=new(&p) String("",1);

	s3->setValue("Hello There");
	EXPECT_EQ(s3->getValueAsString(), "H");
	EXPECT_EQ(p.getSize(), 2 * SEGMENT + 2 * STRING + 6 + 2);

	delete s2;
	delete s3;
	EXPECT_EQ(p.getSize(), 0);

	String *s4=new(&p) String("Hello");
	String *s5=new(&p) String("World");

	s4->append(" ");
	s4->append(s5);
	EXPECT_EQ(s4->getValueAsString(), "Hello World");
	EXPECT_EQ(s5->getValueAsString(), "World");

	delete s4;
	delete s5;
	EXPECT_EQ(p.getSize(), 0);
}

}  // namespace comal

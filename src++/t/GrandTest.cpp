/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include "DirectoryTest.h"

#include "boost/scoped_ptr.hpp"

#include "Parser.h"
#include "Line.h"
#include "Segment.h"
#include "Scanner.h"

namespace opencomal {

const bool debug = false;

class GrandTest: public DirectoryTest {
 protected:
  MemoryPool pool2;

  void checkFile(const char *filename,
                 const vector<string> &content) {
    EXPECT_EQ(pool.getSize(), 0);
    EXPECT_EQ(pool2.getSize(), 0);

    scoped_ptr<Segment> seg1(new(&pool) Segment());
    scoped_ptr<Segment> seg2(new(&pool2) Segment());
    size_t pool_min_size = pool.getSize();
    size_t pool2_min_size = pool2.getSize();
    size_t total_size = 0;

    EXPECT_EQ(pool_min_size, pool2_min_size);
    EXPECT_EQ(pool_min_size, sizeof(Segment));

    for (vector<string>::const_iterator iter = content.begin();
         iter != content.end();
         ++iter) {
      const char *s = iter->c_str();

      // Test: Adds the line to segment 1 and removes it.
      Line *line = parseLine(s);

      EXPECT_TRUE(line != NULL);

      size_t line_size1 = parse_pool->getSize();

      EXPECT_EQ(pool.getSize(), pool_min_size);
      seg1->addLine(line);
      EXPECT_EQ(parse_pool->getSize(), 0);
      EXPECT_EQ(pool.getSize(), line_size1 + pool_min_size);
      seg1->deleteLine(line->getLineNumber());
      EXPECT_EQ(pool.getSize(), pool_min_size);

      // Adds this line to segment 2 to prepare for other tests.
      line = parseLine(s);

      size_t line_size2 = parse_pool->getSize();

      seg2->addLine(line);
      EXPECT_EQ(line_size1, line_size2);
      total_size += line_size1;
    }

    // Test: Pool sizes
    EXPECT_EQ(pool.getSize(), pool_min_size);
    EXPECT_EQ(pool2.getSize(), total_size + pool2_min_size);

    // Test: Program scans correctly
    Scanner scanner;

    scanner.scan(seg2.get());
    EXPECT_FALSE(scanner.getError());
    seg2->indent();

    ostringstream buf;

    seg2->list(buf);
    //puts(buf.toString());

    // Test: Program compiles correctly
    Program *prog = seg2->compile();

    EXPECT_TRUE(prog != NULL);

    prog->list(buf);
    // puts(buf.toString());

    // Test: Delete lines
    seg2->deleteLines(1, 20000);
    EXPECT_EQ(pool2.getSize(), pool2_min_size);
  }
};

TEST_F(GrandTest, Tests) {
	checkDir("../../samples/tests");
}

TEST_F(GrandTest, Examples) {
	checkDir("../../samples/examples");
}

}  // namespace opencomal

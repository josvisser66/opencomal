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

#include "DirectoryTest.h"

#include "Lexer.h"
#include "Parser.h"
#include "ParserTab.h"
#include "Statement.h"
#include "Line.h"
#include "Segment.h"
#include "Scanner.h"

using namespace std;

namespace comal {

class SegmentTest: public DirectoryTest {
 protected:
  void checkFile(const char *filename, const vector<string> &content) {
    int count = 0;
    int firstLineNo = 0;
    Scanner scanner;
    scoped_ptr<Segment> seg(new(&pool) Segment());

    for (vector<string>::const_iterator iter = content.begin();
         iter != content.end();
         ++iter) {
      Line *line = parseLine(*iter);
      ostringstream buf;

      buf << line;
      seg->addLine(line);
      ++count;

      if (firstLineNo == 0)
        firstLineNo = line->getLineNumber();
    }

    ostringstream buf;

    seg->indent();
    seg->list(buf);
    // printf("Program listing:\n%s\n",buf.toString());
    scanner.scan(seg.get());
    EXPECT_FALSE(scanner.getError());

    EXPECT_EQ(seg->getNumberOfLines(), count);
    seg->deleteLine(firstLineNo);
    EXPECT_EQ(seg->getNumberOfLines(), count - 1);
    seg->deleteLines(1,200000);
    EXPECT_EQ(seg->getNumberOfLines(), 0);
    // pool.dump();
  }
};

TEST_F(SegmentTest, Tests) {
  checkDir("../../samples/tests");
}

TEST_F(SegmentTest, Examples) {
  checkDir("../../samples/examples");
}

}  // namespace comal

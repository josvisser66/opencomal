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
#include "Segment.h"
#include "Scanner.h"

namespace opencomal {

class ScanTest: public DirectoryTest {
 protected:
  void checkFile(const char *filename, const vector<string> &content) {
    Scanner scanner;
    ostringstream buf;
    size_t memuse = pool.getSize();
    Segment *seg = new(&pool) Segment();

    for (vector<string>::const_iterator iter = content.begin();
         iter != content.end();
         ++iter)
      seg->addLine(parseLine(*iter));

    seg->indent();
    seg->list(buf);
    cout << filename << endl;
    cout << buf.str();

    scanner.scan(seg);

    if (scanner.getError())
      scanner.giveError();

    if (strstr(filename, "fail") == NULL) {
      EXPECT_FALSE(scanner.getError());
    } else {
      EXPECT_TRUE(scanner.getError());
    }

    seg->deleteLines(1, 200000);
    EXPECT_EQ(seg->getNumberOfLines(), 0);
    delete seg;

    EXPECT_EQ(pool.getSize(), memuse);
  }
};

TEST_F(ScanTest, CheckDirectoryScanD) {
  checkDir("scan.d");
  //checkFile("scan.d/case1.lst");
}

}  // namespace opencomal

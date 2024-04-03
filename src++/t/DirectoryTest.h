/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2011 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef OPENCOMAL_TEST_DIRECTORY_TEST_H_
#define OPENCOMAL_TEST_DIRECTORY_TEST_H_

//#include <sys/types.h>
//#include <dirent.h>

#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include "boost/filesystem.hpp"
#include "gtest/gtest.h"

#include "Memory.h"
#include "Line.h"

using namespace boost::filesystem;
using namespace std;

namespace opencomal {

class DirectoryTest: public ::testing::Test {
 protected:
  void SetUp() {
    initial_pool_size = pool.getSize();
  }

  void TearDown() {
    // Has all memory used in the test been released?
    EXPECT_EQ(initial_pool_size, pool.getSize());
  }

  MemoryPool pool;
  size_t initial_pool_size;

  virtual void checkFile(const char *filename,
                         const vector<string> &content) =0;

  void checkFile(const char *filename) {
    ifstream in(filename);
    vector<string> content;

    while (!in.eof()) {
      char s[256];

      in.getline(s, 255);

      if (!empty_line(s))
        content.push_back(s);
    }

    checkFile(filename, content);
  }

  void checkDir(const char *dirName) {
    path dir(dirName);

    for (recursive_directory_iterator iter(dir); 
         iter != recursive_directory_iterator();
         ++iter) {
      string extension = iter->path().extension();

      if (extension == ".prl" || extension == ".lst")
        checkFile(iter->path().native_file_string().c_str());
    }
  }

  // Helper function
  static bool empty_line(const string &s) {
    for (string::const_iterator iter = s.begin(); iter != s.end(); ++iter)
      if (*iter != ' ' && *iter != '\r' && *iter != '\n')
        return false;

    return true;
  }

  //
  Line *parseLine(const string &s) {
    EXPECT_EQ(parse_pool->getSize(), 0);
	  Parser::parse(s.c_str());

    Line *line = (Line *)(Parser::getParseItem());

	  EXPECT_TRUE(line != NULL) << s;

    return line;
  }

};

}  // namespace opencomal

#endif  // OPENCOMAL_TEST_DIRECTORY_TEST_H_

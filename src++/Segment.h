/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SEGMENT
#define HEADER_SEGMENT

#include <map>

#include "Object.h"
#include "Program.h"
#include "Line.h"

using namespace std;

namespace opencomal {

class Scanner;

/*
 *
 */
class Segment: public PooledObject {
  typedef map<int, Line *> map_type;

	map_type map;
	int numberOfLines;
	MemoryPool *pool;
public:
	Segment() { 
    pool = getPool(); 
  }

	~Segment();

	Line *getLine(int lineNumber);
	Line *getLastLine();
	void addLine(Line *line);
	void deleteLine(int number);
	void deleteLines(int from, int to);
	void renumber(int from, int step);
	void scan(Scanner *scanner) const;
	void list(ostream &stream);
	void indent();
  Program *compile();

	int getNumberOfLines() { 
    return map.size(); 
  }
};

}  // namespace opencomal

#endif

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <iostream>
#include <sstream>

#include "System.h"
#include "Scanner.h"
#include "Segment.h"

namespace opencomal {

/*
 *
 */
Segment::~Segment() {
  // TODO: implement me
}

/*
 *
 */
Line *Segment::getLine(int lineNumber) {
  map_type::iterator iter;

  iter=map.find(lineNumber);

  if (iter==map.end())
    return NULL;

  return iter->second;
}

/*
 *
 */
Line *Segment::getLastLine() {
  if (map.empty())
    return NULL;

  map_type::const_reverse_iterator iter = map.rend();
  ++iter;

  return iter->second;
}


/*
 *
 */
void Segment::addLine(Line *line) {
  if (line == NULL)
    return;

  soft_assert(line->getPool()==parse_pool);

  // Nasty place to do this
  pool->import(parse_pool);
  
  int lineNumber = line->getLineNumber();
  map_type::iterator iter = map.find(lineNumber);

  if (iter==map.end()) {
    map[lineNumber] = line;
  } else {
    delete iter->second;
    iter->second = line;
  }
}

/*
 *
 */
void Segment::deleteLine(int lineNumber) {
  map_type::iterator iter;
  Line *line;

  iter=map.find(lineNumber);

  if (iter==map.end())
    return;

  line=(*iter).second;
  map.erase(iter);
  delete line;
}

/*
 *
 */
void Segment::deleteLines(int from, int to) {
  map_type::iterator walk, work;
  Line *line;

  for (walk=map.lower_bound(from); walk!=map.end() && (*walk).first<=to; walk=work) {
    work=walk;
    ++work;

    line=(*walk).second;
    map.erase(walk);
    delete line;
  }
}       

/**
 *
 */
void Segment::list(ostream &stream) {
  for (map_type::iterator walk = map.begin(); walk != map.end(); ++walk) {
    walk->second->list(stream);
    stream << endl;
  }
}

/**
 *
 */
void Segment::indent() {
  int indent=0;

  for (map_type::iterator walk = map.begin(); walk != map.end(); ++walk)
    walk->second->indent(&indent);
}

/**
 *
 */
void Segment::scan(Scanner *scanner) const {
  for (map_type::const_iterator walk = map.begin();
       walk != map.end() && !scanner->getError(); ++walk) {
    ostringstream buf;

    buf << walk->second;
    cout << buf.str() << endl;
    walk->second->scan(scanner);
  }
}

/**
 *
 */
Program *Segment::compile() {
  Scanner scanner;

  scanner.scan(this);

  if (scanner.getError()) {
    scanner.giveError();

    return NULL;
  }

  Program *program = new Program();

  for (map_type::iterator walk = map.begin(); walk != map.end(); ++walk)
    walk->second->compile(&scanner, program);

  return program;
}

}  // namespace opencomal

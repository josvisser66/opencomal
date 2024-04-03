/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>

#include "boost/scoped_ptr.hpp"

#include "Lexer.h"
#include "Parser.h"
#include "ParserTab.h"
#include "Statement.h"
#include "Line.h"
#include "Segment.h"
#include "Scanner.h"

using namespace comal;

StringBuffer *buf=new StringBuffer();
Line *line;
MemoryPool *pool;
size_t stdmem;

int empty_line(char *s) {
	while (*s) {
		if (*s!=' ' && *s!='\r' && *s!='\n')
			return 0;

		s++;
	}

	return 1;
}

void checkFile(char *fileName) {
	FILE *fin;
	char s[256];
	int count=0;
	Scanner scanner;
	StringBuffer b;
  boost::scoped_ptr<Segment> seg(new(pool) Segment());

	printf("\nReading file: %s\n\n",fileName);
	fin=fopen(fileName,"r");
	assert(fin!=0);

	while (!feof(fin)) {
		if (!fgets(s,255,fin))
			break;

		if (empty_line(s))
			continue;

		Parser::parse(s);
		line=(Line *)(Parser::getParseItem());
		assert(line!=0);
		seg->addLine(line);
		count++;
	}

  Program *p = seg->compile();

  if (p == NULL) {
    seg->list(&b);
    puts(b.toString());
  }

  assert(p != NULL);

  p->list(&b);
  puts(b.toString());
}

void checkDir(const char *dir) {
	DIR *d;
	struct dirent *de;
	char name[80];
	char *s;

	d=opendir(dir);
	assert(d!=0);

	while ((de=readdir(d))) {
		s=strcpy(name,de->d_name);
		strsep(&s,".");

		if (s && (strcmp(s,"lst")==0 || strcmp(s,"prl")==0)) {
			strcpy(name,dir);
			strcat(name,"/");
			strcat(name,de->d_name);
			checkFile(name);
		}
	}

	closedir(d);
}

int main(int argc, char *argv[]) {
	extern int yydebug;

	//yydebug=1;

	pool=new MemoryPool();
	assert(pool->getSize()==0);
	stdmem=pool->getSize();

	// MemoryPool::setDebug(1);
	checkDir("../../samples/tests");
}

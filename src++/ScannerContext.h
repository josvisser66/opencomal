/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2005 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SCANNERCONTEXT
#define HEADER_SCANNERCONTEXT

#include <stack>

using namespace std;

namespace opencomal {

/*
 *
 */
class ScannerContext {
public:
	bool allowed(int sym) =0;
	bool endsContext(int sym) =0;
};

/*
 *
 */
typedef stack<ScannerContext *> ScannerContextStack;

/*
 *
 */
class ScannerContextRoot: public ScannerContext {
public:
	bool allowed(int sym) { return true; }
	bool endsContext(int sym) { return false; }
};

}  // namespace opencomal

#endif


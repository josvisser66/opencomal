/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_PARSERTAB
#define HEADER_PARSERTAB

#include <list>

#include "Parser.h"
#include "Types.h"

namespace opencomal {

class ArrayDescriptor;
class ArrayDescriptorList;
class Assignment;
class AssignmentList;
class Command;
class Expression;
class ExpressionList;
class External;
class FileDesignator;
class Identifier;
class LValueExpression;
class LValueExpressionList;
class OneDimension;
class Parm;
class ParmList;
class ParseItem;
class PrintItem;
class PrintItemList;
class Statement;
class String;
class SubStringExpression;
class SubStringSpec;
class WhenItem;
class WhenItemList;

typedef std::list<Identifier *> IdentifierList;

}  // namespace opencomal

#ifndef OPENCOMAL_PARSER
using namespace opencomal;
#include "Parser.tab.h"
#endif

#endif

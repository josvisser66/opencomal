/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_COMMAND
#define HEADER_COMMAND

#include "Parser.h"

namespace opencomal {

/*
 *
 */
class Command: public ParseItem {
 public:
  virtual ~Command() {
  }
};

/*
 *
 */
class QuitCommand: public Command {
 public:
};

/*
 *
 */
class ListCommand: public Command {
  String *filename;
 public:
  ListCommand(String *filename) { this->filename=filename; }
};

/*
 *
 */
class ListIdCommand: public ListCommand {
  Identifier *id;
 public:
  ListIdCommand(Identifier *id): ListCommand(0) { this->id=id; }
  ListIdCommand(Identifier *id, String *filename): ListCommand(filename) { this->id=id; }
};

/*
 *
 */
class ListLinesCommand: public ListCommand {
  int from;
  int to;
 public:
  ListLinesCommand(int from, int to): ListCommand(0) { this->from=from; this->to=to; }
  ListLinesCommand(String *filename): ListCommand(filename) { this->from=0; this->to=0; }
  ListLinesCommand(int from, int to, String *filename): ListCommand(filename) { this->from=from; this->to=to; }
};

/*
*
*/
class SaveCommand: public Command {
  String *filename;
 public:
  SaveCommand(String *str) { filename=str; }
};

/*
*
*/
class LoadCommand: public Command {
  String *filename;
 public:
  LoadCommand(String *str) { filename=str; }
};

/*
*
*/
class EnterCommand: public Command {
  String *filename;
 public:
  EnterCommand(String *str) { filename=str; }
};

/*
*
*/
class EnvCommand: public Command {
  Identifier *id;
 public:
  EnvCommand(Identifier *id) { this->id=id; }
};

/*
*
*/
class RunCommand: public Command {
 public:
};

/*
*
*/
class CompileCommand: public Command {
  String *filename;
 public:
  CompileCommand(String *str) { filename=str; }
};

/*
*
*/
class NewCommand: public Command {
 public:
};

/*
*
*/
class ScanCommand: public Command {
 public:
};

/*
*
*/
class AutoCommand: public Command {
  int from;
  int to;
 public:
  AutoCommand(int from, int to) { this->from=from; this->to=to; }
};

/*
*
*/
class ContCommand: public Command {
 public:
};

/*
*
*/
class DelCommand: public Command {
  int from;
  int to;
 public:
  DelCommand(int from, int to) { this->from=from; this->to=to; }
};

/*
*
*/
class EditCommand: public Command {
  int from;
  int to;
 public:
  EditCommand(int from, int to) { this->from=from; this->to=to; }
};

/*
*
*/
class RenumberCommand: public Command {
  int start;
  int step;
 public:
  RenumberCommand(int start, int step) { this->start=start; this->step=step; }
};

}  // namespace opencomal

#endif


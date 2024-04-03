/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#ifndef HEADER_SIMPLESTATEMENT
#define HEADER_SIMPLESTATEMENT

#include "boost/scoped_ptr.hpp"

using namespace boost;

namespace opencomal {

/*
 *
 */
class ExecStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return execSYM;
  }

 public:
  ExecStatement(Expression *exp) : ExpressionStatement(exp) {
  }
};


/*
 *
 */
class NullStatement: public Statement {
 protected:
  virtual int getSym() const {
    return nullSYM;
  }

 public:
  virtual bool allowedInCase() const {
    return true;
  }
};

/*
 *
 */
class EndStatement: public Statement {
 protected:
  virtual int getSym() const {
    return endSYM;
  }
};

/*
 *
 */
class PageStatement: public Statement {
 protected:
  virtual int getSym() const {
    return pageSYM;
  }
};

/*
 *
 */
class ChdirStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return chdirSYM;
  }

 public:
  ChdirStatement(Expression *dir) : ExpressionStatement(dir) {
  }
};

/*
 *
 */
class RmdirStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return rmdirSYM;
  }

 public:
  RmdirStatement(Expression *dir) : ExpressionStatement(dir) {
  }
};

/*
 *
 */
class MkdirStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return mkdirSYM;
  }

 public:
  MkdirStatement(Expression *dir) : ExpressionStatement(dir) {
  }
};

/*
 *
 */
class DelStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return delSYM;
  }

 public:
  DelStatement(Expression *filename) : ExpressionStatement(filename) {
  }
};

/*
 *
 */
class DirStatement: public Statement {
 protected:
  virtual int getSym() const {
    return dirSYM;
  }
};

/*
 *
 */
class DirExpressionStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return dirSYM;
  }

 public:
  DirExpressionStatement(Expression *filename)
      : ExpressionStatement(filename) {
  }
};

/*
 *
 */
class UnitStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return unitSYM;
  }

 public:
  UnitStatement(Expression *unit) : ExpressionStatement(unit) {
  }
};

/*
 *
 */
class DimStatement: public Statement {
 protected:
  scoped_ptr<ArrayDescriptorList> alist;

  virtual int getSym() const {
    return dimSYM;
  }

 public:
  DimStatement(ArrayDescriptorList *alist) : alist(alist) {
  }
};


/*
 *
 */
class StaticStatement: public DimStatement {
 protected:
  virtual int getSym() const {
    return staticSYM;
  }

 public:
  StaticStatement(ArrayDescriptorList *alist) : DimStatement(alist) {
  }
};

/*
 *
 */
class LocalStatement: public DimStatement {
 protected:
  virtual int getSym() const {
    return localSYM;
  }

 public:
  LocalStatement(ArrayDescriptorList *alist) : DimStatement(alist) {
  }
};


/*
 *
 */
class ImportStatement: public Statement {
  Identifier *id;
  scoped_ptr<ParmList> plist;

 protected:
  virtual int getSym() const {
    return importSYM;
  }

 public:
  ImportStatement(Identifier *id, ParmList *plist) : id(id), plist(plist) {
  }
};

/*
 *
 */
class InputFileStatement: public Statement {
  scoped_ptr<FileDesignator> file;
  scoped_ptr<LValueExpressionList> llist;
 
 protected:
  virtual int getSym() const {
    return inputSYM;
  }

 public:
  InputFileStatement(FileDesignator *file, LValueExpressionList *llist)
      : file(file), llist(llist) {
  }
};

/*
 *
 */
class InputStatement: public Statement {
  scoped_ptr<String> question;
  scoped_ptr<LValueExpressionList> llist;

 protected:
  virtual int getSym() const {
    return inputSYM;
  }

 public:
  InputStatement(String *question, LValueExpressionList *llist)
      : question(question), llist(llist) {
  }

  InputStatement(LValueExpressionList *llist) : llist(llist) {
  }
};


/*
 *
 */
class OsStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return osSYM;
  }

 public:
  OsStatement(Expression *cmd) : ExpressionStatement(cmd) {
  }
};

/*
 *
 */
class PrintFileStatement: public PrintStatement {
  scoped_ptr<FileDesignator> fdes;

 public:
  PrintFileStatement(FileDesignator *fdes, PrintItemList *plist)
      : PrintStatement(plist), fdes(fdes) {
  }
};

/*
 *
 */
class ReadFileStatement: public Statement {
  scoped_ptr<FileDesignator> fdes;
  scoped_ptr<LValueExpressionList> llist;

 protected:
  virtual int getSym() const {
    return readSYM;
  }

 public:
  ReadFileStatement(FileDesignator *fdes, LValueExpressionList *llist)
      : fdes(fdes), llist(llist) {
  }
};

/*
 *
 */
class ReturnStatement: public Statement {
 protected:
  virtual int getSym() const {
    return returnSYM;
  }
};

/*
 *
 */
class ReturnExpressionStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return returnSYM;
  }

 public:
  ReturnExpressionStatement(Expression *exp) : ExpressionStatement(exp) {
  }
};

/*
 *
 */
class RunStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return runSYM;
  }

 public:
  RunStatement(Expression *exp) : ExpressionStatement(exp) {
  }
};

/*
 *
 */
class SelectOutputStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return select_outputSYM;
  }

 public:
  SelectOutputStatement(Expression *exp) : ExpressionStatement(exp) {
  }
};

/*
 *
 */
class SelectInputStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return select_inputSYM;
  }

 public:
  SelectInputStatement(Expression *exp) : ExpressionStatement(exp) {
  }
};

/*
 *
 */
class StopStatement: public Statement {
 protected:
  virtual int getSym() const {
    return stopSYM;
  }
};

/*
 *
 */
class StopExpressionStatement: public ExpressionStatement {
 protected:
  virtual int getSym() const {
    return stopSYM;
  }

 public:
  StopExpressionStatement(Expression *exp): ExpressionStatement(exp) {
  }
};

/*
 *
 */
class SysStatement: public ExpressionListStatement {
 protected:
  virtual int getSym() const {
    return sysSYM;
  }

 public:
  SysStatement(ExpressionList *elist) : ExpressionListStatement(elist) {
  }
};

/*
 *
 */
class TraceOnStatement: public Statement {
 protected:
  virtual int getSym() const {
    return traceSYM;
  }
};

/*
 *
 */
class TraceOffStatement: public Statement {
 protected:
  virtual int getSym() const {
    return traceSYM;
  }
};

/*
 *
 */
class WriteStatement: public Statement {
  scoped_ptr<FileDesignator> fdes;
  scoped_ptr<ExpressionList> elist;

 protected:
  virtual int getSym() const {
    return writeSYM;
  }

 public:
  WriteStatement(FileDesignator *fdes, ExpressionList *elist)
      : fdes(fdes), elist(elist) {
  }
};

}  // namespace opencomal

#endif


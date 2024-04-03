/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <map>
#include <sstream>

#include "CString.h"
#include "Misc.h"
#include "Identifier.h"
#include "Parser.h"
#include "ParserTab.h"
#include "Lexer.h"

using namespace std;

/*
 *
 */
extern char *yytext;
extern void lex_setinput(const char *s);

namespace opencomal {

/*
 * Helper class for comparing the identifiers
 */
struct compare_keyword { 
  bool operator()(const char *s1, const char* s2) const {
    return strcasecmp(s1, s2) < 0;
  }
};

/*
 *
 */
int Lexer::initialized=0;

/*
 *
 */

/*
 *
 */
typedef std::map<int, const char *> TokenMap;
typedef std::map<const char *, int, compare_keyword> SymMap;

TokenMap tokenMap;
SymMap symMap;

/*
 *
 */
void Lexer::enter(int sym, const char *token) {
  tokenMap[sym]=token;
  symMap[token]=sym;
}

/*
 *
 */
void Lexer::init() {
  enter(absSYM,"ABS");
  enter(acsSYM,"ACS");
  enter(andSYM,"AND");
  enter(andthenSYM,"AND THEN");
  enter(appendSYM,"APPEND");
  enter(asnSYM,"ASN");
  enter(atnSYM,"ATN");
  enter(autoSYM,"AUTO");
  enter(becminusSYM,":-");
  enter(becomesSYM,":=");
  enter(becplusSYM,":+");
  enter(caseSYM,"CASE");
  enter(chdirSYM,"CHDIR");
  enter(chrSYM,"CHR$");
  enter(closeSYM,"CLOSE");
  enter(closedSYM,"CLOSED");
  enter(colonSYM,":");
  enter(commaSYM,",");
  enter(commaSYM,",");
  enter(compileSYM,"COMPILE");
  enter(contSYM,"CON");
  enter(cosSYM,"COS");
  enter(cursorSYM,"CURSOR");
  enter(dataSYM,"DATA");
  enter(degSYM,"DEG");
  enter(delSYM,"DEL");
  enter(deleteSYM,"DELETE");
  enter(dimSYM,"DIM");
  enter(dirSSYM,"DIR$");
  enter(dirSYM,"DIR");
  enter(divSYM,"DIV");
  enter(divideSYM,"/");
  enter(doSYM,"DO");
  enter(downtoSYM,"DOWNTO");
  enter(dynamicSYM,"DYNAMIC");
  enter(editSYM,"EDIT");
  enter(elifSYM,"ELIF");
  enter(elseSYM,"ELSE");
  enter(endSYM,"END");
  enter(endcaseSYM,"ENDCASE");
  enter(endforSYM,"ENDFOR");
  enter(nextSYM,"NEXT");
  enter(endfuncSYM,"ENDFUNC");
  enter(endifSYM,"ENDIF");
  enter(endloopSYM,"ENDLOOP");
  enter(endmoduleSYM,"ENDMODULE");
  enter(endprocSYM,"ENDPROC");
  enter(endtrapSYM,"ENDTRAP");
  enter(endwhileSYM,"ENDWHILE");
  enter(enterSYM,"ENTER");
  enter(envSYM,"ENV");
  enter(eodSYM,"EOD");
  enter(eofSYM,"EOF");
  enter(eorSYM,"EOR");
  enter(eqlSYM,"=");
  enter(eqlSYM,"=");
  enter(errSYM,"ERR");
  enter(errlineSYM,"ERRLINE");
  enter(errtextSYM,"ERRTEXT$");
  enter(escSYM,"ESC");
  enter(execSYM,"EXEC");
  enter(exitSYM,"EXIT");
  enter(expSYM,"EXP");
  enter(exportSYM,"EXPORT");
  enter(externalSYM,"EXTERNAL");
  enter(falseSYM,"FALSE");
  enter(fileSYM,"FILE");
  enter(forSYM,"FOR");
  enter(fracSYM,"FRAC");
  enter(funcSYM,"FUNC");
  enter(geqSYM,">=");
  enter(gtrSYM,">");
  enter(handlerSYM,"HANDLER");
  enter(ifSYM,"IF");
  enter(getSYM,"GET$");
  enter(globalSYM,"GLOBAL");
  enter(importSYM,"IMPORT");
  enter(inSYM,"IN");
  enter(inkeySYM,"INKEY$");
  enter(inputSYM,"INPUT");
  enter(intSYM,"INT");
  enter(keySYM,"KEY$");
  enter(lenSYM,"LEN");
  enter(leqSYM,"<=");
  enter(letSYM,"LET");
  enter(listSYM,"LIST");
  enter(lnSYM,"LN");
  enter(loadSYM,"LOAD");
  enter(localSYM,"LOCAL");
  enter(logSYM,"LOG");
  enter(loopSYM,"LOOP");
  enter(lowerSYM,"LOWER$");
  enter(lparenSYM,"(");
  enter(lssSYM,"<");
  enter(minusSYM,"-");
  enter(mkdirSYM,"MKDIR");
  enter(modSYM,"MOD");
  enter(moduleSYM,"MODULE");
  enter(nameSYM,"NAME");
  enter(neqSYM,"<>");
  enter(newSYM,"NEW");
  enter(notSYM,"NOT");
  enter(nullSYM,"NULL");
  enter(ofSYM,"OF");
  enter(openSYM,"OPEN");
  enter(orSYM,"OR");
  enter(ordSYM,"ORD");
  enter(orthenSYM,"OR THEN");
  enter(osSYM,"OS");
  enter(passSYM,"PASS");
  enter(otherwiseSYM,"OTHERWISE");
  enter(pageSYM,"PAGE");
  enter(piSYM,"PI");
  enter(plusSYM,"+");
  enter(powerSYM,"^");
  enter(printSYM,"PRINT");
  enter(procSYM,"PROC");
  enter(quitSYM,"QUIT");
  enter(radSYM,"RAD");
  enter(randomSYM,"RANDOM");
  enter(readSYM,"READ");
  enter(read_onlySYM,"READ ONLY");
  enter(refSYM,"REF");
  enter(renumSYM,"RENUM");
  enter(renumberSYM,"RENUMBER");
  enter(repeatSYM,"REPEAT");
  enter(restoreSYM,"RESTORE");
  enter(retrySYM,"RETRY");
  enter(returnSYM,"RETURN");
  enter(rmdirSYM,"RMDIR");
  enter(rndSYM,"RND");
  enter(roundSYM,"ROUND");
  enter(rparenSYM,")");
  enter(runSYM,"RUN");
  enter(saveSYM,"SAVE");
  enter(scanSYM,"SCAN");
  enter(select_inputSYM,"SELECT INPUT");
  enter(select_outputSYM,"SELECT OUTPUT");
  enter(semicolonSYM,";");
  enter(sgnSYM,"SGN");
  enter(sinSYM,"SIN");
  enter(spcSYM,"SPC$");
  enter(sqrSYM,"SQR");
  enter(staticSYM,"STATIC");
  enter(stepSYM,"STEP");
  enter(stopSYM,"STOP");
  enter(strSYM,"STR$");
  enter(sysSYM,"SYS");
  enter(syssSYM,"SYS$");
  enter(tanSYM,"TAN");
  enter(thenSYM,"THEN");
  enter(timesSYM,"*");
  enter(toSYM,"TO");
  enter(traceSYM,"TRACE");
  enter(trapSYM,"TRAP");
  enter(trueSYM,"TRUE");
  enter(unitSSYM,"UNIT$");
  enter(unitSYM,"UNIT");
  enter(untilSYM,"UNTIL");
  enter(upperSYM,"UPPER$");
  enter(useSYM,"USE");
  enter(usingSYM,"USING");
  enter(valSYM,"VAL");
  enter(whenSYM,"WHEN");
  enter(whileSYM,"WHILE");
  enter(writeSYM,"WRITE");

  initialized=1;
}

/*
 *
 */
const char *Lexer::getToken(int sym) {
  if (sym == 0)
    return "";

  TokenMap::iterator iter;

  if (!initialized)
    init();
  
  iter=tokenMap.find(sym);

  if (iter==tokenMap.end())
    return "";

  return (*iter).second;
}

/*
 *
 */
int Lexer::getSym(const char *token) {
  SymMap::iterator iter;
  
  if (!initialized) init();

  iter=symMap.find(token);

  if (iter==symMap.end())
    return 0;
    
  return (*iter).second;
}

/*
 *
 */
int Lexer::flattenString() {
  ostringstream buf;
  char *src=yytext+1;     /* skip past initial " */
  char c;

  while (*src) {
    if (*src == '\\' && *(src+1)) {
      src++;
      switch (*src) {
        case '"':
          c='"';
          break;

        case 'r':
          c = '\r';
          break;

        case 'n':
          c = '\n';
          break;

        case 't':
          c = '\t';
          break;

        case '\b':
          c = (char) 7;
          break;

        default:
          c = *src;
        }

        src++;
        buf << c;
    } else if (*src=='"')
      if (!*(src+1))
        break;
      else if (*(src+1)=='"') {
        src+=2;
        buf << '"';
      } else {
        src++;
        buf << '"';
      }
    else if (*src=='\r' || *src=='\n')
      src++;
    else  {
      buf << *src;
      src++;
    }
  }

  yylval.str = new(parse_pool) String(buf.str().c_str());

  return stringSYM;
}

/*
 *
 */
int Lexer::floatNum()
{
  char *endptr;

  yylval.dubbel.num = strtod(yytext, &endptr);
  /* TODO: store text where? malloc strdup */
  yylval.dubbel.text=yytext;

  if (*endptr)
    Parser::pars_error("Error converting numeric value %s", yytext);

  return floatnumSYM;
}


/*
 *
 */
int Lexer::intNum()
{
  char *c = yytext;

  yylval.num = 0;

  while (*c) {
    yylval.num = yylval.num * 10 + *c - '0';

    /*
     * int overflow
     */
    if (yylval.num < 0)
      return floatNum();

    c++;
  }

  return intnumSYM;
}


/*
 *
 */
int Lexer::id(int sym) {
  int token;

  //strupr(yytext);
  token=getSym(yytext);

  if (token==0) {
    yylval.id=Identifier::search(yytext);
    token=sym;
  }
  
  return token;
}


/*
 *
 */
int Lexer::rem() {
  Misc::remove_trailing(yytext, "\r\n","\n");
  yylval.str = new(parse_pool) String(yytext+2);

  return remSYM;
}

/*
 *
 */
void Lexer::setLine(const char *s) {
  lex_setinput(s);
}

}  // namespace opencomal

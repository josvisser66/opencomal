/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <string.h>

#include "gtest/gtest.h"

#include "ParserTab.h"
#include "Lexer.h"

namespace opencomal {

void check_keyword(int sym, const char *token) {
  EXPECT_EQ(Lexer::getSym(token), sym);
  EXPECT_EQ(strcmp(Lexer::getToken(sym), token), 0);
}

TEST(MiscTest, KeywordsTest) {
  check_keyword(absSYM, "ABS");
  check_keyword(acsSYM, "ACS");
  check_keyword(andSYM, "AND");
  check_keyword(andthenSYM, "AND THEN");
  check_keyword(appendSYM, "APPEND");
  check_keyword(asnSYM, "ASN");
  check_keyword(atnSYM, "ATN");
  check_keyword(autoSYM, "AUTO");
  check_keyword(becminusSYM, ":-");
  check_keyword(becomesSYM, ":=");
  check_keyword(becplusSYM, ":+");
  check_keyword(caseSYM, "CASE");
  check_keyword(chdirSYM, "CHDIR");
  check_keyword(chrSYM, "CHR$");
  check_keyword(closeSYM, "CLOSE");
  check_keyword(closedSYM, "CLOSED");
  check_keyword(colonSYM, ":");
  check_keyword(commaSYM, ",");
  check_keyword(compileSYM, "COMPILE");
  check_keyword(contSYM, "CON");
  check_keyword(cosSYM, "COS");
  check_keyword(cursorSYM, "CURSOR");
  check_keyword(dataSYM, "DATA");
  check_keyword(degSYM, "DEG");
  check_keyword(delSYM, "DEL");
  check_keyword(deleteSYM, "DELETE");
  check_keyword(dimSYM, "DIM");
  check_keyword(dirSSYM, "DIR$");
  check_keyword(dirSYM, "DIR");
  check_keyword(divSYM, "DIV");
  check_keyword(divideSYM, "/");
  check_keyword(doSYM, "DO");
  check_keyword(downtoSYM, "DOWNTO");
  check_keyword(dynamicSYM, "DYNAMIC");
  check_keyword(editSYM, "EDIT");
  check_keyword(elifSYM, "ELIF");
  check_keyword(elseSYM, "ELSE");
  check_keyword(endSYM, "END");
  check_keyword(endcaseSYM, "ENDCASE");
  check_keyword(endforSYM, "ENDFOR");
  check_keyword(nextSYM, "NEXT");
  check_keyword(endfuncSYM, "ENDFUNC");
  check_keyword(endifSYM, "ENDIF");
  check_keyword(endloopSYM, "ENDLOOP");
  check_keyword(endmoduleSYM, "ENDMODULE");
  check_keyword(endprocSYM, "ENDPROC");
  check_keyword(endtrapSYM, "ENDTRAP");
  check_keyword(endwhileSYM, "ENDWHILE");
  check_keyword(enterSYM, "ENTER");
  check_keyword(envSYM, "ENV");
  check_keyword(eodSYM, "EOD");
  check_keyword(eofSYM, "EOF");
  check_keyword(eorSYM, "EOR");
  check_keyword(eqlSYM, "=");
  check_keyword(eqlSYM, "=");
  check_keyword(errSYM, "ERR");
  check_keyword(errlineSYM, "ERRLINE");
  check_keyword(errtextSYM, "ERRTEXT$");
  check_keyword(escSYM, "ESC");
  check_keyword(execSYM, "EXEC");
  check_keyword(exitSYM, "EXIT");
  check_keyword(expSYM, "EXP");
  check_keyword(exportSYM, "EXPORT");
  check_keyword(externalSYM, "EXTERNAL");
  check_keyword(falseSYM, "FALSE");
  check_keyword(fileSYM, "FILE");
  check_keyword(forSYM, "FOR");
  check_keyword(fracSYM, "FRAC");
  check_keyword(funcSYM, "FUNC");
  check_keyword(geqSYM, ">=");
  check_keyword(gtrSYM, ">");
  check_keyword(handlerSYM, "HANDLER");
  check_keyword(ifSYM, "IF");
  check_keyword(globalSYM, "GLOBAL");
  check_keyword(importSYM, "IMPORT");
  check_keyword(inSYM, "IN");
  check_keyword(inkeySYM, "INKEY$");
  check_keyword(inputSYM, "INPUT");
  check_keyword(intSYM, "INT");
  check_keyword(keySYM, "KEY$");
  check_keyword(lenSYM, "LEN");
  check_keyword(leqSYM, "<=");
  check_keyword(listSYM, "LIST");
  check_keyword(lnSYM, "LN");
  check_keyword(loadSYM, "LOAD");
  check_keyword(localSYM, "LOCAL");
  check_keyword(logSYM, "LOG");
  check_keyword(loopSYM, "LOOP");
  check_keyword(lowerSYM, "LOWER$");
  check_keyword(lparenSYM, "(");
  check_keyword(lssSYM, "<");
  check_keyword(minusSYM, "-");
  check_keyword(mkdirSYM, "MKDIR");
  check_keyword(modSYM, "MOD");
  check_keyword(moduleSYM, "MODULE");
  check_keyword(nameSYM, "NAME");
  check_keyword(neqSYM, "<>");
  check_keyword(newSYM, "NEW");
  check_keyword(notSYM, "NOT");
  check_keyword(nullSYM, "NULL");
  check_keyword(ofSYM, "OF");
  check_keyword(openSYM, "OPEN");
  check_keyword(orSYM, "OR");
  check_keyword(ordSYM, "ORD");
  check_keyword(orthenSYM, "OR THEN");
  check_keyword(osSYM, "OS");
  check_keyword(passSYM, "PASS");
  check_keyword(otherwiseSYM, "OTHERWISE");
  check_keyword(pageSYM, "PAGE");
  check_keyword(piSYM, "PI");
  check_keyword(plusSYM, "+");
  check_keyword(powerSYM, "^");
  check_keyword(printSYM, "PRINT");
  check_keyword(procSYM, "PROC");
  check_keyword(quitSYM, "QUIT");
  check_keyword(radSYM, "RAD");
  check_keyword(randomSYM, "RANDOM");
  check_keyword(readSYM, "READ");
  check_keyword(read_onlySYM, "READ ONLY");
  check_keyword(refSYM, "REF");
  check_keyword(renumSYM, "RENUM");
  check_keyword(renumberSYM, "RENUMBER");
  check_keyword(repeatSYM, "REPEAT");
  check_keyword(restoreSYM, "RESTORE");
  check_keyword(retrySYM, "RETRY");
  check_keyword(returnSYM, "RETURN");
  check_keyword(rmdirSYM, "RMDIR");
  check_keyword(rndSYM, "RND");
  check_keyword(roundSYM, "ROUND");
  check_keyword(rparenSYM, ")");
  check_keyword(runSYM, "RUN");
  check_keyword(saveSYM, "SAVE");
  check_keyword(scanSYM, "SCAN");
  check_keyword(select_inputSYM, "SELECT INPUT");
  check_keyword(select_outputSYM, "SELECT OUTPUT");
  check_keyword(semicolonSYM, ";");
  check_keyword(sgnSYM, "SGN");
  check_keyword(sinSYM, "SIN");
  check_keyword(spcSYM, "SPC$");
  check_keyword(sqrSYM, "SQR");
  check_keyword(staticSYM, "STATIC");
  check_keyword(stepSYM, "STEP");
  check_keyword(stopSYM, "STOP");
  check_keyword(strSYM, "STR$");
  check_keyword(sysSYM, "SYS");
  check_keyword(syssSYM, "SYS$");
  check_keyword(tanSYM, "TAN");
  check_keyword(thenSYM, "THEN");
  check_keyword(timesSYM, "*");
  check_keyword(toSYM, "TO");
  check_keyword(traceSYM, "TRACE");
  check_keyword(trapSYM, "TRAP");
  check_keyword(trueSYM, "TRUE");
  check_keyword(unitSSYM, "UNIT$");
  check_keyword(unitSYM, "UNIT");
  check_keyword(untilSYM, "UNTIL");
  check_keyword(upperSYM, "UPPER$");
  check_keyword(useSYM, "USE");
  check_keyword(usingSYM, "USING");
  check_keyword(valSYM, "VAL");
  check_keyword(whenSYM, "WHEN");
  check_keyword(whileSYM, "WHILE");
  check_keyword(writeSYM, "WRITE");
}

}  // namespace opencoma;

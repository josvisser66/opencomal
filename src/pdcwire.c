/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Stable OCB1 and OCS1 names for COMAL statement kinds, scopes and file modes.
 * Never reuse or renumber an ID. Bison token values are build-local.
 * Built-in operations already have explicit wire IDs in pdcfunc.h. */

#include "pdcglob.h"
#include "pdcimage.h"
#include "pdcsqash.h"
#include "pdcexec.h"

PRIVATE const int symbols[] = {
    [0] = 0,  /* empty line */
    [1] = appendSYM,
    [2] = becomesSYM,
    [3] = chdirSYM,
    [4] = closeSYM,
    [5] = copySYM,
    [6] = cursorSYM,
    [7] = dataSYM,
    [8] = delSYM,
    [9] = dimSYM,
    [10] = dirSYM,
    [11] = elifSYM,
    [12] = elseSYM,
    [13] = endSYM,
    [14] = endcaseSYM,
    [15] = endforSYM,
    [16] = endfuncSYM,
    [17] = endifSYM,
    [18] = endmoduleSYM,
    [19] = endprocSYM,
    [20] = endtrapSYM,
    [21] = endwhileSYM,
    [22] = execSYM,
    [23] = exitSYM,
    [24] = exportSYM,
    [25] = forSYM,
    [26] = funcSYM,
    [27] = handlerSYM,
    [28] = idSYM,
    [29] = ifSYM,
    [30] = importSYM,
    [31] = inputSYM,
    [32] = localSYM,
    [33] = mkdirSYM,
    [34] = moduleSYM,
    [35] = nullSYM,
    [36] = openSYM,
    [37] = osSYM,
    [38] = otherwiseSYM,
    [39] = pageSYM,
    [40] = printSYM,
    [41] = procSYM,
    [42] = randomSYM,
    [43] = readSYM,
    [44] = repeatSYM,
    [45] = restoreSYM,
    [46] = retrySYM,
    [47] = returnSYM,
    [48] = rmdirSYM,
    [49] = runSYM,
    [50] = select_inputSYM,
    [51] = select_outputSYM,
    [52] = staticSYM,
    [53] = stopSYM,
    [54] = sysSYM,
    [55] = traceSYM,
    [56] = trapSYM,
    [57] = unitSYM,
    [58] = untilSYM,
    [59] = useSYM,
    [60] = whenSYM,
    [61] = whileSYM,
    [62] = writeSYM,
    [63] = caseSYM,
    [64] = loopSYM,
    [65] = endloopSYM,
    /* OCS1-only symbols */
    [66] = plusSYM,
    [67] = minusSYM,
    [68] = timesSYM,
    [69] = divideSYM,
    [70] = powerSYM,
    [71] = divSYM,
    [72] = modSYM,
    [73] = lparenSYM,
    [74] = eqlSYM,
    [75] = neqSYM,
    [76] = lssSYM,
    [77] = leqSYM,
    [78] = gtrSYM,
    [79] = geqSYM,
    [80] = andSYM,
    [81] = andthenSYM,
    [82] = orSYM,
    [83] = orthenSYM,
    [84] = eorSYM,
    [85] = inSYM,
    [86] = getSYM,
    [87] = toSYM,
    [88] = downtoSYM,
    [89] = becplusSYM,
    [90] = becminusSYM,
    [91] = commaSYM,
    [92] = semicolonSYM,
    [93] = fileSYM,
    [94] = usingSYM,
    [95] = stringSYM,
    [96] = refSYM,
    [97] = nameSYM,
    [98] = dynamicSYM,
    [99] = closedSYM,
    [100] = read_onlySYM,
};

/* Keep the OCB1 domain fixed when adding source-only symbols. */
#define BC_SYMBOLS 66
#define SOURCE_SYMBOLS (sizeof(symbols) / sizeof(symbols[0]))

PRIVATE unsigned int wire_code(int sym, unsigned int limit, int error) {
    for (unsigned int i = 0; i < limit; i++)
        if (symbols[i] == sym)
            return i;
    run_error(error, "No file ID for symbol %d", sym);
}

PUBLIC unsigned long bc_wire_sym(int sym) {
    return wire_code(sym, BC_SYMBOLS, COMPILE_ERR);
}

PUBLIC int bc_read_sym(unsigned long code) {
    if (code >= BC_SYMBOLS || (code && !symbols[code]))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid symbol %lu", code);
    return symbols[code];
}

PUBLIC unsigned int source_wire_sym(int sym) {
    if (sym >= _ABS && sym <= _ROUND)
        return sym;
    return wire_code(sym, SOURCE_SYMBOLS, SQASH_ERR);
}

PUBLIC int source_read_sym(unsigned int code) {
    if (code >= _ABS && code <= _ROUND)
        return code;
    if (code >= SOURCE_SYMBOLS || (code && !symbols[code]))
        run_error(SQASH_ERR, "Unknown OCS1 symbol %u", code);
    return symbols[code];
}

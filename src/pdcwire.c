/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Stable OCB1 names for COMAL statement kinds, scopes and file modes.
 * Never reuse or renumber an ID. Bison token values are build-local.
 * Built-in operations already have explicit wire IDs in pdcfunc.h. */

#include "pdcglob.h"
#include "pdcimage.h"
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
};

PUBLIC unsigned long bc_wire_sym(int sym) {
    unsigned long i;
    for (i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++)
        if (symbols[i] == sym)
            return i;
    run_error(COMPILE_ERR, "No OCB1 ID for symbol %d", sym);
    return 0;
}

PUBLIC int bc_read_sym(unsigned long code) {
    if (code >= sizeof(symbols) / sizeof(symbols[0]) || (code && !symbols[code]))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid symbol %lu", code);
    return symbols[code];
}

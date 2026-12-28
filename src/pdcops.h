/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OCB1 instruction set shared by emission, execution, tracing and CLIST. */

#ifndef PDCOPS_H
#define PDCOPS_H

/* Keep the compiler's operator encoding and the VM's inverse mapping
 * together. SHORT and the optional RND operands have separate lowering. */
#define BC_BINARY_OPS(X) \
    X(ADD, plusSYM)   X(SUB, minusSYM)   X(MUL, timesSYM) \
    X(DIV, divideSYM) X(IDIV, divSYM)    X(MOD, modSYM) \
    X(POW, powerSYM)  X(IN, inSYM)       X(GETS, getSYM) \
    X(EQ, eqlSYM)     X(NE, neqSYM)      X(LT, lssSYM) \
    X(LE, leqSYM)     X(GT, gtrSYM)      X(GE, geqSYM) \
    X(AND, andSYM)    X(OR, orSYM)       X(EOR, eorSYM)

/* Symbol (also the printed mnemonic), encoded opcode and operand count.
 * The arity describes the instruction fields, not the VM stack effect. */
#define BC_OPCODES(X) \
    X(NOP,           0x00, 0) \
    X(LINE,          0x01, 1) \
    X(HALT,          0x02, 0) \
    X(JMP,           0x03, 1) \
    X(JMP_T,         0x04, 1) \
    X(JMP_F,         0x05, 1) \
    X(PUSH_CONST,    0x10, 1) \
    X(PUSH_RCONST,   0x11, 1) \
    X(POP,           0x12, 0) \
    X(DUP,           0x13, 0) \
    X(TARGET,        0x20, 2) \
    X(INDEX_END,     0x21, 0) \
    X(STORE,         0x22, 1) \
    X(FOR_STORE,     0x24, 1) \
    X(CHECK_INT,     0x25, 0) \
    X(ADD,           0x30, 0) \
    X(SUB,           0x31, 0) \
    X(MUL,           0x32, 0) \
    X(DIV,           0x33, 0) \
    X(MOD,           0x34, 0) \
    X(NEG,           0x35, 0) \
    X(UNARY_FUNC,    0x36, 2) \
    X(EQ,            0x37, 0) \
    X(NE,            0x38, 0) \
    X(LT,            0x39, 0) \
    X(LE,            0x3A, 0) \
    X(GT,            0x3B, 0) \
    X(GE,            0x3C, 0) \
    X(NOT,           0x3D, 0) \
    X(AND,           0x3E, 0) \
    X(OR,            0x3F, 0) \
    X(EOR,           0x40, 0) \
    X(POW,           0x41, 0) \
    X(IN,            0x42, 0) \
    X(IDIV,          0x43, 0) \
    X(RND,           0x44, 1) \
    X(GETS,          0x45, 0) \
    X(SUBSTR,        0x46, 1) \
    X(STORE_SUBSTR,  0x47, 0) \
    X(RUN,           0x48, 0) \
    X(PRINT,         0x50, 2) \
    X(SYS_STAT,      0x51, 3) \
    X(DIM,           0x52, 3) \
    X(OPEN,          0x53, 1) \
    X(CLOSE,         0x54, 0) \
    X(SELECT_IN,     0x55, 0) \
    X(SELECT_OUT,    0x56, 0) \
    X(INPUT,         0x57, 1) \
    X(READ,          0x58, 1) \
    X(WRITE,         0x59, 0) \
    X(USING,         0x5A, 0) \
    X(RESTORE,       0x5B, 1) \
    X(PAGE,          0x5C, 0) \
    X(COPY,          0x5D, 0) \
    X(CURSOR,        0x5E, 0) \
    X(SYS_FILE,      0x5F, 1) \
    X(TRACE,         0x60, 1) \
    X(STOP,          0x75, 1) \
    X(TRAP_ENTER,    0x76, 3) \
    X(TRAP_ARM,      0x77, 0) \
    X(TRAP_DISARM,   0x78, 0) \
    X(TRAP_END,      0x79, 0) \
    X(RETRY,         0x7A, 1) \
    X(LINK,          0x7B, 0) \
    X(IMPORT,        0x7D, 2) \
    X(SYS_VALUE,     0x7E, 2) \
    X(CALL,          0x80, 0) \
    X(RET,           0x81, 0) \
    X(RET_VALUE,     0x82, 0) \
    X(ASSERT,        0x83, 0) \
    X(FOR_LIMIT,     0x84, 1) \
    X(FOR_STEP,      0x85, 1) \
    X(TRAP_ESC,      0x87, 1) \
    X(CHECK_RUN,     0x88, 0) \
    X(ENV_CHANGED,   0x89, 0) \
    X(END,           0x8A, 0) \
    X(FOR_VAR,       0x8B, 1) \
    X(RESOLVE,       0x8C, 3) \
    X(ARG,           0x8D, 2) \
    X(ARG_END,       0x8E, 0) \
    X(DATA_VALUE,    0x8F, 0) \
    X(DATA_NEXT,     0x90, 0) \
    X(CHECK_OPEN,    0x91, 0) \
    X(FILE_BEGIN,    0x92, 1) \
    X(POSITION,      0x93, 0) \
    X(INPUT_BEGIN,   0x94, 1) \
    X(IO_END,        0x95, 0) \
    X(FORMAT,        0x96, 0) \
    X(SHORT,         0x97, 2) \
    X(FOR_TEST,      0x98, 2) \
    X(FOR_NEXT,      0x99, 2)

enum bc_opcode {
#define BC_ENUM(name, value, arity) BC_OP_##name = value,
    BC_OPCODES(BC_ENUM)
#undef BC_ENUM
};

/* RESOLVE flags distinguish whole-array syntax from a bare identifier. */
#define BC_WHOLE_ARRAY     4
#define BC_ARG_STRING      1
#define BC_ARG_LVALUE      2
#define BC_ARG_SLICE       4
#define BC_FILE_SLICE      1

/* Internal specializations only. The original instructions and every PC
 * remain available for branches, TRACE, suspension and serialization. */
enum bc_pair { BC_SINGLE, BC_ADD_INT, BC_LITERAL_ORD, BC_STORE_VAR };

struct bc_instr {
    unsigned int opcode;
    unsigned short arity;
    unsigned short pair;
    unsigned int flags;
    union {
        unsigned int source_idx; /* LINE diagnostic record, not serialized */
        unsigned int folded;   /* precomputed literal result */
    };
    unsigned long op0;
    unsigned long op1;
    unsigned long op2;
};

extern int bc_unary_supported(unsigned long op, unsigned long argc);
extern const char *bc_opcode_name(unsigned int opcode);
extern unsigned int bc_opcode_arity(unsigned int opcode);

#endif

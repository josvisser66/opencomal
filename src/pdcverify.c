/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Validate external images without executing code or interning names.
 * Each PC has one admissible incoming stack shape. Record forward edges
 * as we go, and check backward edges against the already visited PC.
 * Calls, delayed arguments and DATA have separate stack bases. */

#include "pdcglob.h"
#include "pdcprogram.h"
#include "pdcexec.h"
#include "pdcext.h"

struct shape {
    unsigned long depth, ref, id;    /* at most one pending store location */
    unsigned long frame, left, resume; /* RESOLVE or TARGET, arguments left */
    unsigned long io, position;
    unsigned long scope, loop;
};

struct mark {
    struct shape in;
    unsigned long outer;
    int known;
};

struct check {
    const struct bc_program *unit;
    const struct bc_routine *routine;
    const struct bc_instr *code;
    struct mark *marks;
    unsigned long start, end, pc;
};

PRIVATE void invalid(struct check *c, const char *what) {
    free(c->marks);
    run_error(COMPILE_ERR, "Corrupt bytecode: %s at pc %lu", what, c->pc);
}

PRIVATE void merge(struct check *c, unsigned long pc, struct shape s) {
    struct mark *m;
    if (pc < c->start || pc >= c->end)
        invalid(c, "target outside code range");
    m = &c->marks[pc];
    if (m->known) {
        const struct shape *t = &m->in;
        if (t->depth != s.depth || t->ref != s.ref || t->id != s.id ||
            t->frame != s.frame || t->left != s.left || t->resume != s.resume ||
            t->io != s.io || t->position != s.position ||
            t->scope != s.scope || t->loop != s.loop)
            invalid(c, "incompatible control-flow paths");
    } else {
        m->in = s;
        m->known = 1;
    }
}

PRIVATE void consume(struct check *c, struct shape *s, unsigned long count) {
    unsigned long floor = s->frame ? c->marks[s->frame - 1].in.depth : 0;
    if (s->ref > floor)
        floor = s->ref;
    if (s->depth < floor || count > s->depth - floor)
        invalid(c, "operand stack underflow");
    s->depth -= count;
}

PRIVATE void take_ref(struct check *c, struct shape *s, unsigned long id) {
    if (!s->ref || s->ref != s->depth || s->id != id)
        invalid(c, "invalid store target");
    s->ref = s->id = 0;
    s->depth--;
}

PRIVATE void empty(struct check *c, struct shape s) {
    if (s.depth || s.frame || s.io)
        invalid(c, "unbalanced stacks");
}

PRIVATE void operands(struct check *c, const struct bc_instr *op) {
    unsigned long a = op->op0, b = op->op1, d = op->op2;
    unsigned int mask = 0;
    unsigned long ids = c->unit->nr_ids;
    int ok = 1;
    if (!strcmp(bc_opcode_name(op->opcode), "UNKNOWN") ||
        op->arity != bc_opcode_arity(op->opcode) ||
        (!op->arity && a) || (op->arity < 2 && b) || (op->arity < 3 && d))
        invalid(c, "invalid opcode or arity");
    switch (op->opcode) {
        case BC_OP_PUSH_CONST:
            ok = a < c->unit->nr_consts;
            if (ok && c->unit->consts[a].dim_only &&
                (c->pc + 1 >= c->end || c->code[c->pc + 1].opcode != BC_OP_DIM))
                invalid(c, "integer constant exceeds host range");
            break;
        case BC_OP_PUSH_RCONST:
            ok = a == _EOD || a == _ERR || a == _ERRLINE || a == _ERRTEXT ||
                 a == _DIR || a == _UNIT || a == _KEY;
            break;
        case BC_OP_UNARY_FUNC:
            ok = bc_unary_supported(a, b);
            break;
        case BC_OP_RND:
            ok = a <= 2;
            break;
        case BC_OP_RESOLVE: {
            unsigned int kind = op->flags & ~BC_WHOLE_ARRAY;
            mask = 7;
            ok = a < ids && (kind == BC_FUNC || kind == BC_PROC || kind == BC_MODULE)
                && (!(op->flags & BC_WHOLE_ARRAY) || (kind == BC_FUNC && !d))
                && (kind != BC_MODULE || (b && !d))
                && b < c->unit->routines.count && d < c->end - c->pc;
            if (ok && b) {
                const struct bc_routine *r = &c->unit->routines.items[b];
                ok = r->kind == kind && r->id == a;
            }
            break;
        }
        case BC_OP_ARG:
            mask = BC_ARG_STRING | BC_ARG_SLICE | BC_ARG_LVALUE;
            ok = a > c->pc + 2 && a < c->end && c->code[a - 1].opcode == BC_OP_ARG_END
                && b < c->unit->routines.count
                && (!(op->flags & BC_ARG_SLICE) || (op->flags & BC_ARG_LVALUE));
            if (ok && (b || (op->flags & BC_ARG_LVALUE))) {
                const struct bc_instr *actual = op + 1;
                ok = actual->opcode == BC_OP_RESOLVE &&
                    (!b || (c->unit->routines.items[b].kind == BC_PROC &&
                            c->unit->routines.items[b].id == actual->op0));
            }
            break;
        case BC_OP_TARGET:
            ok = a < ids && b < c->end - c->pc;
            break;
        case BC_OP_DIM:
            ok = a < ids && b <= c->pc / 2 && (d == dimSYM || d == localSYM || d == staticSYM);
            break;
        case BC_OP_IMPORT:
            mask = 1;
            ok = a < ids && (b == BC_NONE_IDX || b < ids);
            break;
        case BC_OP_SYS_STAT:
            ok = a < ids && (d == BC_NONE_IDX || d < ids);
            break;
        case BC_OP_SYS_VALUE:
            mask = 1;
            ok = a < ids && b <= 1;
            break;
        case BC_OP_INPUT_BEGIN:
            ok = a < c->unit->nr_strings && strlen(c->unit->strings[a]) < MAX_LINELEN;
            break;
        case BC_OP_READ: case BC_OP_INPUT:
            mask = 1;
            ok = a < ids;
            break;
        case BC_OP_STORE:
            ok = a < ids;
            break;
        case BC_OP_FOR_NEXT: case BC_OP_FOR_TEST:
            ok = b < c->routine->nr_loops;
            break;
        case BC_OP_FOR_VAR: case BC_OP_FOR_STORE: case BC_OP_FOR_LIMIT: case BC_OP_FOR_STEP:
            ok = a < c->routine->nr_loops;
            break;
        case BC_OP_FILE_BEGIN:
            mask = 1;
            ok = a > c->pc + 1 && a < c->end && c->code[a - 1].opcode == BC_OP_POSITION;
            break;
        case BC_OP_POSITION: case BC_OP_CLOSE: case BC_OP_SELECT_IN: case BC_OP_SELECT_OUT:
            mask = 1;
            break;
        case BC_OP_OPEN:
            mask = a == randomSYM;
            ok = a == readSYM || a == writeSYM || a == randomSYM || a == appendSYM;
            break;
        case BC_OP_SYS_FILE:
            mask = 1;
            ok = a == osSYM || a == delSYM || a == chdirSYM || a == mkdirSYM ||
                 a == rmdirSYM || a == unitSYM || a == dirSYM;
            break;
        case BC_OP_SHORT:
            mask = 1;
            ok = b <= 1 && a > c->pc + 1 && a < c->end &&
                 c->code[a - 1].opcode == (b ? BC_OP_OR : BC_OP_AND);
            break;
        case BC_OP_SUBSTR: case BC_OP_STORE_SUBSTR:
            mask = 7;
            ok = !a && (op->flags <= 3 || op->flags == 7);
            break;
        case BC_OP_PRINT:
            ok = a <= 1 && b <= 1;
            break;
        case BC_OP_STOP: case BC_OP_TRAP_ESC: case BC_OP_TRACE:
            ok = a <= 1;
            break;
    }
    if (!ok || (op->flags & ~mask))
        invalid(c, "invalid operand or flags");
}

/* Expressions cannot escape the evaluation frame or perform a transfer
 * into statement code. Only SHORT can branch inside an expression. */
PRIVATE int expression_op(unsigned int op) {
    switch (op) {
        case BC_OP_PUSH_CONST: case BC_OP_PUSH_RCONST: case BC_OP_RESOLVE:
        case BC_OP_ARG: case BC_OP_ARG_END: case BC_OP_CALL: case BC_OP_SHORT:
        case BC_OP_CHECK_INT: case BC_OP_SYS_VALUE: case BC_OP_SUBSTR:
        case BC_OP_UNARY_FUNC: case BC_OP_NEG: case BC_OP_NOT: case BC_OP_RND:
        case BC_OP_GETS: case BC_OP_ADD: case BC_OP_SUB: case BC_OP_MUL:
        case BC_OP_DIV: case BC_OP_MOD: case BC_OP_IDIV: case BC_OP_POW:
        case BC_OP_IN: case BC_OP_EQ: case BC_OP_NE: case BC_OP_LT:
        case BC_OP_LE: case BC_OP_GT: case BC_OP_GE: case BC_OP_AND:
        case BC_OP_OR: case BC_OP_EOR:
            return 1;
    }
    return 0;
}

PRIVATE void verify_trap(struct check *c, struct shape *s, unsigned long *scope) {
    const struct bc_instr *op = &c->code[c->pc], *entry;
    unsigned long arm = s->scope, handler, end;
    if (op->opcode == BC_OP_TRAP_ENTER) {
        handler = op->op0;
        end = op->op1;
        if (op->op2 != c->pc + 1 || end <= c->pc + 2 || end >= c->end ||
            op[1].opcode != BC_OP_TRAP_ARM || c->code[end].opcode != BC_OP_TRAP_END ||
            (arm && end >= c->code[arm - 1].op1))
            invalid(c, "invalid TRAP range");
        if (handler == BC_NONE_IDX) {
            if (c->code[end - 1].opcode != BC_OP_TRAP_DISARM)
                invalid(c, "missing TRAP_DISARM");
        } else if (handler < c->pc + 4 || handler > end ||
                   c->code[handler - 2].opcode != BC_OP_TRAP_DISARM ||
                   c->code[handler - 1].opcode != BC_OP_JMP || c->code[handler - 1].op0 != end)
            invalid(c, "invalid handler range");
        *scope = s->scope = op->op2;
        merge(c, handler == BC_NONE_IDX ? end : handler, *s);
        return;
    }
    if (!arm)
        invalid(c, "orphan trap instruction");
    entry = &c->code[arm - 1];
    if (op->opcode == BC_OP_TRAP_ARM) {
        if (c->pc != arm)
            invalid(c, "misplaced TRAP_ARM");
    } else if (op->opcode == BC_OP_TRAP_DISARM) {
        if (c->pc != (entry->op0 == BC_NONE_IDX ? entry->op1 - 1 : entry->op0 - 2))
            invalid(c, "misplaced TRAP_DISARM");
    } else if (op->opcode == BC_OP_TRAP_END) {
        s->scope = c->marks[arm - 1].in.scope;
        if (c->pc == entry->op1)
            *scope = s->scope;
        else if (c->pc + 1 >= c->end ||
                 (op[1].opcode != BC_OP_TRAP_END && op[1].opcode != BC_OP_JMP))
            invalid(c, "missing EXIT jump");
    } else {
        /* RETRY may leave inner protected blocks to re-arm an outer handler. */
        while (arm && c->pc < c->code[arm - 1].op0)
            arm = c->marks[arm - 1].in.scope;
        if (!arm || arm != op->op0)
            invalid(c, "invalid RETRY");
    }
}

PRIVATE void verify_jump(struct check *c, struct shape s, unsigned long target) {
    if (s.io || s.ref || s.frame)
        invalid(c, "jump from incomplete statement");
    if (s.scope) {
        const struct bc_instr *entry = &c->code[s.scope - 1];
        unsigned long handler = entry->op0;
        if (target <= s.scope || target > entry->op1 ||
            (target != entry->op1 && (c->pc < handler) != (target < handler)))
            invalid(c, "jump across handler boundary");
    }
    /* EXIT may skip the rest of a FOR nested in the enclosing LOOP. */
    while (s.loop) {
        const struct bc_instr *test = &c->code[s.loop - 1];
        if (test->opcode != BC_OP_FOR_TEST)
            invalid(c, "incomplete FOR setup");
        if (target >= s.loop && target < test->op0)
            break;
        s.loop = c->marks[s.loop - 1].outer;
    }
    merge(c, target, s);
}

/* Each delayed range consumes exactly its own operands and yields one
 * value. The enclosing frame is recovered from the opening instruction. */
PRIVATE void verify_argument(struct check *c, struct shape *s) {
    const struct bc_instr *op = &c->code[c->pc], *open;
    struct shape parent;
    if (!s->frame)
        invalid(c, "orphan argument instruction");
    open = &c->code[s->frame - 1];
    parent = c->marks[s->frame - 1].in;
    if (op->opcode == BC_OP_ARG) {
        if (open->opcode != BC_OP_RESOLVE || !s->left || s->resume)
            invalid(c, "unexpected ARG");
        s->resume = op->op0;
    } else if (op->opcode == BC_OP_ARG_END) {
        if (!s->left || s->depth != parent.depth + 1 ||
            (open->opcode == BC_OP_RESOLVE && s->resume != c->pc + 1))
            invalid(c, "invalid argument range");
        consume(c, s, 1);
        s->left--;
        s->resume = 0;
    } else {
        if (s->left || s->resume || s->depth != parent.depth ||
            (op->opcode == BC_OP_CALL) != (open->opcode == BC_OP_RESOLVE))
            invalid(c, "invalid call or index frame");
        *s = parent;
        if (op->opcode == BC_OP_INDEX_END) {
            s->id = open->op0;
            s->ref = ++s->depth;
        } else if (open->flags == BC_FUNC)
            s->depth++;
    }
}

PRIVATE void verify_range(struct check *c, unsigned long begin, unsigned long end, int data) {
    struct shape s = {0};
    unsigned long scope = 0, loop = 0, loops = 0;
    int falls = 1;
    c->start = c->pc = begin;
    c->end = end;
    if (begin >= end || end > c->routine->end)
        invalid(c, "invalid code range");
    for (; c->pc < end; c->pc++) {
        unsigned long pc = c->pc;
        struct mark *m = &c->marks[pc];
        const struct bc_instr *op = &c->code[pc];
        unsigned long a = op->op0, b = op->op1;
        unsigned int flags = op->flags;
        unsigned int code = op->opcode;
        operands(c, op);
        if (!falls) {
            /* Check unreachable tails too, including compiler-inserted RET. */
            s = m->known ? m->in : (struct shape){.scope = scope, .loop = loop};
            if (s.scope != scope || s.loop != loop)
                invalid(c, "jump across structured block");
        }
        merge(c, pc, s);
        falls = 1;
        if (s.scope != scope && code != BC_OP_TRAP_END && code != BC_OP_JMP)
            invalid(c, "incomplete EXIT");
        if ((data || s.frame || s.position || c->routine->link) &&
            !expression_op(code) && !(s.position && code == BC_OP_POSITION) &&
            !(s.frame && code == BC_OP_INDEX_END) && !(c->routine->link && code == BC_OP_LINK))
            invalid(c, "non-expression in delayed range");
        if (s.frame) {
            int call = c->code[s.frame - 1].opcode == BC_OP_RESOLVE;
            if ((!s.left && code != (call ? BC_OP_CALL : BC_OP_INDEX_END)) ||
                (call && s.left && !s.resume && code != BC_OP_ARG))
                invalid(c, "incomplete argument list");
        }
        switch (code) {
            case BC_OP_NOP: case BC_OP_LINE: case BC_OP_PAGE: case BC_OP_TRACE:
            case BC_OP_TRAP_ESC: case BC_OP_CHECK_RUN: case BC_OP_RESTORE:
            case BC_OP_DATA_NEXT: case BC_OP_IMPORT:
                break;
            case BC_OP_PUSH_CONST: case BC_OP_PUSH_RCONST: case BC_OP_SYS_VALUE:
            case BC_OP_DATA_VALUE:
                s.depth++;
                break;
            case BC_OP_CHECK_INT: case BC_OP_CHECK_OPEN: case BC_OP_DUP:
                consume(c, &s, 1);
                s.depth += code == BC_OP_DUP ? 2 : 1;
                break;
            case BC_OP_NEG: case BC_OP_NOT:
                consume(c, &s, 1);
                s.depth++;
                break;
            case BC_OP_UNARY_FUNC: case BC_OP_RND:
                consume(c, &s, code == BC_OP_RND ? a : b);
                s.depth++;
                break;
            case BC_OP_ADD: case BC_OP_SUB: case BC_OP_MUL: case BC_OP_DIV:
            case BC_OP_MOD: case BC_OP_IDIV: case BC_OP_POW: case BC_OP_IN:
            case BC_OP_EQ: case BC_OP_NE: case BC_OP_LT: case BC_OP_LE:
            case BC_OP_GT: case BC_OP_GE: case BC_OP_AND: case BC_OP_OR:
            case BC_OP_EOR: case BC_OP_GETS:
                consume(c, &s, 2);
                s.depth++;
                break;
            case BC_OP_POP: case BC_OP_ASSERT: case BC_OP_ENV_CHANGED:
                consume(c, &s, 1);
                break;
            case BC_OP_SUBSTR: case BC_OP_STORE_SUBSTR:
                consume(c, &s, (flags & 1) + ((flags & 6) == 2));
                if (code == BC_OP_STORE_SUBSTR) {
                    take_ref(c, &s, s.id);
                    consume(c, &s, 1);
                } else {
                    consume(c, &s, 1);
                    s.depth++;
                }
                break;
            case BC_OP_TARGET:
                if (s.ref)
                    invalid(c, "nested store target");
                if (b) {
                    s.frame = pc + 1;
                    s.left = b;
                } else {
                    s.id = a;
                    s.ref = ++s.depth;
                }
                break;
            case BC_OP_STORE:
                take_ref(c, &s, a);
                consume(c, &s, 1);
                break;
            case BC_OP_RESOLVE:
                if ((data || s.frame || s.position || c->routine->link) &&
                    (flags & ~BC_WHOLE_ARRAY) != BC_FUNC)
                    invalid(c, "procedure in expression");
                if (op->op2) {
                    s.frame = pc + 1;
                    s.left = op->op2;
                    s.resume = 0;
                } else if ((flags & ~BC_WHOLE_ARRAY) == BC_FUNC)
                    s.depth++;
                break;
            case BC_OP_ARG_END:
                if (data && pc + 1 == end) {
                    consume(c, &s, 1);
                    empty(c, s);
                    falls = 0;
                    break;
                }
                /* fall through */
            case BC_OP_ARG: case BC_OP_CALL: case BC_OP_INDEX_END:
                verify_argument(c, &s);
                break;
            case BC_OP_SHORT:
                consume(c, &s, 1);
                s.depth++;
                merge(c, a, s);
                break;
            case BC_OP_JMP_T: case BC_OP_JMP_F:
                consume(c, &s, 1);
                verify_jump(c, s, a);
                break;
            case BC_OP_JMP:
                verify_jump(c, s, a);
                falls = 0;
                break;
            case BC_OP_TRAP_ENTER: case BC_OP_TRAP_ARM: case BC_OP_TRAP_DISARM:
            case BC_OP_TRAP_END: case BC_OP_RETRY:
                empty(c, s);
                verify_trap(c, &s, &scope);
                falls = code != BC_OP_RETRY;
                break;
            case BC_OP_FOR_VAR:
                take_ref(c, &s, s.id);
                if (a != loops++)
                    invalid(c, "invalid FOR slot");
                m->outer = loop;
                s.loop = loop = pc + 1;
                break;
            case BC_OP_FOR_STORE: case BC_OP_FOR_LIMIT: case BC_OP_FOR_STEP:
            case BC_OP_FOR_TEST: {
                unsigned int prev = code == BC_OP_FOR_STORE ? BC_OP_FOR_VAR :
                    code == BC_OP_FOR_LIMIT ? BC_OP_FOR_STORE :
                    code == BC_OP_FOR_STEP ? BC_OP_FOR_LIMIT : BC_OP_FOR_STEP;
                if (!loop || c->code[loop - 1].opcode != prev ||
                    c->code[loop - 1].op0 != (code == BC_OP_FOR_TEST ? b : a))
                    invalid(c, "invalid FOR setup");
                m->outer = c->marks[loop - 1].outer;
                if (code == BC_OP_FOR_TEST) {
                    if (a < pc + 2 || a >= end || c->code[a - 1].opcode != BC_OP_FOR_NEXT)
                        invalid(c, "invalid FOR exit");
                    s.loop = m->outer;
                    merge(c, a, s);
                } else
                    consume(c, &s, 1);
                s.loop = loop = pc + 1;
                break;
            }
            case BC_OP_FOR_NEXT:
                if (!loop || loop != a || c->code[loop - 1].opcode != BC_OP_FOR_TEST ||
                    c->code[loop - 1].op0 != pc + 1 || c->code[loop - 1].op1 != b)
                    invalid(c, "invalid FOR back edge");
                merge(c, a, s);
                s.loop = loop = c->marks[loop - 1].outer;
                break;
            case BC_OP_DIM:
                consume(c, &s, 2 * b + 1);
                break;
            case BC_OP_STOP: case BC_OP_PRINT:
                consume(c, &s, a);
                break;
            case BC_OP_SYS_STAT: {
                const char *name = c->unit->strings[c->unit->ids[a].str_idx];
                /* The compiler uses dedicated instructions for these forms. */
                if (!strcmp(name, "assert") || (b == 1 && !strcmp(name, "env_changed")))
                    invalid(c, "invalid SYS encoding");
                if (b == 1 && (ext_string_command(name) || !strcmp(name, "memdump")))
                    consume(c, &s, 1);
                break;
            }
            case BC_OP_OPEN:
                consume(c, &s, 2 + (a == randomSYM));
                break;
            case BC_OP_CLOSE:
                consume(c, &s, !flags);
                break;
            case BC_OP_SELECT_IN: case BC_OP_SELECT_OUT: case BC_OP_SYS_FILE:
                consume(c, &s, flags);
                break;
            case BC_OP_COPY: case BC_OP_CURSOR:
                consume(c, &s, 2);
                break;
            case BC_OP_FILE_BEGIN: case BC_OP_USING: case BC_OP_INPUT_BEGIN:
                if (s.io)
                    invalid(c, "nested I/O operation");
                if (code != BC_OP_INPUT_BEGIN)
                    consume(c, &s, 1);
                s.io = pc + 1;
                if (code == BC_OP_FILE_BEGIN) {
                    merge(c, a, s);
                    s.position = a;
                }
                break;
            case BC_OP_POSITION:
                if (s.position != pc + 1)
                    invalid(c, "invalid file position");
                consume(c, &s, flags);
                s.position = 0;
                break;
            case BC_OP_FORMAT: case BC_OP_WRITE: case BC_OP_READ: case BC_OP_INPUT: {
                const struct bc_instr *open = s.io ? &c->code[s.io - 1] : NULL;
                if (!open || (code == BC_OP_FORMAT && open->opcode != BC_OP_USING) ||
                    (code == BC_OP_WRITE && (open->opcode != BC_OP_FILE_BEGIN || !open->flags)) ||
                    (code == BC_OP_READ && (open->opcode != BC_OP_FILE_BEGIN || open->flags)) ||
                    (code == BC_OP_INPUT && open->opcode != BC_OP_INPUT_BEGIN &&
                     (open->opcode != BC_OP_FILE_BEGIN || open->flags)))
                    invalid(c, "invalid I/O operation");
                if (code == BC_OP_INPUT)
                    s.depth++;
                else if (code == BC_OP_READ) {
                    take_ref(c, &s, a);
                    if (flags) {
                        s.depth++;
                        s.ref = ++s.depth;
                        s.id = a;
                    }
                } else
                    consume(c, &s, 1);
                break;
            }
            case BC_OP_IO_END:
                if (!s.io)
                    invalid(c, "orphan I/O terminator");
                s.io = 0;
                break;
            case BC_OP_RET_VALUE: case BC_OP_RET:
                if (c->routine->kind == BC_MAIN ||
                    (code == BC_OP_RET_VALUE && c->routine->kind != BC_FUNC))
                    invalid(c, "invalid return");
                if (code == BC_OP_RET_VALUE)
                    consume(c, &s, 1);
                empty(c, s);
                falls = 0;
                break;
            case BC_OP_HALT: case BC_OP_END: case BC_OP_RUN: case BC_OP_LINK:
                if ((code == BC_OP_HALT && (c->routine->kind != BC_MAIN || pc + 1 != end)) ||
                    (code == BC_OP_LINK && (!c->routine->link || pc + 1 != end)))
                    invalid(c, "invalid terminator");
                if (code == BC_OP_RUN || code == BC_OP_LINK)
                    consume(c, &s, 1);
                empty(c, s);
                falls = 0;
                break;
            default:
                invalid(c, "unverified instruction");
        }
    }
    if (falls || scope || loop || (!data && loops != c->routine->nr_loops))
        invalid(c, "unterminated code range");
}

PUBLIC void bc_verify(const struct bc_program *unit, int direct_func) {
    struct check c = {0};
    unsigned long i, main_end;
    c.unit = unit;
    c.code = unit->code;
    c.marks = calloc(unit->nr_code, sizeof(*c.marks));
    if (!c.marks)
        run_error(COMPILE_ERR, "Out of memory verifying instructions");

    c.routine = &unit->routines.items[0];
    main_end = unit->nr_data ? unit->data[0].entry : c.routine->end;
    if (!main_end || c.code[main_end - 1].opcode != BC_OP_HALT)
        invalid(&c, "missing main HALT");
    if (direct_func) {
        /* A function inspected at STOP ends its expression with ARG_END.
         * Only the compiler can request this layout, never a saved file. */
        verify_range(&c, 0, main_end - 1, 1);
        verify_range(&c, main_end - 1, main_end, 0);
    } else
        verify_range(&c, 0, main_end, 0);
    for (i = 0; i < unit->nr_data; i++) {
        unsigned long end = i + 1 == unit->nr_data ? c.routine->end : unit->data[i + 1].entry;
        if (i && unit->data[i].line < unit->data[i - 1].line)
            invalid(&c, "unordered DATA");
        verify_range(&c, unit->data[i].entry, end, 1);
    }
    for (i = 1; i < unit->routines.count; i++) {
        c.routine = &unit->routines.items[i];
        if (c.code[c.routine->end - 1].opcode != (c.routine->link ? BC_OP_LINK : BC_OP_RET))
            invalid(&c, "missing routine terminator");
        verify_range(&c, c.routine->start, c.routine->end, 0);
    }
    free(c.marks);
}

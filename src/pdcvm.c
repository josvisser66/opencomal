/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OCB1 execution, activation and operand stacks, and suspended continuations. */

#include "pdcglob.h"
#include "pdcbyte.h"
#include "pdcimage.h"
#include "pdcexec.h"
#include "pdcprog.h"
#include "pdclist.h"
#include "pdcmisc.h"
#include "pdcenv.h"
#include "pdcsym.h"
#include "pdcstr.h"
#include "pdcexp.h"
#include "pdcval.h"
#include "pdcmod.h"
#include "pdcext.h"
#include "pdcscan.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#ifndef OS_MSDOS
#include <unistd.h>
#endif

#ifdef HAS_ROUND
extern double round(double x);
#define BC_ROUND round
#else
#define BC_ROUND my_round
#endif

/* A location borrows the variable, never its current string payload.
 * Offset zero addresses a scalar or the first element. -1 denotes the
 * entire array. The variable and its layout outlive each use. */
struct bc_ref {
    struct var_item *var;
    long offset;
};

struct bc_value {
    enum VAL_TYPE type;
    int owns_string;
    union {
        long i;
        double f;
        struct string *s;
        struct var_item *a;
        struct bc_ref ref;
    } v;
};

struct bc_stack {
    struct bc_value *data;
    unsigned long size;
    unsigned long cap;
};

PRIVATE void bc_stack_reserve(struct bc_stack *st, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_value *ndata;

    if (st->size > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode stack overflow");

    need = st->size + add;

    if (need <= st->cap)
        return;

    cap = st->cap ? st->cap : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    ndata = (struct bc_value *) realloc(st->data, cap * sizeof(struct bc_value));

    if (!ndata)
        run_error(COMPILE_ERR, "Out of memory while running bytecode");

    st->data = ndata;
    st->cap = cap;
}

/* A stack value can borrow variable storage until a call or assignment
 * can change or release that storage. */
PRIVATE void bc_keep_value(struct bc_value *v) {
    if (v->type == V_STRING && !v->owns_string) {
        v->v.s = str_dup(RUN_POOL, v->v.s);
        v->owns_string = 1;
    }
}

PRIVATE void bc_value_free(struct bc_value *v) {
    if (v->type == V_STRING && v->v.s && v->owns_string)
        mem_free(v->v.s);

    v->type = V_ERROR;
    v->owns_string = 0;
}

PRIVATE void bc_stack_push(struct bc_stack *st, struct bc_value v) {
    bc_stack_reserve(st, 1);
    st->data[st->size++] = v;
}

PRIVATE struct bc_value bc_stack_pop(struct bc_stack *st) {
    struct bc_value v;

    if (st->size == 0)
        run_error(COMPILE_ERR, "Bytecode stack underflow");

    v = st->data[--st->size];
    return v;
}

PRIVATE int bc_value_truth(struct bc_value *v) {
    if (v->type == V_INT)
        return v->v.i != 0;

    if (v->type == V_FLOAT)
        return v->v.f != 0;

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE int bc_value_is_num(struct bc_value *v) {
    return v->type == V_INT || v->type == V_FLOAT;
}

PRIVATE double bc_value_to_double(struct bc_value *v) {
    if (v->type == V_INT)
        return (double) v->v.i;

    if (v->type == V_FLOAT)
        return v->v.f;

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE long bc_value_to_long(struct bc_value *v, int whole) {
    if (v->type == V_INT)
        return v->v.i;

    if (v->type == V_FLOAT)
        return d2int(v->v.f, whole);

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE int bc_check_only_spaces(char *s) {
    while (*s == ' ')
        s++;

    return *s == '\0';
}

PRIVATE struct string *bc_string_concat(struct string *a, struct string *b) {
    struct string *r = str_make3(RUN_POOL, a->len + b->len);

    memcpy(r->s, a->s, (size_t) a->len);
    memcpy(r->s + a->len, b->s, (size_t) b->len);
    r->s[a->len + b->len] = '\0';
    r->len = a->len + b->len;
    return r;
}

PRIVATE struct string *bc_string_repeat(struct string *s, long n) {
    struct string *r;
    long i;
    char *p;

    if (n < 0)
        run_error(TYPE_ERR, "String repeat count must be >= 0");

    r = str_make3(RUN_POOL, s->len * n);
    p = r->s;

    for (i = 0; i < n; i++) {
        memcpy(p, s->s, (size_t) s->len);
        p += s->len;
    }

    r->s[r->len] = '\0';
    return r;
}

PRIVATE struct bc_value bc_value_num_op(unsigned int opcode,
                                        struct bc_value *a,
                                        struct bc_value *b) {
    struct bc_value r;
    long i1;
    long i2;
    long i3;
    int min1;
    int min2;
    int do_float = 0;
    double d1;
    double d2;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (!bc_value_is_num(a) || !bc_value_is_num(b))
        run_error(TYPE_ERR, "Numeric operands expected");

    if (opcode == BC_OP_ADD && a->type == V_STRING && b->type == V_STRING)
        fatal("unreachable");

    if (opcode == BC_OP_IDIV) {
        d1 = bc_value_to_double(a);
        d2 = bc_value_to_double(b);

        if (d2 == 0)
            run_error(DIV0_ERR, "Division by Zero (0)");

        if (a->type == V_INT && b->type == V_INT) {
            r.type = V_INT;
            r.v.i = a->v.i / b->v.i;
        } else {
            r.type = V_FLOAT;
            r.v.f = floor(d1 / d2);
        }

        return r;
    }

    if (opcode == BC_OP_MOD) {
        d1 = bc_value_to_double(a);
        d2 = bc_value_to_double(b);

        if (d2 == 0)
            run_error(DIV0_ERR, "Division by Zero (0)");

        if (a->type == V_INT && b->type == V_INT) {
            r.type = V_INT;
            r.v.i = a->v.i % b->v.i;
        } else {
            r.type = V_FLOAT;
            r.v.f = fmod(d1, d2);
        }

        return r;
    }

    if (opcode == BC_OP_POW) {
        r.type = V_FLOAT;
        r.v.f = pow(bc_value_to_double(a), bc_value_to_double(b));
        return r;
    }

    if (a->type == V_INT && b->type == V_INT) {
        i1 = a->v.i;
        i2 = b->v.i;

        switch (opcode) {
            case BC_OP_ADD:
                min1 = i1 < 0;
                min2 = i2 < 0;
                i3 = i1 + i2;

                if (min1 == min2) {
                    if ((min1 && i3 >= 0) || (!min1 && i3 < 0))
                        do_float = 1;
                }

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 + (double) i2;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_SUB:
                i2 = -i2;
                min1 = i1 < 0;
                min2 = i2 < 0;
                i3 = i1 + i2;

                if (min1 == min2) {
                    if ((min1 && i3 >= 0) || (!min1 && i3 < 0))
                        do_float = 1;
                }

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 - (double) b->v.i;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_MUL:
                i3 = i1 * i2;

                if (i1 != 0 && i2 != 0 && ((i3 % i1 != 0) || (i3 % i2 != 0)))
                    do_float = 1;

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 * (double) i2;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_DIV:
                if (i2 == 0)
                    run_error(DIV0_ERR, "Divide by Zero (0)");

                if (i1 % i2 == 0) {
                    r.type = V_INT;
                    r.v.i = i1 / i2;
                } else {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 / (double) i2;
                }
                break;

            default:
                fatal("Unsupported integer opcode");
        }
        return r;
    }
    d1 = bc_value_to_double(a);
    d2 = bc_value_to_double(b);

    switch (opcode) {
        case BC_OP_ADD:
            d1 = d1 + d2;
            break;
        case BC_OP_SUB:
            d1 = d1 - d2;
            break;
        case BC_OP_MUL:
            d1 = d1 * d2;
            break;
        case BC_OP_DIV:
            if (d2 == 0)
                run_error(DIV0_ERR, "Division by Zero (0)");

            d1 = d1 / d2;
            break;
        default:
            fatal("Unsupported float opcode");
    }

    r.type = V_FLOAT;
    r.v.f = d1;
    return r;
}

PRIVATE struct bc_value bc_value_binary(unsigned int opcode,
                                        struct bc_value *a,
                                        struct bc_value *b) {
    struct bc_value r;
    int cmp;
    long li;
    double lf;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (opcode == BC_OP_IN) {
        if (a->type != V_STRING || b->type != V_STRING)
            run_error(TYPE_ERR, "String operands expected");

        r.type = V_INT;
        r.v.i = str_search(a->v.s, b->v.s);
        return r;
    }

    if (opcode == BC_OP_ADD && a->type == V_STRING && b->type == V_STRING) {
        r.type = V_STRING;
        r.owns_string = 1;
        r.v.s = bc_string_concat(a->v.s, b->v.s);
        return r;
    }

    if (opcode == BC_OP_MUL && a->type == V_STRING && bc_value_is_num(b)) {
        r.type = V_STRING;
        r.owns_string = 1;

        if (b->type == V_INT)
            r.v.s = bc_string_repeat(a->v.s, b->v.i);
        else
            r.v.s = bc_string_repeat(a->v.s, (long) b->v.f);

        return r;
    }

    if (opcode == BC_OP_EQ || opcode == BC_OP_NE || opcode == BC_OP_LT
        || opcode == BC_OP_LE || opcode == BC_OP_GT || opcode == BC_OP_GE) {
        if (a->type == V_STRING || b->type == V_STRING) {
            if (a->type != V_STRING || b->type != V_STRING)
                run_error(TYPE_ERR, "String type mismatch in comparison");

            cmp = str_cmp(a->v.s, b->v.s);
        } else {
            if (a->type == V_INT)
                lf = (double) a->v.i;
            else
                lf = a->v.f;

            if (b->type == V_INT)
                li = b->v.i;
            else
                li = 0;

            if (b->type == V_INT)
                cmp = (lf > (double) li) - (lf < (double) li);
            else
                cmp = (lf > b->v.f) - (lf < b->v.f);
        }

        r.type = V_INT;

        switch (opcode) {
            case BC_OP_EQ:
                r.v.i = (cmp == 0);
                break;
            case BC_OP_NE:
                r.v.i = (cmp != 0);
                break;
            case BC_OP_LT:
                r.v.i = (cmp < 0);
                break;
            case BC_OP_LE:
                r.v.i = (cmp <= 0);
                break;
            case BC_OP_GT:
                r.v.i = (cmp > 0);
                break;
            case BC_OP_GE:
                r.v.i = (cmp >= 0);
                break;
            default:
                fatal("relop switch");
        }

        return r;
    }

    if (opcode == BC_OP_AND || opcode == BC_OP_OR || opcode == BC_OP_EOR) {
        int av = bc_value_truth(a);
        int bv = bc_value_truth(b);

        r.type = V_INT;

        if (opcode == BC_OP_AND)
            r.v.i = av && bv;
        else if (opcode == BC_OP_OR)
            r.v.i = av || bv;
        else
            r.v.i = (av && !bv) || (!av && bv);

        return r;
    }

    return bc_value_num_op(opcode, a, b);
}

PRIVATE long bc_file_eof(long fno) {
    struct file_rec *f = fsearch(fno);

    if (!f)
        run_error(EOF_ERR, "File not open");

#ifdef OS_MSDOS
    {
        extern int eof(int file);
        int rc = eof(f->hfno);

        if (rc == -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        return rc;
    }
#else
    {
        off_t cur = lseek(f->hfno, (off_t) 0, SEEK_CUR);
        off_t end;

        if (cur == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        end = lseek(f->hfno, (off_t) 0, SEEK_END);

        if (end == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        if (lseek(f->hfno, cur, SEEK_SET) == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        return cur >= end;
    }
#endif
}

PRIVATE struct bc_value bc_runtime_const_value(unsigned long sym, int eod) {
    struct bc_value r;

    r.type = V_ERROR;
    r.owns_string = 0;

    switch ((int) sym) {
        case _TRUE:
            r.type = V_INT;
            r.v.i = 1;
            return r;
        case _FALSE:
            r.type = V_INT;
            r.v.i = 0;
            return r;
        case _PI:
            r.type = V_FLOAT;
            r.v.f = SYS_PI;
            return r;
        case _EOD:
            r.type = V_INT;
            r.v.i = eod;
            return r;
        case _ERR:
            r.type = V_INT;
            r.v.i = curenv->lasterr;
            return r;
        case _ERRLINE:
            r.type = V_INT;
            r.v.i = curenv->lasterrline;
            return r;
        case _ERRTEXT:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, curenv->lasterrmsg, 0);
            return r;
        case _DIR:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_dir_string(), 1);
            return r;
        case _UNIT:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_unit_string(), 1);
            return r;
        case _KEY:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_key(0), 1);
            return r;
        default:
            run_error(COMPILE_ERR, "Unsupported runtime constant token %lu", sym);
    }

    return r;
}

PRIVATE struct bc_value bc_value_unary_func(unsigned long sym, int has_arg,
                                            struct bc_value *a) {
    struct bc_value r;
    long l;
    double d = 0;
    char *endptr;
    char *s;
    char buf[96];

    r.type = V_ERROR;
    r.owns_string = 0;

    if ((int) sym == _INKEY) {
        if (has_arg)
            l = (long) bc_value_to_double(a);
        else
            l = -1;

        s = sys_key(l);

        if (*s)
            my_printf(MSG_DIALOG, 0, s);

        r.type = V_STRING;
        r.owns_string = 1;
        r.v.s = str_make(RUN_POOL, s, 1);
        return r;
    }

    if (!has_arg)
        run_error(COMPILE_ERR, "Unary bytecode op missing argument");

    switch ((int) sym) {
        case _VAL:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for VAL");

            s = a->v.s->s;

            while (*s == ' ')
                s++;

            if (!*s)
                run_error(VAL_ERR, "Empty string on VAL");

            l = strtol(s, &endptr, 10);

            if (*endptr == '.' || *endptr == 'e' || *endptr == 'E') {
                d = strtod(s, &endptr);

                if (!bc_check_only_spaces(endptr))
                    run_error(VAL_ERR, "Invalid additional data");

                r.type = V_FLOAT;
                r.v.f = d;
            } else {
                if (!bc_check_only_spaces(endptr))
                    run_error(VAL_ERR, "Invalid additional data");

                r.type = V_INT;
                r.v.i = l;
            }

            return r;

        case _ORD:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for ORD");

            r.type = V_INT;
            r.v.i = (unsigned char) a->v.s->s[0];
            return r;

        case _COMAL_LOWER:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for LOWER$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_dup(RUN_POOL, a->v.s);
            strlwr(r.v.s->s);
            return r;

        case _COMAL_UPPER:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for UPPER$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_dup(RUN_POOL, a->v.s);
            strupr(r.v.s->s);
            return r;

        case _LEN:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for LEN");

            r.type = V_INT;
            r.v.i = a->v.s->len;
            return r;

        case _CHR:
            l = bc_value_to_long(a, 1);

            if (l <= 0 || l > 255)
                run_error(CHR_ERR, "Illegal value for CHR$ (0<x<=255)");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make3(RUN_POOL, 1);
            r.v.s->len = 1;
            r.v.s->s[0] = (char) l;
            r.v.s->s[1] = '\0';
            return r;

        case _SPC:
            l = bc_value_to_long(a, 1);

            if (l < 0)
                run_error(SPC_ERR, "Illegal parameter for SPC$ (<0)");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make3(RUN_POOL, l);
            r.v.s->len = l;
            memset(r.v.s->s, ' ', (size_t) l);
            r.v.s->s[l] = '\0';
            return r;

        case _STR:
            if (a->type == V_INT)
                snprintf(buf, sizeof(buf), "%ld", a->v.i);
            else if (a->type == V_FLOAT)
                snprintf(buf, sizeof(buf), "%G", a->v.f);
            else
                run_error(TYPE_ERR, "Numeric expected for STR$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, buf, 0);
            return r;

        case _SGN:
            d = bc_value_to_double(a);
            r.type = V_INT;
            r.v.i = (d > 0) - (d < 0);
            return r;

        case _NOT:
            r.type = V_INT;
            r.v.i = !bc_value_truth(a);
            return r;

        case _EOF:
            l = bc_value_to_long(a, 1);
            r.type = V_INT;
            r.v.i = bc_file_eof(l);
            return r;

        case _RAD:
            d = (bc_value_to_double(a) * SYS_PI) / 180.0;
            break;
        case _DEG:
            d = (bc_value_to_double(a) * 180.0) / SYS_PI;
            break;
        case _FRAC:
            d = my_frac(bc_value_to_double(a));
            break;
        case _ROUND:
            d = BC_ROUND(bc_value_to_double(a));
            break;
        case _ABS:
            d = fabs(bc_value_to_double(a));
            break;
        case _ACS:
            d = acos(bc_value_to_double(a));
            break;
        case _ASN:
            d = asin(bc_value_to_double(a));
            break;
        case _ATN:
            d = atan(bc_value_to_double(a));
            break;
        case _COS:
            d = cos(bc_value_to_double(a));
            break;
        case _EXP:
            d = exp(bc_value_to_double(a));
            break;
        case _INT:
            d = bc_value_to_double(a);

            if (d >= 0)
                d = floor(d);
            else
                d = -floor(fabs(d));

            break;
        case _LN:
            d = log(bc_value_to_double(a));
            break;
        case _LOG:
            d = log10(bc_value_to_double(a));
            break;
        case _SIN:
            d = sin(bc_value_to_double(a));
            break;
        case _SQR:
            d = bc_value_to_double(a);

            if (d < 0)
                run_error(VAL_ERR, "Complex numbers not supported");

            d = sqrt(d);
            break;
        case _TAN:
            d = tan(bc_value_to_double(a));
            break;

        default:
            run_error(COMPILE_ERR,
                      "Unsupported unary function token %lu in bytecode VM", sym);
    }

    r.type = V_FLOAT;
    r.v.f = d;
    return r;
}

PRIVATE struct bc_value bc_value_unary(unsigned int opcode,
                                       struct bc_value *a) {
    struct bc_value r;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (opcode == BC_OP_NOT) {
        r.type = V_INT;
        r.v.i = !bc_value_truth(a);
        return r;
    }

    if (opcode == BC_OP_NEG) {
        if (a->type == V_INT) {
            r.type = V_INT;
            r.v.i = -a->v.i;
            return r;
        }

        if (a->type == V_FLOAT) {
            r.type = V_FLOAT;
            r.v.f = -a->v.f;
            return r;
        }

        run_error(TYPE_ERR, "Numeric operand expected");
    }

    fatal("Unsupported unary opcode");
    return r;
}

PRIVATE void bc_substr_bounds(struct string *s, unsigned int flags,
                              long raw_from, long raw_to,
                              long *from, long *to) {
    *from = (flags & 1) ? raw_from : 1;
    *to = (flags & 2) ? raw_to : s->len;
    if (*from < 0)
        *from += s->len + 1;
    if (flags & 4)
        *to = *from;
    else if (*to < 0)
        *to += s->len + 1;

    if (*from > *to)
        run_error(SUBSTR_ERR, "Substring specifier incorrect (from>to)");
    if (*from < 1)
        run_error(SUBSTR_ERR, "Substring specifier start < 1");
}

PRIVATE struct sym_env *bc_dim_target_env(unsigned long mode) {
    struct sym_env *env;
    struct comal_line *proc;

    if (mode == dimSYM)
        return sym_newvarenv(curenv->curenv);

    proc = curenv->curenv ? curenv->curenv->curproc : NULL;

    if (mode == localSYM) {
        if (!proc)
            run_error(CMD_ERR, "LOCAL can only execute inside PROC/FUNC");

        return curenv->curenv;
    }

    if (mode == staticSYM) {
        if (!proc)
            run_error(CMD_ERR, "STATIC can only execute inside PROC/FUNC");

        env = proc->lc.pfrec.staticenv;

        if (!env) {
            env = sym_newenv(1, NULL, NULL, proc,
                             proc->lc.pfrec.id ? proc->lc.pfrec.id->id_name : "STATIC");
            proc->lc.pfrec.staticenv = env;
        }

        return env;
    }

    run_error(COMPILE_ERR, "Invalid DIM/LOCAL/STATIC mode %lu", mode);
    return NULL;
}

PRIVATE struct arr_dim *bc_dim_pop_dims(struct bc_stack *st, unsigned long nr_dims) {
    unsigned long i;
    struct arr_dim *root = NULL;

    for (i = 0; i < nr_dims; i++) {
        struct bc_value topv = bc_stack_pop(st);
        struct bc_value botv = bc_stack_pop(st);
        long top = bc_value_to_long(&topv, 1);
        long bottom = bc_value_to_long(&botv, 1);
        struct arr_dim *work;

        bc_value_free(&topv);
        bc_value_free(&botv);

        if (bottom > top)
            run_error(DIM_ERR, "Dimension error (top<bottom)");

        work = GETCORE(RUN_POOL, struct arr_dim);
        work->bottom = bottom;
        work->top = top;
        work->next = root;
        root = work;
    }

    return root;
}

PRIVATE void bc_exec_dim(struct bc_rt_id *ids, unsigned long nr_ids,
                         unsigned long idx, unsigned long nr_dims,
                         unsigned long mode, long strlen,
                         struct bc_stack *st) {
    struct sym_env *env;
    struct arr_dim *arrdim;
    struct var_item *var;

    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");

    arrdim = bc_dim_pop_dims(st, nr_dims);
    env = bc_dim_target_env(mode);

    if (mode == staticSYM && sym_search(env, ids[idx].id, S_VAR)) {
        if (arrdim)
            free_list((struct my_list *) arrdim);

        return;
    }

    var = var_newvar(ids[idx].id->type, arrdim, strlen);

    if (!sym_enter(env, ids[idx].id, S_VAR, var))
        run_error(VAR_ERR, "Variable %s exists", ids[idx].id->id_name);
}

/* Entries live exactly as long as the declaring activation. Never cache a
 * miss or a result from an enclosing scope, which a later LOCAL can hide. */
PRIVATE struct sym_item *bc_find_var(struct id_rec *id) {
    struct sym_env *env = curenv->curenv;
    struct sym_item *item = env->local_vars[id->var_slot];
    if (item && item->id == id && !comal_debug) {
#ifdef BC_PROFILE
        bytecode_profile.local_hits++;
#endif
        return item;
    }
    return sym_search(env, id, S_VAR);
}

PRIVATE struct var_item *bc_lookup_var(struct bc_rt_id *rt_id, int create) {
    struct sym_item *sym;
    struct sym_env *env;
    struct var_item *var;

    sym = bc_find_var(rt_id->id);

    if (!sym && create) {
        env = sym_newvarenv(curenv->curenv);
        var = var_newvar(rt_id->id->type, NULL, DEFAULT_STRLEN);

        sym = sym_enter(env, rt_id->id, S_VAR, var);
        if (!sym)
            run_error(VAR_ERR, "Variable %s exists", rt_id->id->id_name);
    }

    if (!sym)
        run_error(UNFUNC_ERR, "Unknown identifier %s", rt_id->id->id_name);

    return sym->data.var;
}

PRIVATE struct bc_ref bc_variable(struct var_item *var) {
    struct bc_ref ref = {var, var->array ? -1 : 0};
    return ref;
}

PRIVATE struct bc_value bc_reference(struct bc_ref ref) {
    struct bc_value v = {0};
    v.type = V_REF;
    v.v.ref = ref;
    return v;
}

PRIVATE struct bc_ref bc_checked_ref(struct bc_value *v) {
    if (v->type != V_REF || !v->v.ref.var)
        run_error(COMPILE_ERR, "Missing bytecode storage reference");
    return v->v.ref;
}

PRIVATE void *bc_ref_data(struct bc_ref ref) {
    char *data = var_data(ref.var);
    if (ref.offset > 0)
        data += ref.offset * type_size(ref.var->type);
    return data;
}

PRIVATE struct bc_value bc_read_storage(struct bc_ref ref) {
    struct var_item *var = ref.var;
    void *ptr = bc_ref_data(ref);
    struct bc_value v;
    v.type = var->type;
    v.owns_string = 0;
    if (var->type == V_INT)
        v.v.i = *(long *) ptr;
    else if (var->type == V_FLOAT)
        v.v.f = *(double *) ptr;
    else {
        struct string **spp = ptr;
        if (!*spp)
            *spp = str_make(RUN_POOL, "", 0);
        v.v.s = *spp;
    }
    return v;
}

/* Whole arrays accept a conforming array or a scalar fill. Both sides
 * can be aliases, including a source element of the destination array. */
PRIVATE void bc_store_array(struct var_item *var, struct bc_value *v) {
    long i, count = var->array->nritems;
    void *data = var_data(var);

    if (v->type == V_ARRAY) {
        struct var_item *src = v->v.a;
        void *source;
        if (!src || !src->array || src->array->nritems != count)
            run_error(ARRAY_ERR, "Arrays are of unequal sizes");
        if (src->type != var->type)
            run_error(ARRAY_ERR, "Arrays are of different type (int/float mismatch)");
        source = var_data(src);
        if (data == source)
            return;
        if (var->type != V_STRING)
            memcpy(data, source, (size_t) count * type_size(var->type));
        else {
            struct string **to = data, **from = source;
            for (i = 0; i < count; i++) {
                if (to[i])
                    mem_free(to[i]);
                to[i] = from[i] ? str_dup(RUN_POOL, from[i]) : NULL;
            }
        }
    } else if (var->type == V_STRING) {
        struct string **to = data;
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Type mismatch in assignment (string expected)");
        bc_keep_value(v);
        for (i = 0; i < count; i++) {
            if (to[i])
                mem_free(to[i]);
            to[i] = str_dup(RUN_POOL, v->v.s);
        }
    } else if (!bc_value_is_num(v))
        run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
    else if (var->type == V_INT) {
        long value = bc_value_to_long(v, 0);
        for (i = 0; i < count; i++)
            ((long *)data)[i] = value;
    } else {
        double value = bc_value_to_double(v);
        for (i = 0; i < count; i++)
            ((double *)data)[i] = value;
    }
}

PRIVATE void bc_store_storage(struct bc_ref ref, struct bc_value *v,
                              struct id_rec *id) {
    if (ref.offset < 0) {
        bc_store_array(ref.var, v);
        return;
    }
    if (v->type == V_ARRAY)
        run_error(ARRAY_ERR,
                  "You are trying to assign an array to simple variable %s. Why?",
                  id->id_name);

    if (ref.var->type == V_STRING) {
        struct string **dest = bc_ref_data(ref);
        struct string *copy;
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Type mismatch in assignment (string expected)");
        copy = str_maxdup(RUN_POOL, v->v.s, ref.var->strlen);
        if (*dest)
            mem_free(*dest);
        *dest = copy;
    } else {
        if (!bc_value_is_num(v))
            run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
        val_copy(bc_ref_data(ref), &v->v, ref.var->type, v->type);
    }
}

PRIVATE void bc_store_substr(struct bc_ref ref, unsigned int flags,
                             long raw_from, long raw_to, struct bc_value *v) {
    struct string **spp;
    long from;
    long to;

    if (ref.offset < 0)
        run_error(ARRAY_ERR, "Substring assignment requires a single string");
    if (ref.var->type != V_STRING || v->type != V_STRING)
        run_error(TYPE_ERR, "Type mismatch in substring assignment (string expected)");

    spp = bc_ref_data(ref);
    if (!*spp)
        *spp = str_make(RUN_POOL, "", 0);
    bc_substr_bounds(*spp, flags, raw_from, raw_to, &from, &to);
    if (v->v.s == *spp)
        bc_keep_value(v);
    if ((*spp)->len < to)
        str_extend(RUN_POOL, spp, to);
    if (from == to)
        (*spp)->s[from - 1] = v->v.s->len ? v->v.s->s[0] : ' ';
    else
        str_partcpy2(*spp, v->v.s, from, to);
}

PRIVATE struct bc_value bc_const_value(struct bc_rt_const *consts,
                                       unsigned long nr_consts,
                                       char **strings,
                                       unsigned long idx) {
    struct bc_value v;

    v.type = V_ERROR;
    v.owns_string = 0;

    if (idx >= nr_consts)
        run_error(COMPILE_ERR, "Bytecode constant index out of range");

    if (consts[idx].kind == BC_CONST_INT) {
        v.type = V_INT;
        v.v.i = consts[idx].ival;
        return v;
    }

    if (consts[idx].kind == BC_CONST_FLOAT) {
        v.type = V_FLOAT;
        v.v.f = consts[idx].fval;
        return v;
    }

    v.type = V_STRING;
    v.owns_string = 1;
    v.v.s = str_make(RUN_POOL, strings[consts[idx].str_idx], 0);
    return v;
}

PRIVATE struct string *bc_char_cache[256];

PRIVATE void bc_char_cache_reset() {
    memset(bc_char_cache, 0, sizeof(bc_char_cache));
}

PRIVATE struct string *bc_char_cache_get(unsigned char ch) {
    struct string *s = bc_char_cache[(unsigned int) ch];

    if (!s) {
        s = str_make3(RUN_POOL, 1);
        s->len = 1;
        s->s[0] = (char) ch;
        s->s[1] = '\0';
        bc_char_cache[(unsigned int) ch] = s;
    }

    return s;
}

struct bc_rt_trap_scope {
    unsigned long handler_pc;
    unsigned long end_pc;
    unsigned long arm_pc;
    unsigned long frame_depth;
    unsigned long stack_depth;
    struct sym_env *env;
    int active;
};

enum bc_frame_kind { BC_BINDING, BC_RUNNING, BC_INDEX, BC_FRAGMENT, BC_EVAL, BC_IO };

struct bc_io {
    long number, bytes;
    int writing;
    char format[32];
    char *line, *cursor, *prompt;
};

/* The checked numeric location belongs to the variable, including when
 * reached via REF. Re-read it after the body, which may have changed it. */
union bc_number {
    long i;
    double f;
};

struct bc_for_state {
    void *counter;
    enum VAL_TYPE type;
    union bc_number limit, step;
};

struct bc_frame {
    enum bc_frame_kind kind;
    struct bc_routine *routine;
    struct bc_unit *caller_unit, *dynamic;
    struct bc_io *io;
    struct sym_env *parent;
    unsigned long argc;
    struct bc_for_state *loops;
    unsigned long return_pc;
    unsigned long stack_base;
    unsigned long trap_base;
    struct sym_env *env;
    struct sym_env *caller_env;
    struct comal_line *caller;
    unsigned long bound;
    /* Index evaluation and NAME use the same unwind path as calls. */
    struct bc_ref location;
    struct arr_dim *dimension;
    enum VAL_TYPE result_type;
};

enum bc_action { BC_FAILED, BC_FINISHED, BC_END, BC_SUSPEND, BC_CHAIN };

struct bc_vm {
    struct bc_unit main, *unit;
    struct sym_env *root;
    unsigned long cursor;
    struct comal_line *paused_line;
    struct sym_env *paused_env;
    int paused_traps;
    unsigned long pc;
    struct bc_stack stack;
    struct bc_for_state *main_loops;
    struct bc_frame *frames;
    unsigned long depth, frame_cap, call_depth, inspect_depth;
    struct bc_rt_trap_scope *traps;
    unsigned long nr_traps, trap_cap;
};

PRIVATE void *bc_grow_stack(void *data, unsigned long *cap, size_t item_size) {
    unsigned long n = *cap ? *cap * 2 : 16;
    void *p;

    if (n < *cap || n > (size_t) -1 / item_size)
        run_error(COMPILE_ERR, "VM stack capacity exceeded");
    p = realloc(data, n * item_size);
    if (!p)
        run_error(COMPILE_ERR, "Out of memory growing VM stack");
    *cap = n;
    return p;
}

PRIVATE void bc_rt_trap_disarm(struct bc_rt_trap_scope *scope) {
    if (scope->active) {
        scope->active = 0;
        curenv->nrtraps--;
    }
}

PRIVATE void bc_trim_traps(struct bc_vm *vm, unsigned long depth) {
    while (vm->nr_traps > depth)
        bc_rt_trap_disarm(&vm->traps[--vm->nr_traps]);
}

PRIVATE void bc_trim_values(struct bc_stack *st, unsigned long depth) {
    while (st->size > depth)
        bc_value_free(&st->data[--st->size]);
}

PRIVATE unsigned long bc_frame_base(struct bc_vm *vm) {
    return vm->depth ? vm->frames[vm->depth - 1].stack_base : 0;
}

PRIVATE void bc_keep_operands(struct bc_vm *vm, unsigned long top) {
    unsigned long i;
    for (i = bc_frame_base(vm); i < top; i++)
        bc_keep_value(&vm->stack.data[i]);
}

PRIVATE struct bc_for_state *bc_new_loops(struct bc_routine *r) {
    struct bc_for_state *loops = r->nr_loops ? calloc(r->nr_loops, sizeof(*loops)) : NULL;
    if (r->nr_loops && !loops)
        run_error(COMPILE_ERR, "Out of memory allocating FOR state");
    return loops;
}

PRIVATE struct bc_for_state *bc_loop(struct bc_vm *vm, unsigned long slot) {
    struct bc_frame *frame = vm->depth ? &vm->frames[vm->depth - 1] : NULL;
    struct bc_routine *r = frame ? frame->routine : &vm->main.routines.items[0];
    if (!r || slot >= r->nr_loops)
        run_error(COMPILE_ERR, "Bytecode FOR slot out of range");
    return (frame ? frame->loops : vm->main_loops) + slot;
}

/* One test or back edge per dispatch. Even an empty body returns to the
 * dispatch loop for interrupt polling. The final increment stays visible. */
PRIVATE int bc_for_done(struct bc_for_state *loop, int advance) {
    if (loop->type == V_INT) {
        long *counter = loop->counter;
        long step = loop->step.i;
        if (advance) {
            if (step > 0 ? *counter > LONG_MAX - step : *counter < LONG_MIN - step)
                run_error(F2INT1_ERR, "Floating point value too large to convert to integer");
            *counter += step;
        }
        return step > 0 ? *counter > loop->limit.i : *counter < loop->limit.i;
    } else {
        double *counter = loop->counter;
        double step = loop->step.f;
        if (advance)
            *counter += step;
        return step > 0 ? *counter > loop->limit.f : *counter < loop->limit.f;
    }
}

/* Pending calls, array subscripts and delayed expressions are continuations
 * on the same stack. No pointer into frames survives a stack growth. */
PRIVATE struct bc_frame *bc_push_frame(struct bc_vm *vm, enum bc_frame_kind kind) {
    struct bc_frame *frame;

    bc_keep_operands(vm, vm->stack.size);
    if (vm->depth == vm->frame_cap)
        vm->frames = bc_grow_stack(vm->frames, &vm->frame_cap, sizeof(*frame));
    frame = &vm->frames[vm->depth++];
    memset(frame, 0, sizeof(*frame));
    frame->kind = kind;
    frame->stack_base = vm->stack.size;
    frame->trap_base = vm->nr_traps;
    frame->caller_unit = vm->unit;
    frame->caller = curenv->curline;
    frame->caller_env = curenv->curenv;
    return frame;
}

PRIVATE void bc_leave_frame(struct bc_vm *vm) {
    struct bc_frame *frame = &vm->frames[--vm->depth];

    bc_trim_traps(vm, frame->trap_base);
    bc_trim_values(&vm->stack, frame->stack_base);
    vm->unit = frame->caller_unit;
    curenv->curline = frame->caller;
    curenv->curenv = frame->caller_env;
    if (frame->kind == BC_RUNNING)
        vm->call_depth--;
    free(frame->loops);
    if (frame->io) {
        free(frame->io->line);
        free(frame->io);
    }
    if (frame->env && frame->routine->kind != BC_MODULE)
        sym_freeenv(frame->env, 0);
    if (frame->dynamic) {
        bc_free_unit(frame->dynamic);
        free(frame->dynamic);
    }
    vm->pc = frame->return_pc;
}

PRIVATE struct bc_frame *bc_top(struct bc_vm *vm) {
    if (!vm->depth)
        run_error(COMPILE_ERR, "Bytecode frame stack underflow");
    return &vm->frames[vm->depth - 1];
}

/* A declaration alone is insufficient when the enclosing routine recurses.
 * Resolve in the evaluation environment, which can itself be a NAME capture. */
PRIVATE struct bc_routine *bc_handle(struct bc_vm *vm, struct id_rec *id, int kind,
                                      unsigned long target, struct sym_env **parent) {
    struct sym_item *sym = kind == BC_MODULE ? NULL : sym_search(curenv->curenv, id,
                                      kind == BC_PROC ? S_PROCVAR : S_FUNCVAR);
    struct bc_routine *r = NULL;
    struct sym_env *env;
    unsigned long i;

    if (sym) {
        *parent = sym->data.routine.lexical;
        return sym->data.routine.target;
    }
    if (target) {
        if (target >= vm->unit->routines.count)
            run_error(COMPILE_ERR, "Invalid bytecode target");
        r = &vm->unit->routines.items[target];
    } else {
        /* DATA runs in the reader's lexical scope. The same lookup handles
         * calls from a separately compiled segment back to its importer. */
        for (env = curenv->curenv; env && env->compiled; env = env->lexical) {
            struct bc_unit *unit = env->compiled->unit;
            for (i = 1; i < unit->routines.count; i++) {
                struct bc_routine *candidate = &unit->routines.items[i];
                if (candidate->decl.lc.pfrec.fatherproc == env->curproc &&
                    candidate->kind == kind && candidate->decl.lc.pfrec.id == id) {
                    *parent = env;
                    return candidate;
                }
            }
        }
        for (i = 1; i < vm->main.routines.count; i++) {
            struct bc_routine *candidate = &vm->main.routines.items[i];
            if (candidate->kind == kind && candidate->decl.lc.pfrec.id == id &&
                (!candidate->parent || candidate->exported)) {
                r = candidate;
                if (!r->parent)
                    break;
            }
        }
    }
    if (!r)
        return NULL;
    if (r->kind != kind)
        run_error(COMPILE_ERR, "Invalid bytecode routine handle");
    env = vm->root;
    if (r->parent) {
        struct bc_routine *owner = &r->unit->routines.items[r->parent];
        if (owner->kind == BC_MODULE)
            env = owner->decl.lc.pfrec.staticenv;
        else {
            env = curenv->curenv;
            while (env && env->curproc != &owner->decl)
                env = env->lexical;
        }
    }
    if (!env)
        run_error(COMPILE_ERR, "Inactive lexical parent for %s", id->id_name);
    *parent = env;
    return r;
}

PRIVATE long bc_checked_offset(struct arr_dim *dim, long offset, long index) {
    if (!dim)
        run_error(ARRAY_ERR, "Too many indices provided");
    if (index < dim->bottom || index > dim->top)
        run_error(ARRAY_ERR, index < dim->bottom ? "Index below DIMensioned bottom"
                                                 : "Index above DIMensioned top");
    return offset * (dim->top - dim->bottom + 1) + (index - dim->bottom);
}

PRIVATE void bc_bind_storage(struct bc_vm *vm, struct bc_ref ref);

/* After resolving an array, a single literal or scalar subscript needs no
 * continuation. Recognize only a complete, side-effect-free expression.
 * Keep the original instructions for tracing and for calls through the
 * same identifier in another activation. */
PRIVATE int bc_simple_index(struct bc_vm *vm, struct var_item *var,
                            unsigned long pc, unsigned long resume) {
    struct bc_unit *unit = vm->unit;
    struct bc_instr *op = &unit->code[pc], *expr;
    struct bc_ref ref = {var, 0};
    int target = op->opcode == BC_OP_TARGET;
    unsigned long end = target ? 3 : 4;
    long index;

    if (unit->nr_instr - pc <= end ||
        op[end].opcode != (target ? BC_OP_INDEX_END : BC_OP_CALL) ||
        op[end - 1].opcode != BC_OP_ARG_END)
        return 0;
    if (!target && (op[1].opcode != BC_OP_ARG || op[1].op0 != pc + end))
        return 0;
    expr = &op[end - 2];
    if (expr->opcode == BC_OP_PUSH_CONST && expr->op0 < unit->nr_consts &&
        unit->consts[expr->op0].kind == BC_CONST_INT) {
        index = unit->consts[expr->op0].ival;
    } else if (expr->opcode == BC_OP_RESOLVE && expr->flags == BC_FUNC &&
               !expr->op2 && expr->op0 < unit->nr_ids) {
        struct sym_item *item = bc_find_var(unit->ids[expr->op0].id);
        struct var_item *sub;
        if (!item)
            return 0;  /* NAME or zero-argument function */
        sub = item->data.var;
        if (sub->type != V_INT || sub->array)
            return 0;
        index = *(long *)var_data(sub);
    } else
        return 0;

    ref.offset = bc_checked_offset(var->array->dimroot, 0, index);
    if (resume) {
        bc_bind_storage(vm, ref);
        vm->pc = resume;
    } else {
        bc_stack_push(&vm->stack, target ? bc_reference(ref) : bc_read_storage(ref));
        vm->pc = pc + end + 1;
    }
    return 1;
}

PRIVATE void bc_begin_index(struct bc_vm *vm, struct var_item *var, unsigned long argc,
                            unsigned long resume) {
    struct bc_frame *frame;
    /* A REF actual starts at the RESOLVE just after the enclosing ARG. */
    unsigned long pc = vm->pc + (resume != 0);

    if (!var->array)
        run_error(ARRAY_ERR, "Unexpected array indices");
    if (argc != (unsigned long) var->array->nrdims)
        run_error(ARRAY_ERR, argc > (unsigned long) var->array->nrdims
                  ? "Too many indices provided" : "Too few indices provided");
    if (argc == 1 && !curenv->trace && bc_simple_index(vm, var, pc, resume))
        return;
#ifdef BC_PROFILE
    bytecode_profile.indexes++;
#endif
    frame = bc_push_frame(vm, BC_INDEX);
    frame->location.var = var;
    frame->dimension = var->array->dimroot;
    frame->return_pc = resume;
    vm->pc = pc + 1;
}

/* Reads, REF arguments and assignment targets accumulate the same checked
 * offset. No per-access allocation has to survive a trapped run_error. */
PRIVATE struct bc_ref bc_finish_index(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_ref ref = frame->location;

    if (frame->kind != BC_INDEX || vm->stack.size != frame->stack_base)
        run_error(COMPILE_ERR, "Unbalanced bytecode index");
    if (frame->dimension)
        run_error(ARRAY_ERR, "Too few indices provided");
    if (!frame->return_pc)
        frame->return_pc = vm->pc + 1;
    bc_leave_frame(vm);
    return ref;
}

PRIVATE void bc_call(struct bc_vm *vm);

PRIVATE void bc_begin_binding(struct bc_vm *vm, struct bc_frame *frame) {
    struct bc_routine *r = frame->routine;
    vm->unit = frame->caller_unit;
    vm->pc = frame->return_pc;
    frame->env = sym_newenv(r->closed || r->kind == BC_MODULE, curenv->curenv,
                            NULL, &r->decl, r->decl.lc.pfrec.id->id_name);
    frame->env->lexical = frame->parent;
    frame->env->compiled = r;
    if (r->kind == BC_MODULE)
        r->decl.lc.pfrec.staticenv = frame->env;
    if (frame->argc)
        vm->pc++;
    else
        bc_call(vm);
}

PRIVATE void bc_link(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_routine *r = frame->routine;
    struct bc_buf image;
    struct bc_value *filename;
    struct bc_unit *unit;

    if (frame->kind != BC_BINDING || !r->link || vm->stack.size != frame->stack_base + 1)
        run_error(COMPILE_ERR, "Invalid LINK");
    filename = &vm->stack.data[frame->stack_base];
    if (filename->type != V_STRING)
        run_error(TYPE_ERR, "External filename must be a string");
    image = bc_compile_segment(&vm->main, r, filename->v.s->s);
    bc_trim_values(&vm->stack, frame->stack_base);
    unit = frame->dynamic = calloc(1, sizeof(*unit));
    if (!unit)
        run_error(COMPILE_ERR, "Out of memory loading external segment");
    bc_decode_unit(unit, image.data, image.size);
    bc_buf_free(&image);
    if (unit->routines.count < 2 || unit->routines.items[1].link)
        run_error(EXT_ERR, "External segment has no routine body");
    if (r->link == BC_STATIC_LINK) {
        r->cached = unit;
        frame->dynamic = NULL;
    }
    frame->routine = &unit->routines.items[1];
    if (bytecode_stats)
        bytecode_stats->links++;
    bc_begin_binding(vm, frame);
}

/* With no actuals, RESOLVE completes a load or invokes a routine directly.
 * Otherwise it prepares a binding or index frame for ARG ... CALL. */
PRIVATE void bc_resolve(struct bc_vm *vm, struct bc_instr op) {
    struct id_rec *id;
    struct sym_item *sym;
    struct sym_env *parent;
    struct bc_routine *r;
    struct bc_frame *frame;
    int kind = op.flags & ~BC_WHOLE_ARRAY;

    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid bytecode identifier");
    id = vm->unit->ids[op.op0].id;
    if (kind == BC_FUNC) {
        sym = bc_find_var(id);
        if (sym) {
            struct var_item *var = sym->data.var;
            struct bc_value value = {0};
            if (op.op2) {
                bc_begin_index(vm, var, op.op2, 0);
                return;
            }
            if (op.flags & BC_WHOLE_ARRAY) {
                if (!var->array)
                    run_error(ARRAY_ERR, "%s is not an array", id->id_name);
                value.type = V_ARRAY;
                value.v.a = var;
            } else {
                if (var->array)
                    run_error(ARRAY_ERR, var->type == V_STRING
                              ? "Missing string array indices on %s"
                              : "Missing array indices for %s", id->id_name);
                value = bc_read_storage(bc_variable(var));
            }
            bc_stack_push(&vm->stack, value);
            vm->pc++;
            return;
        }

        sym = sym_search(curenv->curenv, id, S_NAME);
        if (sym) {
            struct name_rec *name = sym->data.name;
            if (op.op2 || (op.flags & BC_WHOLE_ARRAY))
                run_error(NAME_ERR, "NAMEs can't take parameters or dimensions");
            if (!name->unit || name->entry_pc >= name->unit->nr_instr)
                run_error(COMPILE_ERR, "Invalid NAME entry");
            frame = bc_push_frame(vm, BC_FRAGMENT);
            frame->result_type = id->type;
            frame->return_pc = vm->pc + 1;
            curenv->curenv = name->env;
            vm->unit = name->unit;
            vm->pc = name->entry_pc;
            if (bytecode_stats)
                bytecode_stats->name_reads++;
            return;
        }
    }

    r = bc_handle(vm, id, kind, op.op1, &parent);
    if (!r)
        run_error(UNFUNC_ERR, "Unknown identifier %s", id->id_name);
    frame = bc_push_frame(vm, BC_BINDING);
    frame->routine = r;
    frame->parent = parent;
    frame->argc = op.op2;
    frame->return_pc = vm->pc;
    if (bytecode_stats && !op.op1 &&
        sym_search(curenv->curenv, id, kind == BC_PROC ? S_PROCVAR : S_FUNCVAR))
        bytecode_stats->indirect_calls++;
    if (r->link) {
        if (!r->cached) {
            vm->unit = r->unit;
            vm->pc = r->start;
            return;
        }
        frame->routine = &r->cached->routines.items[1];
    }
    bc_begin_binding(vm, frame);
}

PRIVATE struct bc_param *bc_next_param(struct bc_vm *vm, struct bc_frame *frame) {
    if (frame->kind != BC_BINDING)
        run_error(COMPILE_ERR, "ARG outside a pending call");
    if (frame->bound >= frame->routine->param_count)
        run_error(PARM_ERR, "Too much parameters provided");
    return &frame->routine->unit->routines.params[frame->routine->first_param + frame->bound];
}

PRIVATE struct sym_item *bc_bind(struct bc_frame *frame, struct id_rec *id,
                                 enum SYM_TYPE type, void *value) {
    struct sym_item *item = sym_enter(frame->env, id, type, value);
    if (!item)
        run_error(PARM_ERR, "Duplicate parameter %s", id->id_name);
    frame->bound++;
    return item;
}

PRIVATE void bc_bind_storage(struct bc_vm *vm, struct bc_ref ref) {
    struct var_item *var = ref.var;
    int whole = ref.offset < 0;
    struct bc_frame *frame = bc_top(vm);
    struct bc_param *param = bc_next_param(vm, frame);
    struct id_rec *id = frame->routine->unit->ids[param->id].id;
    struct var_item *bound;

    if (param->mode == BC_REF) {
        if (id->type != var->type)
            run_error(PARM_ERR, "REF parameter %s wrong type", id->id_name);
        if (param->array != whole)
            run_error(PARM_ERR, "REF parameter %s should %sbe an array",
                      id->id_name, whole ? "not " : "");
        bound = var_refvar(var, whole ? V_ARRAY : var->type, var->strlen, bc_ref_data(ref));
    } else {
        if (!whole)
            run_error(PARM_ERR, "Parameter %s should be an array()", id->id_name);
        if (id->type != var->type)
            run_error(PARM_ERR, "Type difference in value pass of array");
        bound = var_copy_array(var);
    }
    bc_bind(frame, id, S_VAR, bound);
}

PRIVATE void bc_bind_handle(struct bc_vm *vm, struct bc_frame *frame,
                            struct bc_param *param, struct bc_instr arg,
                            struct bc_instr actual) {
    int proc = param->mode == BC_PROC_PARAM;
    struct id_rec *id = frame->routine->unit->ids[param->id].id;
    struct id_rec *source;
    struct sym_env *parent;
    struct bc_routine *target;
    struct sym_item *item;

    if (!(arg.flags & BC_ARG_LVALUE) || actual.opcode != BC_OP_RESOLVE
        || (actual.flags & BC_WHOLE_ARRAY))
        run_error(ID_ERR, "Expression is not an identifier");
    if (arg.flags & BC_ARG_SLICE)
        run_error(ID_ERR, "Expression should be an identifier only (no substring spec.)");
    if (actual.op2)
        run_error(ID_ERR, "Expression should be an identifier only (no parm's or dim's)");
    source = vm->unit->ids[actual.op0].id;
    target = bc_handle(vm, source, proc ? BC_PROC : BC_FUNC,
                       proc ? arg.op1 : actual.op1, &parent);
    if (!target)
        run_error(PARM_ERR, "%s %s not found", proc ? "PROC" : "FUNC", source->id_name);
    if (source->type != id->type)
        run_error(PARM_ERR, "FUNC types differ (%s, %s)", source->id_name, id->id_name);
    item = bc_bind(frame, id, proc ? S_PROCVAR : S_FUNCVAR, &target->decl);
    item->data.routine.target = target;
    item->data.routine.lexical = parent;
}

PRIVATE void bc_argument(struct bc_vm *vm, struct bc_instr arg) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_param *param;
    struct id_rec *id;
    struct bc_instr actual;

    if (arg.op0 <= vm->pc + 1 || arg.op0 >= vm->unit->nr_instr
        || vm->unit->code[arg.op0 - 1].opcode != BC_OP_ARG_END)
        run_error(COMPILE_ERR, "Invalid bytecode argument range");
    if (frame->kind == BC_INDEX) {
        vm->pc++;
        return;
    }
    param = bc_next_param(vm, frame);
    id = frame->routine->unit->ids[param->id].id;
    actual = vm->unit->code[vm->pc + 1];
    if (actual.opcode == BC_OP_RESOLVE && actual.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid bytecode argument identifier");

    if (param->mode == BC_NAME) {
        struct name_rec *name;
        if ((id->type == V_STRING) != !!(arg.flags & BC_ARG_STRING))
            run_error(PARM_ERR, "NAME expression is of the wrong type");
        name = name_new(curenv->curenv, NULL);
        name->unit = vm->unit;
        name->entry_pc = vm->pc + 1;
        bc_bind(frame, id, S_NAME, name);
    } else if (param->mode == BC_PROC_PARAM || param->mode == BC_FUNC_PARAM)
        bc_bind_handle(vm, frame, param, arg, actual);
    else if (param->mode == BC_REF || param->array) {
        struct sym_item *sym;
        struct var_item *var;
        if (!(arg.flags & BC_ARG_LVALUE) || actual.opcode != BC_OP_RESOLVE)
            run_error(LVAL_ERR, "Expression is not an lvalue");
        sym = bc_find_var(vm->unit->ids[actual.op0].id);
        if (!sym)
            run_error(LVAL_ERR, "Lvalue is not a variable in current environment");
        if (arg.flags & BC_ARG_SLICE)
            run_error(LVAL_ERR, "This string lvalue cannot have a substring specifier");
        var = sym->data.var;
        if (actual.op2) {
            /* Execute just the subscript fragments. CALL will bind the
             * checked element and resume after the entire argument. */
            bc_begin_index(vm, var, actual.op2, arg.op0);
            return;
        }
        bc_bind_storage(vm, bc_variable(var));
    } else {
        vm->pc++;
        return;
    }
    vm->pc = arg.op0;
}

PRIVATE void bc_end_argument(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_value *value;

    if (vm->stack.size != frame->stack_base + 1)
        run_error(COMPILE_ERR, "Unbalanced argument expression");
    value = &vm->stack.data[frame->stack_base];
    if (frame->kind == BC_EVAL) {
        struct bc_value result = bc_stack_pop(&vm->stack);
        bc_leave_frame(vm);
        bc_stack_push(&vm->stack, result);
        return;
    }
    if (frame->kind == BC_FRAGMENT) {
        /* End of a delayed expression. Convert to the NAME's declared type. */
        struct bc_value result;
        if (frame->result_type == V_INT)
            value->v.i = bc_value_to_long(value, 0);
        else if (frame->result_type == V_FLOAT)
            value->v.f = bc_value_to_double(value);
        else if (value->type != V_STRING)
            run_error(TYPE_ERR, "String NAME result expected");
        value->type = frame->result_type;
        result = bc_stack_pop(&vm->stack);
        bc_leave_frame(vm);
        bc_stack_push(&vm->stack, result);
        return;
    }
    if (frame->kind == BC_INDEX) {
        struct arr_dim *dim = frame->dimension;
        frame->location.offset = bc_checked_offset(dim, frame->location.offset,
                                                   bc_value_to_long(value, 1));
        frame->dimension = dim->next;
    } else {
        struct bc_param *param = bc_next_param(vm, frame);
        struct id_rec *id = frame->routine->unit->ids[param->id].id;
        struct var_item *var = var_newvar(id->type, NULL, LONG_MAX);
        bc_bind(frame, id, S_VAR, var);
        val_copy(&var->data, value->type == V_STRING ? (void *) value->v.s : &value->v,
                 id->type, value->type);
    }
    bc_trim_values(&vm->stack, frame->stack_base);
    vm->pc++;
}

PRIVATE void bc_call(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);

    if (vm->stack.size != frame->stack_base)
        run_error(COMPILE_ERR, "Unbalanced bytecode call");
    if (frame->kind == BC_INDEX) {
        int bind = frame->return_pc != 0;
        struct bc_ref ref = bc_finish_index(vm);
        if (bind)
            bc_bind_storage(vm, ref);
        else
            bc_stack_push(&vm->stack, bc_read_storage(ref));
        return;
    }

    if (frame->kind != BC_BINDING)
        run_error(COMPILE_ERR, "CALL without RESOLVE");
    if (frame->bound != frame->routine->param_count)
        run_error(PARM_ERR, "Too few parameters provided");
    frame->loops = bc_new_loops(frame->routine);
    frame->kind = BC_RUNNING;
    frame->return_pc = vm->pc + 1;
    curenv->curenv = frame->env;
    vm->unit = frame->routine->unit;
    vm->pc = frame->routine->start;
    vm->call_depth++;
    if (bytecode_stats) {
        bytecode_stats->calls++;
        if (vm->call_depth > bytecode_stats->peak_frames)
            bytecode_stats->peak_frames = vm->call_depth;
    }
}

PRIVATE void bc_return(struct bc_vm *vm, struct bc_rt_id *ids, int has_value) {
    struct bc_frame *frame;
    struct bc_value result;

    frame = bc_top(vm);
    if (frame->kind != BC_RUNNING)
        run_error(COMPILE_ERR, "Bytecode return outside a routine");
    if (frame->routine->kind == BC_FUNC && !has_value)
        run_error(NORETURN_ERR, "Should have RETURNed by now");
    if ((has_value && frame->routine->kind != BC_FUNC)
        || vm->stack.size != frame->stack_base + has_value)
        run_error(COMPILE_ERR, "Unbalanced bytecode return");

    if (has_value) {
        enum VAL_TYPE type = ids[frame->routine->id].id->type;
        struct bc_value *v = &vm->stack.data[frame->stack_base];

        if (type == V_INT)
            v->v.i = bc_value_to_long(v, 1);
        else if (type == V_FLOAT)
            v->v.f = bc_value_to_double(v);
        else if (v->type != V_STRING)
            run_error(TYPE_ERR, "String function result expected");
        v->type = type;
        bc_keep_value(v);
        result = bc_stack_pop(&vm->stack);
    }
    bc_leave_frame(vm);
    if (has_value)
        bc_stack_push(&vm->stack, result);
    if (bytecode_stats)
        bytecode_stats->returns++;
}

PRIVATE int bc_handle_error(struct bc_vm *vm) {
    struct bc_rt_trap_scope *scope;

    /* An error in a handler propagates to the next armed trap. */
    unsigned long floor = vm->inspect_depth ? vm->frames[vm->inspect_depth - 1].trap_base : 0;
    while (vm->nr_traps > floor && !vm->traps[vm->nr_traps - 1].active)
        vm->nr_traps--;
    if (vm->nr_traps == floor)
        return 0;
    scope = &vm->traps[vm->nr_traps - 1];
    bc_rt_trap_disarm(scope);
    while (vm->depth > scope->frame_depth)
        bc_leave_frame(vm);
    bc_trim_values(&vm->stack, scope->stack_depth);
    curenv->curenv = scope->env;
    curenv->errline = NULL;
    curenv->error = 0;
    mem_free(curenv->errmsg);
    curenv->errmsg = NULL;
    vm->pc = scope->handler_pc == BC_NONE_IDX ? scope->end_pc : scope->handler_pc;
    return 1;
}

PRIVATE int bc_escape_pending(void) {
    if (bytecode_stats && bytecode_stats->poll_escape)
        return bytecode_stats->poll_escape();
    return sys_escape();
}

PRIVATE enum bc_action bc_suspend(struct bc_vm *vm) {
    if (vm->inspect_depth)
        run_error(CMD_ERR, "Cannot suspend a direct command during inspection");
    /* Direct commands can replace a string that a partial expression read. */
    bc_keep_operands(vm, vm->stack.size);
    vm->paused_line = curenv->curline;
    vm->paused_env = curenv->curenv;
    vm->paused_traps = curenv->nrtraps;
    curenv->nrtraps = 0;
    return BC_SUSPEND;
}

PRIVATE struct bc_value *bc_operand(struct bc_stack *st, unsigned long offset) {
    if (offset >= st->size)
        run_error(COMPILE_ERR, "Missing bytecode operand");
    return &st->data[st->size - offset - 1];
}

PRIVATE char *bc_path(struct bc_stack *st, unsigned long offset) {
    struct bc_value *v = bc_operand(st, offset);
    if (v->type != V_STRING)
        run_error(TYPE_ERR, "String expected");
    return v->v.s->s;
}

/* Leaf services use the same numeric cells and strings as direct commands. */
PRIVATE struct bc_value bc_take_result(void *ptr, enum VAL_TYPE type) {
    struct bc_value v = {0};
    v.type = type;
    if (type == V_STRING) {
        v.owns_string = 1;
        v.v.s = ptr;
    } else {
        if (type == V_INT)
            v.v.i = *(long *)ptr;
        else
            v.v.f = *(double *)ptr;
        cell_free(ptr);
    }
    return v;
}

PRIVATE void bc_sys_statement(struct bc_vm *vm, struct bc_instr op) {
    char *cmd, *setting;
    struct bc_stack *st = &vm->stack;
    struct bc_value *v;
    if (op.op0 >= vm->unit->nr_ids || (op.op2 != BC_NONE_IDX && op.op2 >= vm->unit->nr_ids))
        run_error(COMPILE_ERR, "Invalid SYS identifier");
    cmd = vm->unit->ids[op.op0].id->id_name;
    setting = op.op2 == BC_NONE_IDX ? NULL : vm->unit->ids[op.op2].id->id_name;
    if (ext_flag(cmd, setting))
        return;
    if (ext_string_command(cmd) || !strcmp(cmd, "env_changed")) {
        if (op.op1 != 1)
            run_error(SYS_ERR, op.op1 ? "Too many parameters" : "Too few parameters");
        v = bc_operand(st, 0);
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Parameter should be a string");
        ext_set_string(cmd, v->v.s);
        bc_trim_values(st, st->size - 1);
    } else if (!strcmp(cmd, "memdump")) {
        if (op.op1 != 1)
            run_error(SYS_ERR, op.op1 ? "Too many  parameters for SYS memdump"
                                      : "Too few parameters for SYS memdump");
        v = bc_operand(st, 0);
        if (v->type != V_INT)
            run_error(TYPE_ERR, "Integer expected");
        mem_debug((int)v->v.i);
        bc_trim_values(st, st->size - 1);
    } else if (!strcmp(cmd, "listvars")) {
        if (op.op1)
            run_error(SYS_ERR, "No parameters allowed for SYS listvars");
        sym_list(curenv->curenv, 1);
    } else if (!strcmp(cmd, "obfuscate")) {
        if (op.op1)
            run_error(SYS_ERR, "No parameters allowed for SYS obfuscate");
        prog_obfuscate();
    } else
        run_error(SYS_ERR, "Unknown SYS statement command");
}

PRIVATE struct bc_io *bc_io_begin(struct bc_vm *vm) {
    struct bc_frame *frame = bc_push_frame(vm, BC_IO);
    frame->io = calloc(1, sizeof(*frame->io));
    if (!frame->io)
        run_error(COMPILE_ERR, "Out of memory starting I/O");
    return frame->io;
}

PRIVATE struct bc_io *bc_io_top(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    if (frame->kind != BC_IO)
        run_error(COMPILE_ERR, "Missing I/O frame");
    return frame->io;
}

PRIVATE void bc_file_begin(struct bc_vm *vm, struct bc_instr op) {
    struct bc_value number = bc_stack_pop(&vm->stack);
    long n = bc_value_to_long(&number, 1);
    struct file_rec *file = file_lookup(n);
    struct bc_io *io = bc_io_begin(vm);
    io->number = n;
    io->writing = op.flags;
    if (file->mode == randomSYM)
        vm->pc++;
    else {
        if (io->writing && file->read_only)
            run_error(WRITE_ERR, "File open for READ (only)");
        vm->pc = op.op0;
    }
}

PRIVATE void bc_file_write(struct bc_io *io, struct bc_value *value) {
    void *data = &value->v;
    if (value->type == V_STRING)
        data = value->v.s;
    else if (value->type == V_ARRAY)
        data = value->v.a;
    file_write_value(file_lookup(io->number), data, value->type, &io->bytes);
}

PRIVATE struct bc_value bc_file_value(struct bc_io *io, struct id_rec *id) {
    void *data = NULL;
    enum VAL_TYPE type;
    file_read_value(file_lookup(io->number), id, &data, &type, &io->bytes);
    return bc_take_result(data, type);
}

PRIVATE void bc_file_read(struct bc_vm *vm, struct bc_instr op) {
    struct bc_io *io = bc_io_top(vm);
    struct bc_stack *st = &vm->stack;
    struct bc_ref ref = bc_checked_ref(bc_operand(st, 0));
    struct id_rec *id;
    long n = 1;
    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid READ identifier");
    id = vm->unit->ids[op.op0].id;
    bc_stack_pop(st);
    if (op.flags & BC_FILE_SLICE) {
        if (ref.offset < 0)
            run_error(ARRAY_ERR, "Substring assignment requires a single string");
        /* Leave the same [value, target] pair as an ordinary assignment
           while the bounds execute, even if another READ intervenes. */
        bc_stack_push(st, bc_file_value(io, id));
        bc_stack_push(st, bc_reference(ref));
        return;
    }
    if (ref.offset < 0) {
        n = ref.var->array->nritems;
        ref.offset = 0;
    }
    for (; n; n--, ref.offset++) {
        bc_stack_push(st, bc_file_value(io, id));
        bc_store_storage(ref, bc_operand(st, 0), id);
        bc_trim_values(st, st->size - 1);
    }
}

PRIVATE int bc_input_value(struct bc_vm *vm, struct bc_instr op) {
    struct bc_io *io = bc_io_top(vm);
    struct bc_value v = {0};
    struct id_rec *id;
    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid INPUT identifier");
    id = vm->unit->ids[op.op0].id;
    if (io->line) {
        while (!io->cursor[strspn(io->cursor, " \t")]) {
            if (input_line(io->line, io->prompt)) {
                bc_leave_frame(vm);
                my_printf(MSG_DIALOG, 1, "Please re-INPUT from start");
                return curenv->escallowed;
            }
            io->prompt = "?? ";
            io->cursor = io->line;
        }
        v.type = id->type;
        v.owns_string = v.type == V_STRING;
        input_field(&io->cursor, v.type, op.flags, &v.v);
    } else
        v = bc_file_value(io, id);
    bc_stack_push(&vm->stack, v);
    vm->pc++;
    return 0;
}

PRIVATE enum bc_action bc_exec_seq(struct bc_vm *vm, char *filename) {
    struct bc_instr instr;
    struct bc_stack *st = &vm->stack;
    struct bc_value a;
    struct bc_value b;
    struct bc_value r;
    unsigned long i;
    unsigned long count;
    unsigned long target;
    struct bc_value *tmp;
    struct bc_value print_inline[16];
    int truth;
    struct file_rec *f;
    unsigned int sflags;
    long ltmp;
    long raw_from;
    long raw_to;
    long from;
    long to;
    long nrand;
    long maxrand;
    ssize_t nr_read;
    double dtmp;
    double drand;
    double d1;
    double d2;
    struct bc_rt_trap_scope *trap_scope;
    void *call_result = NULL;
    enum VAL_TYPE call_type = V_ERROR;
    unsigned int escape_poll;

    /* All mutable state that survives a trapped error belongs to the VM. */
    while (setjmp(ERRBUF) != 0) {
        if (!bc_handle_error(vm))
            return BC_FAILED;
    }
    escape_poll = 0;
    while (1) {
        struct bc_unit *unit = vm->unit;
        struct bc_instr *code = unit->code;
        struct bc_rt_id *ids = unit->ids;
        struct bc_rt_const *consts = unit->consts;
        char **strings = unit->strings;
        unsigned long nr_instr = unit->nr_instr, nr_ids = unit->nr_ids;
        unsigned long nr_consts = unit->nr_consts;
        if (escape_poll == 0) {
            escape_poll = 63;

            if (bc_escape_pending() && curenv->escallowed) {
                if (bytecode_stats)
                    bytecode_stats->escapes++;
                puts_line(MSG_DIALOG, curenv->curline);
                my_printf(MSG_DIALOG, 1, "Escape");
                return bc_suspend(vm);  /* resume before this instruction */
            }
        } else
            escape_poll--;

        if (vm->pc >= nr_instr)
            run_error(COMPILE_ERR, "Bytecode pc %lu out of range", vm->pc);

        instr = code[vm->pc];
#ifdef BC_PROFILE
        bytecode_profile.opcode[instr.opcode]++;
#endif

        if (curenv->trace && curenv->running == RUNNING)
            my_printf(MSG_TRACE, 1,
                      "BC %5lu: %-10s op=0x%02x arity=%u flags=0x%04x "
                      "op0=%lu op1=%lu op2=%lu",
                      vm->pc, bc_opcode_name(instr.opcode), instr.opcode,
                      instr.arity, instr.flags, instr.op0, instr.op1,
                      instr.op2);

        switch (instr.opcode) {
            case BC_OP_NOP:
                vm->pc++;
                break;

            case BC_OP_LINE:
                curenv->curline = &unit->source[instr.op2].line;

                vm->pc++;
                break;

            case BC_OP_ENV_CHANGED:
                a = bc_stack_pop(st);
                if (a.type != V_INT)
                    run_error(TYPE_ERR, "Parameter should be an integer");
                curenv->changed = a.v.i;
                vm->pc++;
                break;

            case BC_OP_CHECK_RUN:
                check_run_changes();
                vm->pc++;
                break;

            case BC_OP_RUN:
                a = bc_stack_pop(st);
                if (a.type != V_STRING)
                    run_error(TYPE_ERR, "RUN filename must be a string");
                if (a.v.s->len >= PATH_MAX) {
                    bc_value_free(&a);
                    run_error(RUN_ERR, "RUN filename too long");
                }
                memcpy(filename, a.v.s->s, a.v.s->len + 1);
                bc_value_free(&a);
                return BC_CHAIN;

            case BC_OP_PUSH_CONST:
                r = bc_const_value(consts, nr_consts, strings, instr.op0);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_PUSH_RCONST:
                r = bc_runtime_const_value(instr.op0, vm->cursor >= vm->main.nr_data);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_POP:
                a = bc_stack_pop(st);
                bc_value_free(&a);
                vm->pc++;
                break;

            case BC_OP_DUP:
                if (st->size == 0)
                    run_error(COMPILE_ERR, "Bytecode stack underflow on DUP");

                a = st->data[st->size - 1];
                r = a;

                if (a.type == V_STRING && a.v.s) {
                    r.type = V_STRING;
                    r.v.s = str_dup(RUN_POOL, a.v.s);
                    r.owns_string = 1;
                }

                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_TARGET: {
                struct var_item *var;
                if (instr.op0 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid target identifier");
                var = bc_lookup_var(&ids[instr.op0], instr.op1 == 0);
                if (instr.op1)
                    bc_begin_index(vm, var, instr.op1, 0);
                else {
                    bc_stack_push(st, bc_reference(bc_variable(var)));
                    vm->pc++;
                }
                break;
            }

            case BC_OP_INDEX_END:
                bc_stack_push(st, bc_reference(bc_finish_index(vm)));
                break;

            case BC_OP_STORE:
                if (instr.op0 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid store identifier");
                bc_store_storage(bc_checked_ref(bc_operand(st, 0)), bc_operand(st, 1),
                                 ids[instr.op0].id);
                bc_trim_values(st, st->size - 2);
                vm->pc++;
                break;

            case BC_OP_FOR_VAR: {
                struct bc_ref ref = bc_checked_ref(bc_operand(st, 0));
                struct bc_for_state *loop = bc_loop(vm, instr.op0);
                if (ref.offset < 0)
                    run_error(FOR_ERR, "FOR loop variable may not be an array");
                if (ref.var->type != V_INT && ref.var->type != V_FLOAT)
                    run_error(FOR_ERR, "FOR loop variable must be numeric");
                loop->counter = bc_ref_data(ref);
                loop->type = ref.var->type;
                bc_stack_pop(st);
                vm->pc++;
                break;
            }

            case BC_OP_FOR_STORE:
            case BC_OP_FOR_LIMIT:
            case BC_OP_FOR_STEP: {
                struct bc_for_state *loop = bc_loop(vm, instr.op0);
                struct bc_value *value = bc_operand(st, 0);
                void *dst = instr.opcode == BC_OP_FOR_STORE ? loop->counter :
                            instr.opcode == BC_OP_FOR_LIMIT ? &loop->limit : &loop->step;
                val_copy(dst, &value->v, loop->type, value->type);
                if (instr.opcode == BC_OP_FOR_STEP &&
                    (loop->type == V_INT ? loop->step.i == 0 : loop->step.f == 0))
                    run_error(FOR_ERR, "STEP value must not be 0");
                bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;
            }

            case BC_OP_FOR_TEST:
            case BC_OP_FOR_NEXT: {
                int done, advance = instr.opcode == BC_OP_FOR_NEXT;
                if (instr.op0 >= nr_instr)
                    run_error(COMPILE_ERR, "Invalid FOR branch target");
                done = bc_for_done(bc_loop(vm, instr.op1), advance);
                if (advance ? !done : done)
                    vm->pc = instr.op0;
                else
                    vm->pc++;
                break;
            }

            case BC_OP_DIM:
                b = bc_stack_pop(st);
                ltmp = bc_value_to_long(&b, 1);
                bc_value_free(&b);
                bc_exec_dim(ids, nr_ids, instr.op0, instr.op1, instr.op2,
                            ltmp, st);
                vm->pc++;
                break;

            case BC_OP_NEG:
            case BC_OP_NOT:
                a = bc_stack_pop(st);
                r = bc_value_unary(instr.opcode, &a);
                bc_value_free(&a);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_UNARY_FUNC:
                if (instr.op0 == _CHR && instr.op1) {
                    a = bc_stack_pop(st);
                    ltmp = bc_value_to_long(&a, 1);
                    bc_value_free(&a);

                    if (ltmp <= 0 || ltmp > 255)
                        run_error(CHR_ERR, "Illegal value for CHR$ (0<x<=255)");

                    r.type = V_STRING;
                    r.owns_string = 0;
                    r.v.s = bc_char_cache_get((unsigned char) ltmp);
                } else if (instr.op1) {
                    a = bc_stack_pop(st);
                    r = bc_value_unary_func(instr.op0, 1, &a);
                    bc_value_free(&a);
                } else
                    r = bc_value_unary_func(instr.op0, 0, NULL);

                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_ADD:
            case BC_OP_SUB:
            case BC_OP_MUL:
            case BC_OP_DIV:
            case BC_OP_MOD:
            case BC_OP_IDIV:
            case BC_OP_POW:
            case BC_OP_IN:
            case BC_OP_EQ:
            case BC_OP_NE:
            case BC_OP_LT:
            case BC_OP_LE:
            case BC_OP_GT:
            case BC_OP_GE:
            case BC_OP_AND:
            case BC_OP_OR:
            case BC_OP_EOR:
                b = bc_stack_pop(st);
                a = bc_stack_pop(st);
                r = bc_value_binary(instr.opcode, &a, &b);
                bc_value_free(&a);
                bc_value_free(&b);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_RND:
                sys_rand(&nrand, &maxrand);
                drand = (double) nrand / (double) maxrand;

                if (instr.op0 == 0) {
                    /* RND with no arguments keeps value in [0,1]. */
                }
                else if (instr.op0 == 1) {
                    a = bc_stack_pop(st);
                    drand = floor(drand * (1.0 + bc_value_to_double(&a)));
                    bc_value_free(&a);
                } else if (instr.op0 == 2) {
                    b = bc_stack_pop(st);
                    a = bc_stack_pop(st);
                    d1 = floor(bc_value_to_double(&a));
                    d2 = floor(bc_value_to_double(&b));
                    bc_value_free(&a);
                    bc_value_free(&b);

                    if (d1 == d2)
                        drand = d1;
                    else if (d1 > d2)
                        run_error(RND_ERR, "RND(x,y) argument error (x>=y)");
                    else
                        drand = floor((d2 - d1 + 1.0) * drand + d1);
                } else
                    run_error(COMPILE_ERR, "Corrupt bytecode RND mode");

                r.type = V_FLOAT;
                r.v.f = drand;
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_GETS:
                b = bc_stack_pop(st);
                a = bc_stack_pop(st);

                if (a.type != V_INT)
                    run_error(GETS_ERR, "File number not an integer number");

                if (b.type != V_INT)
                    run_error(GETS_ERR, "Bytes-to-read not an integer number");

                ltmp = a.v.i;
                from = b.v.i;
                bc_value_free(&a);
                bc_value_free(&b);

                f = fsearch(ltmp);

                if (!f)
                    run_error(GETS_ERR, "File not open");

                if (f->mode == randomSYM) {
                    if (from != f->reclen)
                        run_error(GETS_ERR,
                                  "Bytes-to-read not equal to record length");
                } else if (f->mode != readSYM)
                    run_error(GETS_ERR, "File not open for READ");

                r.type = V_STRING;
                r.owns_string = 1;
                r.v.s = str_make3(RUN_POOL, from);
                nr_read = read(f->hfno, r.v.s->s, (size_t) from);

                if (nr_read < 0)
                    run_error(GETS_ERR, "Error reading file");

                r.v.s->len = nr_read;
                r.v.s->s[nr_read] = '\0';
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_CHECK_INT:
                tmp = bc_operand(st, 0);
                tmp->v.i = bc_value_to_long(tmp, 1);
                tmp->type = V_INT;
                vm->pc++;
                break;

            case BC_OP_STORE_SUBSTR:
            case BC_OP_SUBSTR:
                sflags = instr.flags;
                raw_from = raw_to = 0;
                if ((sflags & 2) && !(sflags & 4)) {
                    raw_to = bc_value_to_long(bc_operand(st, 0), 1);
                    bc_trim_values(st, st->size - 1);
                }
                if (sflags & 1) {
                    raw_from = bc_value_to_long(bc_operand(st, 0), 1);
                    bc_trim_values(st, st->size - 1);
                }
                if (instr.opcode == BC_OP_STORE_SUBSTR) {
                    bc_store_substr(bc_checked_ref(bc_operand(st, 0)), sflags,
                                    raw_from, raw_to, bc_operand(st, 1));
                    bc_trim_values(st, st->size - 2);
                } else {
                    struct bc_value *src = bc_operand(st, 0);
                    if (src->type != V_STRING)
                        run_error(TYPE_ERR, "Substring source must be a string");
                    bc_substr_bounds(src->v.s, sflags, raw_from, raw_to, &from, &to);
                    if (to > src->v.s->len)
                        run_error(SUBSTR_ERR, "Substring specifier end > string length");
                    r.type = V_STRING;
                    if (from == to) {
                        r.owns_string = 0;
                        r.v.s = bc_char_cache_get((unsigned char)src->v.s->s[from - 1]);
                    } else {
                        r.owns_string = 1;
                        r.v.s = str_make3(RUN_POOL, to - from + 1);
                        str_partcpy(r.v.s, src->v.s, from, to);
                    }
                    bc_value_free(src);
                    *src = r;
                }
                vm->pc++;
                break;

            case BC_OP_SYS_VALUE:
                if (instr.op0 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid SYS identifier");
                if (instr.flags) {
                    struct string *str;
                    if (ext_string(ids[instr.op0].id->id_name, instr.op1, &str, &call_type) < 0)
                        run_error(SYS_ERR, "Unknown SYS$() command");
                    call_result = str;
                } else
                    sys_number(ids[instr.op0].id->id_name, instr.op1, &call_result, &call_type);
                bc_stack_push(st, bc_take_result(call_result, call_type));
                vm->pc++;
                break;

            case BC_OP_SHORT: {
                extern int short_circuit;
                struct bc_value *lhs = bc_operand(st, 0);
                if ((instr.flags || short_circuit) && bc_value_truth(lhs) == instr.op1) {
                    lhs->type = V_INT;
                    lhs->v.i = instr.op1;
                    vm->pc = instr.op0;
                } else
                    vm->pc++;
                break;
            }

            case BC_OP_JMP:
                target = instr.op0;

                if (target >= nr_instr)
                    run_error(COMPILE_ERR, "Bytecode jump target out of range");

                vm->pc = target;
                break;

            case BC_OP_JMP_T:
            case BC_OP_JMP_F:
                target = instr.op0;

                if (target >= nr_instr)
                    run_error(COMPILE_ERR, "Bytecode jump target out of range");

                a = bc_stack_pop(st);
                truth = bc_value_truth(&a);
                bc_value_free(&a);

                if ((instr.opcode == BC_OP_JMP_T && truth)
                    || (instr.opcode == BC_OP_JMP_F && !truth))
                    vm->pc = target;
                else
                    vm->pc++;

                break;

            case BC_OP_TRAP_ESC:
                if (!curenv->escallowed)
                    (void) bc_escape_pending();  /* discard a masked escape */
                curenv->escallowed = instr.op0 != 0;
                vm->pc++;
                break;

            case BC_OP_TRAP_ENTER:
                if (instr.op1 >= nr_instr || instr.op2 >= nr_instr
                    || (instr.op0 != BC_NONE_IDX && instr.op0 >= nr_instr))
                    run_error(COMPILE_ERR, "Bytecode TRAP target out of range");
                if (vm->nr_traps == vm->trap_cap)
                    vm->traps = bc_grow_stack(vm->traps, &vm->trap_cap, sizeof(*trap_scope));
                trap_scope = &vm->traps[vm->nr_traps++];
                trap_scope->handler_pc = instr.op0;
                trap_scope->end_pc = instr.op1;
                trap_scope->arm_pc = instr.op2;
                trap_scope->frame_depth = vm->depth;
                trap_scope->stack_depth = st->size;
                trap_scope->env = curenv->curenv;
                trap_scope->active = 0;
                vm->pc++;
                break;

            case BC_OP_TRAP_ARM:
            case BC_OP_TRAP_DISARM:
            case BC_OP_TRAP_END:
            case BC_OP_RETRY:
                /* RETRY can occur inside a TRAP nested in this handler. */
                if (instr.opcode == BC_OP_RETRY)
                    while (vm->nr_traps && vm->traps[vm->nr_traps - 1].frame_depth == vm->depth
                           && vm->traps[vm->nr_traps - 1].arm_pc != instr.op0)
                        bc_trim_traps(vm, vm->nr_traps - 1);
                if (!vm->nr_traps || vm->traps[vm->nr_traps - 1].frame_depth != vm->depth)
                    run_error(COMPILE_ERR, "Bytecode trap instruction outside TRAP");
                trap_scope = &vm->traps[vm->nr_traps - 1];
                if (instr.opcode == BC_OP_RETRY) {
                    if (instr.op0 != trap_scope->arm_pc)
                        run_error(COMPILE_ERR, "Invalid RETRY target");
                    vm->pc = trap_scope->arm_pc;
                    break;
                }
                bc_rt_trap_disarm(trap_scope);
                if (instr.opcode == BC_OP_TRAP_ARM) {
                    trap_scope->active = 1;
                    curenv->nrtraps++;
                } else if (instr.opcode == BC_OP_TRAP_END)
                    vm->nr_traps--;
                vm->pc++;
                break;

            case BC_OP_LINK:
                bc_link(vm);
                break;

            case BC_OP_RESOLVE:
                bc_resolve(vm, instr);
                break;

            case BC_OP_ARG:
                bc_argument(vm, instr);
                break;

            case BC_OP_ARG_END:
                bc_end_argument(vm);
                if (vm->inspect_depth && vm->depth < vm->inspect_depth)
                    return BC_FINISHED;
                break;

            case BC_OP_CALL:
                bc_call(vm);
                break;

            case BC_OP_RET:
            case BC_OP_RET_VALUE:
                bc_return(vm, ids, instr.opcode == BC_OP_RET_VALUE);
                break;

            case BC_OP_ASSERT:
                a = bc_stack_pop(st);
                truth = a.type == V_INT && a.v.i != 0;
                bc_value_free(&a);
                if (!truth)
                    run_error(SYS_ERR, "Assertion failed");
                vm->pc++;
                break;

            case BC_OP_IMPORT:
                if (instr.op0 >= nr_ids || (instr.op1 != BC_NONE_IDX && instr.op1 >= nr_ids))
                    run_error(COMPILE_ERR, "Invalid IMPORT identifier");
                import_item(instr.op1 == BC_NONE_IDX ? NULL : ids[instr.op1].id,
                            ids[instr.op0].id, instr.flags);

                vm->pc++;
                break;

            case BC_OP_PRINT:
                count = instr.op0;

                if (count > st->size)
                    run_error(COMPILE_ERR, "Bytecode stack underflow on PRINT");

                if (count <= sizeof(print_inline) / sizeof(print_inline[0]))
                    tmp = print_inline;
                else {
                    tmp = (struct bc_value *) calloc(count ? count : 1,
                                                     sizeof(struct bc_value));

                    if (!tmp)
                        run_error(COMPILE_ERR, "Out of memory while running PRINT");
                }

                for (i = count; i > 0; i--)
                    tmp[i - 1] = bc_stack_pop(st);

                for (i = 0; i < count; i++) {
                    if (tmp[i].type == V_INT) {
                        ltmp = tmp[i].v.i;
                        val_print(MSG_PROGRAM, &ltmp, V_INT);
                    } else if (tmp[i].type == V_FLOAT) {
                        dtmp = tmp[i].v.f;
                        val_print(MSG_PROGRAM, &dtmp, V_FLOAT);
                    } else if (tmp[i].type == V_ARRAY)
                        val_print_array(MSG_PROGRAM, tmp[i].v.a);
                    else
                        val_print(MSG_PROGRAM, tmp[i].v.s, V_STRING);

                    bc_value_free(&tmp[i]);
                }

                if (tmp != print_inline)
                    free(tmp);

                if (instr.op1)
                    my_nl(MSG_PROGRAM);

                vm->pc++;
                break;

            case BC_OP_USING: {
                struct bc_io *io;
                char format[32];
                format_using(bc_path(st, 0), format);
                bc_trim_values(st, st->size - 1);
                io = bc_io_begin(vm);
                strcpy(io->format, format);
                vm->pc++;
                break;
            }
            case BC_OP_FORMAT:
                my_printf(MSG_PROGRAM, 0, bc_io_top(vm)->format, bc_value_to_double(bc_operand(st, 0)));
                bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_SYS_STAT:
                bc_sys_statement(vm, instr);
                vm->pc++;
                break;

            case BC_OP_CHECK_OPEN:
                file_check_open(bc_value_to_long(bc_operand(st, 0), 1));
                vm->pc++;
                break;

            case BC_OP_OPEN: {
                unsigned long extra = instr.op0 == randomSYM;
                long length = extra ? bc_value_to_long(bc_operand(st, 0), 1) : 0;
                file_open_value(bc_path(st, extra + 1), bc_value_to_long(bc_operand(st, extra), 1),
                                instr.op0, length, instr.flags);
                bc_trim_values(st, st->size - 2 - extra);
                vm->pc++;
                break;
            }
            case BC_OP_CLOSE:
                file_close_value(instr.flags, instr.flags ? 0 : bc_value_to_long(bc_operand(st, 0), 1));
                if (!instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_SELECT_IN:
            case BC_OP_SELECT_OUT:
                file_select(instr.opcode == BC_OP_SELECT_OUT, instr.flags ? bc_path(st, 0) : NULL);
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_FILE_BEGIN:
                bc_file_begin(vm, instr);
                break;

            case BC_OP_POSITION: {
                struct bc_io *io = bc_io_top(vm);
                f = file_lookup(io->number);
                file_position(f, instr.flags, instr.flags ? bc_value_to_long(bc_operand(st, 0), 1) : 0);
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                if (io->writing && f->read_only)
                    run_error(WRITE_ERR, "File open for READ (only)");
                vm->pc++;
                break;
            }
            case BC_OP_INPUT_BEGIN: {
                struct bc_io *io = bc_io_begin(vm);
                if (instr.op0 >= unit->nr_strings)
                    run_error(COMPILE_ERR, "Invalid INPUT prompt");
                io->prompt = unit->strings[instr.op0];
                io->line = io->cursor = calloc(MAX_LINELEN, 1);
                if (!io->line)
                    run_error(COMPILE_ERR, "Out of memory for INPUT");
                bc_top(vm)->return_pc = vm->pc;
                vm->pc++;
                break;
            }
            case BC_OP_INPUT:
                if (bc_input_value(vm, instr))
                    return bc_suspend(vm);
                break;

            case BC_OP_IO_END: {
                struct bc_io *io = bc_io_top(vm);
                if (io->cursor && *io->cursor)
                    my_printf(MSG_DIALOG, 1, "Extra input ignored");
                bc_top(vm)->return_pc = vm->pc + 1;
                bc_leave_frame(vm);
                break;
            }
            case BC_OP_DATA_VALUE:
                if (vm->cursor >= vm->main.nr_data)
                    run_error(EOD_ERR, "End of DATA");
                bc_push_frame(vm, BC_EVAL)->return_pc = vm->pc + 1;
                vm->unit = &vm->main;
                vm->pc = vm->main.data[vm->cursor].entry;
                break;

            case BC_OP_DATA_NEXT:
                vm->cursor++;
                vm->pc++;
                break;

            case BC_OP_READ:
                bc_file_read(vm, instr);
                vm->pc++;
                break;

            case BC_OP_WRITE:
                bc_file_write(bc_io_top(vm), bc_operand(st, 0));
                bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_RESTORE:
                vm->cursor = 0;
                while (vm->cursor < vm->main.nr_data && vm->main.data[vm->cursor].line < instr.op0)
                    vm->cursor++;
                vm->pc++;
                break;

            case BC_OP_PAGE:
                sys_page(sel_outfile);
                vm->pc++;
                break;

            case BC_OP_COPY:
                file_copy_value(bc_path(st, 1), bc_path(st, 0));
                bc_trim_values(st, st->size - 2);
                vm->pc++;
                break;

            case BC_OP_CURSOR:
                sys_cursor(sel_outfile, bc_value_to_long(bc_operand(st, 1), 1),
                           bc_value_to_long(bc_operand(st, 0), 1));
                bc_trim_values(st, st->size - 2);
                vm->pc++;
                break;

            case BC_OP_SYS_FILE:
                system_file_value(instr.op0, instr.flags ? bc_path(st, 0) : "");
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_TRACE:
                curenv->trace = instr.op0 ? 1 : 0;
                vm->pc++;
                break;

            case BC_OP_STOP:
                if (bytecode_stats)
                    bytecode_stats->stops++;
                puts_line(MSG_DIALOG, curenv->curline);
                if (instr.op0) {
                    a = bc_stack_pop(st);
                    if (a.type == V_STRING)
                        my_printf(MSG_DIALOG, 1, "%s", a.v.s->s);
                    else if (a.type == V_INT)
                        my_printf(MSG_DIALOG, 1, "%ld", a.v.i);
                    else if (a.type == V_FLOAT)
                        my_printf(MSG_DIALOG, 1, "%g", a.v.f);
                    bc_value_free(&a);
                } else
                    my_printf(MSG_DIALOG, 1, "OpenComal's warp engines answered full stop");
                vm->pc++;
                return bc_suspend(vm);

            case BC_OP_END:
                return BC_END;

            case BC_OP_HALT:
                return BC_FINISHED;

            default:
                run_error(COMPILE_ERR,
                          "Unsupported bytecode opcode 0x%02x at pc %lu",
                          instr.opcode, vm->pc);
        }
    }
}

/* Direct commands at STOP enter a compiled call or a captured NAME.
 * The suspended continuation and its handlers stay below this frame. */
PUBLIC void bytecode_inspect(struct name_rec *name, struct expression *call, int kind,
                             void **out, enum VAL_TYPE *type) {
    struct bc_vm *vm = curenv->vm;
    struct bc_value v;
    struct bc_frame *frame;
    struct bc_unit *unit;
    enum bc_action action;
    char filename[PATH_MAX];
    jmp_buf saved;
    if (!vm || vm->inspect_depth || !vm->paused_env)
        run_error(CMD_ERR, "No suspended execution");
    if (name)
        unit = name->unit;
    else {
        struct bc_buf image = bc_compile_unit(NULL, 0, call, kind);
        unit = calloc(1, sizeof(*unit));
        if (!unit)
            run_error(COMPILE_ERR, "Out of memory compiling direct call");
        bc_decode_unit(unit, image.data, image.size);
        bc_buf_free(&image);
    }
    memcpy(saved, ERRBUF, sizeof(saved));
    frame = bc_push_frame(vm, BC_EVAL);
    frame->return_pc = vm->pc;
    if (!name)
        frame->dynamic = unit;
    vm->inspect_depth = vm->depth;
    vm->unit = unit;
    vm->pc = name ? name->entry_pc : 0;
    if (name)
        curenv->curenv = name->env;
    action = bc_exec_seq(vm, filename);
    memcpy(ERRBUF, saved, sizeof(saved));
    while (vm->depth >= vm->inspect_depth)
        bc_leave_frame(vm);
    vm->inspect_depth = 0;
    if (action == BC_FAILED)
        longjmp(ERRBUF, 666);
    if (action != BC_FINISHED)
        run_error(CMD_ERR, "Control transfer during inspection");
    if (kind == procSYM)
        return;
    v = bc_stack_pop(&vm->stack);
    *type = v.type;
    if (v.type == V_STRING) {
        bc_keep_value(&v);
        *out = v.v.s;
    } else if (v.type == V_INT)
        *out = val_int(v.v.i, NULL, type);
    else
        *out = val_float(v.v.f, NULL, type);
}

PRIVATE void bc_unwind(struct bc_vm *vm) {
    while (vm->depth)
        bc_leave_frame(vm);
    bc_trim_traps(vm, 0);
    bc_trim_values(&vm->stack, 0);
}

PUBLIC void bytecode_cancel(struct comal_env *env) {
    struct bc_vm *vm = env->vm;

    if (!vm)
        return;
    env->vm = NULL;
    if (vm->paused_env)
        env->nrtraps = vm->paused_traps;
    bc_unwind(vm);
    free(vm->stack.data);
    free(vm->frames);
    free(vm->main_loops);
    free(vm->traps);
    bc_free_unit(&vm->main);
    free(vm);
}

PRIVATE void bc_start(void) {
    struct bc_vm *vm;

    if (!curenv->bytecode_data || !curenv->bytecode_size)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    clean_runenv(curenv);
    curenv->running = CMDLOOP;
    curenv->curenv = ROOTENV;
    vm = calloc(1, sizeof(*vm));
    if (!vm)
        run_error(COMPILE_ERR, "Out of memory starting bytecode VM");
    curenv->vm = vm;
    vm->root = curenv->curenv;
    vm->unit = &vm->main;
    bc_decode_unit(vm->unit, curenv->bytecode_data, curenv->bytecode_size);
    vm->main_loops = bc_new_loops(&vm->main.routines.items[0]);
    bc_char_cache_reset();
    curenv->curline = &vm->main.source[0].line;
}

/* A suspended VM belongs to its environment. Neither the dispatch loop nor
 * its setjmp target stays on the C stack while the prompt accepts commands. */
PRIVATE int bc_drive(void) {
    jmp_buf saved_errbuf;

    memcpy(saved_errbuf, ERRBUF, sizeof(ERRBUF));
    while (curenv->vm) {
        struct bc_vm *vm = curenv->vm;
        enum bc_action action;
        char filename[PATH_MAX];

        curenv->running = RUNNING;
        action = bc_exec_seq(vm, filename);
        memcpy(ERRBUF, saved_errbuf, sizeof(ERRBUF));
        if (action == BC_SUSPEND) {
            curenv->running = HALTED;
            return 1;
        }

        if (curenv->error)
            give_run_err(curenv->errline);
        /* Explicit END and RUN unwind all activations. Falling off main
         * must already have balanced all three stacks. */
        if (action == BC_END || action == BC_CHAIN)
            bc_unwind(vm);
        if (bytecode_stats) {
            bytecode_stats->halted = action == BC_FINISHED || action == BC_END;
            bytecode_stats->final_values = vm->stack.size;
            bytecode_stats->final_frames = vm->depth;
            bytecode_stats->final_traps = vm->nr_traps;
            if (action == BC_CHAIN)
                bytecode_stats->chains++;
        }
        finish_runenv(curenv);
        curenv->running = CMDLOOP;
        if (action != BC_CHAIN)
            return action != BC_FAILED;

        /* The copied filename survives destruction of the old RUN_POOL. */
        prog_load(filename);
        prog_structure_scan();
        if (!bc_compile_current(0))
            return 0;
        bc_start();
    }
    return 1;
}

PUBLIC int bytecode_run(void) {
    bc_start();
    return bc_drive();
}

PUBLIC int bytecode_continue(void) {
    struct bc_vm *vm = curenv->vm;

    if (!vm || !vm->paused_env)
        return 0;
    curenv->curline = vm->paused_line;
    curenv->curenv = vm->paused_env;
    curenv->nrtraps = vm->paused_traps;
    vm->paused_env = NULL;
    bc_drive();
    return 1;
}

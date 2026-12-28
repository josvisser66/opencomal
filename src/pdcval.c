/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Routines to manipulate OpenComal internal data values */

#include "pdcglob.h"
#include "pdcstr.h"
#include "pdcmisc.h"
#include "pdcexec.h"
#include "pdcsym.h"
#include "pdcval.h"
#include <math.h>
#include <errno.h>

PUBLIC void val_print_array(int stream, struct var_item *var) {
    long n = var->array->nritems;
    char *data = (char *) var_data(var);
    enum VAL_TYPE type = var->type;
    int size = type_size(type);

    while (n > 0) {
        if (type == V_STRING)
            val_print(stream, *(struct string **) data, V_STRING);
        else
            val_print(stream, data, type);

        my_put(stream, " ", 1);
        data += size;
        n--;
    }
}

PUBLIC void val_print(int stream, void *result, enum VAL_TYPE type) {
    char buf[64];
    char *pptr = buf;
    long len = -1L;

    switch (type) {
        case V_INT:
            sprintf(buf, "%ld", *(long *) result);
            break;

        case V_FLOAT:
            sprintf(buf, "%g", *(double *) result);
            break;

        case V_STRING:
            if (result) {
                pptr = ((struct string *) result)->s;
                len = ((struct string *) result)->len;
            } else
                len = 0;

            break;

        case V_ARRAY:
            val_print_array(stream, (struct var_item *) result);
            len = 0;
            break;

        default:
            fatal("val_print() default action");
    }

    if (len) my_put(stream, pptr, len);
}


PUBLIC void val_copy(void *to, void *from, enum VAL_TYPE ttype, enum VAL_TYPE ftype) {
    if (ttype == V_STRING) {
        struct string *copy;
        if (ftype != V_STRING)
            run_error(VALUE_ERR, "Wrong type (must be string)");
        copy = str_dup(RUN_POOL, from);
        if (*(struct string **) to)
            mem_free(*(struct string **) to);
        *(struct string **) to = copy;
    } else {
        if (ftype != V_INT && ftype != V_FLOAT)
            run_error(VALUE_ERR, ttype == V_INT ? "Wrong type (must be semi-integer numeric)"
                                                 : "Wrong type (must be numeric)");
        val_fill_numbers(to, ttype, 1, val_from_cell(from, ftype));
    }
}

PUBLIC void val_free(void *result, enum VAL_TYPE type) {
    if (type == V_STRING)
        mem_free(result);
    else if (type != V_ARRAY)
        cell_free(result);
}

PUBLIC long val_to_long(struct scalar value, int whole) {
    if (value.type == V_INT)
        return value.i;
    if (value.type == V_FLOAT)
        return d2int(value.f, whole);
    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PUBLIC double val_to_double(struct scalar value) {
    if (value.type == V_INT)
        return (double) value.i;
    if (value.type == V_FLOAT)
        return value.f;
    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PUBLIC struct scalar val_convert(struct scalar value, enum VAL_TYPE target, int whole) {
    if (target == V_INT)
        return (struct scalar){V_INT, .i = val_to_long(value, whole)};
    if (target == V_FLOAT)
        return (struct scalar){V_FLOAT, .f = val_to_double(value)};
    fatal("Invalid numeric conversion");
    return (struct scalar){0};
}

PUBLIC void val_fill_numbers(void *dest, enum VAL_TYPE type, long count, struct scalar value) {
    long i;
    value = val_convert(value, type, 0);
    if (type == V_INT)
        for (i = 0; i < count; i++)
            ((long *) dest)[i] = value.i;
    else
        for (i = 0; i < count; i++)
            ((double *) dest)[i] = value.f;
}

PUBLIC int val_truth(struct scalar value) {
    return value.type == V_INT ? value.i != 0 : val_to_double(value) != 0;
}

/* Compare the integral parts first. Converting the integer to double
 * unconditionally would lose its low bits above 2^53. NaN is handled by
 * the caller before any conversion to long. */
PRIVATE int cmp_int_float(long i, double f) {
    long whole;
    if (f < (double) LONG_MIN)
        return 1;
    if (f >= -(double) LONG_MIN)
        return -1;
    whole = (long) f;
    if (i != whole)
        return i > whole ? 1 : -1;
    return ((double) i > f) - ((double) i < f);
}

PUBLIC int val_compare(int op, struct scalar a, struct scalar b) {
    int cmp;
    if (a.type == V_STRING || b.type == V_STRING) {
        if (a.type != b.type)
            run_error(TYPE_ERR, "String type mismatch in comparison");
        cmp = str_cmp(a.s, b.s);
    } else if (a.type == V_INT && b.type == V_INT)
        cmp = (a.i > b.i) - (a.i < b.i);
    else if ((a.type == V_FLOAT && isnan(a.f)) || (b.type == V_FLOAT && isnan(b.f)))
        return op == neqSYM;
    else if (a.type == V_INT)
        cmp = cmp_int_float(a.i, b.f);
    else if (b.type == V_INT)
        cmp = -cmp_int_float(b.i, a.f);
    else
        cmp = (a.f > b.f) - (a.f < b.f);

    switch (op) {
        case eqlSYM: return cmp == 0;
        case neqSYM: return cmp != 0;
        case lssSYM: return cmp < 0;
        case gtrSYM: return cmp > 0;
        case leqSYM: return cmp <= 0;
        case geqSYM: return cmp >= 0;
        default: fatal("Invalid comparison operator");
    }
    return 0;
}

/* Keep exact integer results when possible. Falling through to the
 * floating operation handles overflow and non-integral quotients. */
PRIVATE int integer_result(int op, long a, long b, long *out) {
    switch (op) {
        case plusSYM: return !__builtin_add_overflow(a, b, out);
        case minusSYM: return !__builtin_sub_overflow(a, b, out);
        case timesSYM: return !__builtin_mul_overflow(a, b, out);
        case divideSYM:
        case divSYM:
        case modSYM:
            if (!b)
                run_error(DIV0_ERR, op == divideSYM ? "Divide by Zero (0)" : "Division by Zero (0)");
            /* Both / and % are undefined for LONG_MIN and -1. */
            if (op == modSYM) {
                *out = b == -1 ? 0 : a % b;
                return 1;
            }
            if ((a == LONG_MIN && b == -1) || (op == divideSYM && a % b))
                return 0;
            *out = a / b;
            return 1;
        default:
            return 0;
    }
}

PRIVATE double real_result(int op, double a, double b) {
    if ((op == divideSYM || op == divSYM || op == modSYM) && b == 0)
        run_error(DIV0_ERR, "Division by Zero (0)");

    switch (op) {
        case plusSYM: return a + b;
        case minusSYM: return a - b;
        case timesSYM: return a * b;
        case divideSYM: return a / b;
        case divSYM: return floor(a / b);
        case modSYM: return fmod(a, b);
        case powerSYM: return pow(a, b);
        default: fatal("Invalid arithmetic operator");
    }
    return 0;
}

PUBLIC struct scalar val_binary(int op, struct scalar a, struct scalar b) {
    long integer;
    switch (op) {
        case eqlSYM: case neqSYM: case lssSYM: case gtrSYM: case leqSYM: case geqSYM:
            return (struct scalar){V_INT, .i = val_compare(op, a, b)};
        case andSYM: case orSYM: case eorSYM: {
            int left = val_truth(a), right = val_truth(b);
            int result = op == andSYM ? left && right : op == orSYM ? left || right : left != right;
            return (struct scalar){V_INT, .i = result};
        }
        case inSYM:
            if (a.type != V_STRING || b.type != V_STRING)
                run_error(TYPE_ERR, "String operands expected");
            return (struct scalar){V_INT, .i = str_search(a.s, b.s)};
        case plusSYM:
            if (a.type == V_STRING && b.type == V_STRING)
                return (struct scalar){V_STRING, .s = str_concat(a.s, b.s)};
            break;
        case timesSYM:
            if (a.type == V_STRING)
                return (struct scalar){V_STRING, .s = str_repeat(a.s, val_to_long(b, 0))};
            break;
        case getSYM:
            if (a.type != V_INT)
                run_error(GETS_ERR, "File number not an integer number");
            if (b.type != V_INT)
                run_error(GETS_ERR, "Bytes-to-read not an integer number");
            return (struct scalar){V_STRING, .s = file_get_string(a.i, b.i)};
    }

    if (a.type == V_INT && b.type == V_INT && integer_result(op, a.i, b.i, &integer))
        return (struct scalar){V_INT, .i = integer};
    return (struct scalar){V_FLOAT, .f = real_result(op, val_to_double(a), val_to_double(b))};
}

PUBLIC struct scalar val_random(struct scalar low, struct scalar high) {
    long n, max;
    double sample;

    sys_rand(&n, &max);
    sample = (double) n / (double) max;
    if (low.type != V_ERROR) {
        double a = floor(val_to_double(low));
        double b = floor(val_to_double(high));
        if (a > b)
            run_error(RND_ERR, "RND(x,y) argument error (x>=y)");
        sample = a == b ? a : floor((b - a + 1) * sample + a);
    } else if (high.type != V_ERROR)
        sample = floor(sample * (1 + val_to_double(high)));
    return (struct scalar){V_FLOAT, .f = sample};
}

PUBLIC struct scalar val_from_cell(void *ptr, enum VAL_TYPE type) {
    switch (type) {
        case V_INT: return (struct scalar){V_INT, .i = *(long *) ptr};
        case V_FLOAT: return (struct scalar){V_FLOAT, .f = *(double *) ptr};
        case V_STRING: return (struct scalar){V_STRING, .s = ptr};
        default: run_error(TYPE_ERR, "Scalar value expected");
    }
    return (struct scalar){0};
}

PUBLIC void *val_to_cell(struct scalar value, enum VAL_TYPE *type) {
    void *cell;
    *type = value.type;
    switch (*type) {
        case V_INT:
            cell = cell_alloc(INT_CPOOL);
            *(long *) cell = value.i;
            return cell;
        case V_FLOAT:
            cell = cell_alloc(FLOAT_CPOOL);
            *(double *) cell = value.f;
            return cell;
        case V_STRING:
            return value.s;
        default: fatal("Invalid scalar result");
    }
    return NULL;
}

/* Prefer integer results. A decimal point, exponent or integer overflow
 * requires reparsing the original text as a floating-point number. */
PRIVATE struct scalar val_parse(struct string *text) {
    char *s = text->s, *end;
    struct scalar result;

    while (*s == ' ')
        s++;
    if (!*s)
        run_error(VAL_ERR, "Empty string on VAL");

    errno = 0;
    result.type = V_INT;
    result.i = strtol(s, &end, 10);
    if (errno == ERANGE || *end == '.' || *end == 'e' || *end == 'E') {
        result.type = V_FLOAT;
        result.f = strtod(s, &end);
    }
    while (*end == ' ')
        end++;
    if (*end)
        run_error(VAL_ERR, "Invalid additional data");
    return result;
}

/* The host transfers the buffer. Copy it into the run pool. */
PRIVATE struct scalar host_text(char *buffer) {
    if (!buffer)
        run_error(MEM_ERR, "Cannot allocate system string");
    return (struct scalar){V_STRING, .s = str_make(RUN_POOL, buffer, 1)};
}

PUBLIC struct scalar val_constant(int op, int eod) {
    switch (op) {
        case _TRUE: return (struct scalar){V_INT, .i = 1};
        case _FALSE: return (struct scalar){V_INT, .i = 0};
        case _PI: return (struct scalar){V_FLOAT, .f = SYS_PI};
        case _EOD: return (struct scalar){V_INT, .i = eod};
        case _ERR: return (struct scalar){V_INT, .i = curenv->lasterr};
        case _ERRLINE: return (struct scalar){V_INT, .i = curenv->lasterrline};
        case _ERRTEXT:
            return (struct scalar){V_STRING, .s = str_make(RUN_POOL, curenv->lasterrmsg, 0)};
        case _DIR: return host_text(sys_dir_string());
        case _UNIT: return host_text(sys_unit_string());
        case _KEY: return host_text(sys_key(0));
        default: fatal("Invalid constant");
    }
    return (struct scalar){0};
}

/* The VM can borrow an immutable cached character after this check. */
PUBLIC unsigned char val_char_code(struct scalar arg) {
    long code = val_to_long(arg, 1);
    if (code <= 0 || code > 255)
        run_error(CHR_ERR, "Illegal value for CHR$ (0<x<=255)");
    return (unsigned char) code;
}

PRIVATE double math_function(int op, double x) {
    switch (op) {
        case _ABS: return fabs(x);
        case _ACS: return acos(x);
        case _ASN: return asin(x);
        case _ATN: return atan(x);
        case _COS: return cos(x);
        case _DEG: return (x * 180) / SYS_PI;
        case _EXP: return exp(x);
        case _FRAC: return my_frac(x);
        case _INT: return x >= 0 ? floor(x) : -floor(fabs(x));
        case _LN: return log(x);
        case _LOG: return log10(x);
        case _RAD: return (x * SYS_PI) / 180;
        case _ROUND:
#ifdef HAS_ROUND
            return round(x);
#else
            return my_round(x);
#endif
        case _SIN: return sin(x);
        case _SQR:
            if (x < 0)
                run_error(VAL_ERR, "Complex numbers not supported");
            return sqrt(x);
        case _TAN: return tan(x);
        default: fatal("Invalid numeric function");
    }
    return 0;
}

PUBLIC struct scalar val_unary(int op, struct scalar arg) {
    char buf[64];
    struct string *s;
    double x;
    long count;

    switch (op) {
        case minusSYM:
            if (arg.type == V_INT && arg.i != LONG_MIN)
                return (struct scalar){V_INT, .i = -arg.i};
            return (struct scalar){V_FLOAT, .f = -val_to_double(arg)};
        case _NOT: return (struct scalar){V_INT, .i = !val_truth(arg)};
        case _SGN:
            x = val_to_double(arg);
            return (struct scalar){V_INT, .i = (x > 0) - (x < 0)};
        case _EOF: return (struct scalar){V_INT, .i = file_eof(val_to_long(arg, 1))};
        case _INKEY: {
            long delay = arg.type == V_ERROR ? -1 : val_to_long(arg, 0);
            struct scalar key = host_text(sys_key(delay));
            if (key.s->len)
                my_put(MSG_DIALOG, key.s->s, key.s->len);
            return key;
        }
        case _VAL:
            if (arg.type != V_STRING)
                run_error(TYPE_ERR, "String expected for VAL");
            return val_parse(arg.s);
        case _ORD:
            if (arg.type != V_STRING)
                run_error(TYPE_ERR, "String expected for ORD");
            return (struct scalar){V_INT, .i = (unsigned char) arg.s->s[0]};
        case _LEN:
            if (arg.type != V_STRING)
                run_error(TYPE_ERR, "String expected for LEN");
            return (struct scalar){V_INT, .i = arg.s->len};
        case _COMAL_LOWER: case _COMAL_UPPER:
            if (arg.type != V_STRING)
                run_error(TYPE_ERR, "String expected for %s", op == _COMAL_LOWER ? "LOWER$" : "UPPER$");
            s = str_dup(RUN_POOL, arg.s);
            if (op == _COMAL_LOWER)
                strlwr(s->s);
            else
                strupr(s->s);
            return (struct scalar){V_STRING, .s = s};
        case _CHR:
            return (struct scalar){V_STRING, .s = str_char(val_char_code(arg))};
        case _SPC:
            count = val_to_long(arg, 1);
            if (count < 0)
                run_error(SPC_ERR, "Illegal parameter for SPC$ (<0)");
            return (struct scalar){V_STRING, .s = str_make2(RUN_POOL, count)};
        case _STR:
            if (arg.type == V_INT)
                snprintf(buf, sizeof(buf), "%ld", arg.i);
            else if (arg.type == V_FLOAT)
                snprintf(buf, sizeof(buf), "%G", arg.f);
            else
                run_error(TYPE_ERR, "Numeric expected for STR$");
            return (struct scalar){V_STRING, .s = str_make(RUN_POOL, buf, 0)};
        default:
            return (struct scalar){V_FLOAT, .f = math_function(op, val_to_double(arg))};
    }
}

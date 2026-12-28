/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal internal data value manipulation header file */

#ifndef PDCVAL_H
#define PDCVAL_H

/* A scalar carries a number or a string pointer. Operations borrow their
 * inputs, return numbers inline and transfer fresh RUN_POOL strings to the
 * caller. On a COMAL error run_error unwinds without taking any inputs. */
struct scalar {
    enum VAL_TYPE type;
    union {
        long i;
        double f;
        struct string *s;
    };
};

/* Borrow a recursive evaluator cell, or transfer a result back to it. */
extern struct scalar val_from_cell(void *ptr, enum VAL_TYPE type);
extern void *val_to_cell(struct scalar value, enum VAL_TYPE *type);

extern void val_print_array(int stream, struct var_item *var);

extern void val_print(int stream, void *result, enum VAL_TYPE type);

extern void val_copy(void *to, void *from, enum VAL_TYPE ttype, enum VAL_TYPE ftype);

extern void val_free(void *result, enum VAL_TYPE type);

/* Whole conversions reject fractional values. Other conversions truncate
 * toward zero. Both reject non-finite and out-of-range floating values. */
extern long val_to_long(struct scalar value, int whole);
extern double val_to_double(struct scalar value);
extern struct scalar val_convert(struct scalar value, enum VAL_TYPE target, int whole);
extern void val_fill_numbers(void *dest, enum VAL_TYPE type, long count, struct scalar value);
extern int val_truth(struct scalar value);

/* A failed fast addition must still take the floating promotion path. */
static inline int val_try_add(long a, long b, long *out) {
    return !__builtin_add_overflow(a, b, out);
}

static inline long val_ord(const char *text) {
    return (unsigned char) text[0];
}

/* The executing engine supplies its DATA cursor status for EOD.
 * Unary calls take one argument except for the optional delay of INKEY$. */
extern struct scalar val_constant(int op, int eod);
extern struct scalar val_unary(int op, struct scalar arg);
extern unsigned char val_char_code(struct scalar arg);
extern int val_compare(int op, struct scalar a, struct scalar b);
extern struct scalar val_binary(int op, struct scalar a, struct scalar b);
/* V_ERROR denotes a missing argument. RND(x) supplies only the upper bound. */
extern struct scalar val_random(struct scalar low, struct scalar high);

#endif

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Routines to calculate the results of expressions */

#include "pdcglob.h"
#include "pdcbyte.h"
#include "pdcerr.h"
#include "pdcmisc.h"
#include "pdcid.h"
#include "pdcexp.h"
#include "pdcexec.h"
#include "pdcsym.h"
#include "pdcstr.h"
#include "pdcval.h"

PRIVATE struct string e_s = {0L, {'\0'}};
PRIVATE struct string *empty_string = &e_s;

PUBLIC int short_circuit = 0;


PUBLIC void *exp_lval(struct expression *exp, enum VAL_TYPE *type,
                      struct var_item **varp, long *strlen) {
    struct id_rec *id;
    struct exp_list *exproot;
    struct sym_item *sym;
    int nr;
    char *err = NULL;
    long index = 0;
    long l;
    struct exp_list *walke;
    struct arr_dim *walkd;
    union var_data HUGE_POINTER
    *vdata;
    void HUGE_POINTER
    *lval = NULL;

    if (exp->optype == T_EXP_IS_NUM || exp->optype == T_EXP_IS_STRING)
        exp = exp->e.exp;

    if (exp->optype != T_ID && exp->optype != T_SID && exp->optype != T_ARRAY && exp->optype != T_SARRAY)
        fatal("Exp_lval() internal error #1");

    id = exp->e.expid.id;
    exproot = exp->e.expid.exproot;
    sym = sym_search(curenv->curenv, id, S_VAR);

    if (!sym)
        return NULL;

    *varp = sym->data.var;
    *type = (*varp)->type;

    if (strlen)
        *strlen = (*varp)->strlen;

    if (!(*varp)->array && exproot)
        err = "Unexpected array indices";
    else if (!exproot) {
        lval = var_data(*varp);

        if ((*varp)->array)
            *type = V_ARRAY;
    } else {
        nr = nr_items((struct my_list *) exproot);

        if (nr > (*varp)->array->nrdims)
            err = "Too many indices provided";
        else if (nr < (*varp)->array->nrdims)
            err = "Too few indices provided";
        else {
            walke = exproot;
            walkd = (*varp)->array->dimroot;

            while (walke && !curenv->error && !err) {
                l = calc_intexp(walke->exp);

                if (l < walkd->bottom)
                    err =
                            "Index below DIMensioned bottom";
                else if (l > walkd->top)
                    err =
                            "Index above DIMensioned top";
                else
                    index =
                            index * (walkd->top -
                                     walkd->bottom + 1) +
                            (l - walkd->bottom);

                walke = walke->next;
                walkd = walkd->next;
            }

            if (err)
                run_error(ARRAY_ERR, err);

            if (comal_debug)
                my_printf(MSG_DEBUG, 1, "Array index=%ld",
                          index);

            vdata = (union var_data *) var_data(*varp);
            lval =
            (char HUGE_POINTER
            *) vdata +
               index * type_size(*type);
        }
    }

    if (err)
        run_error(ARRAY_ERR, err);

    if (comal_debug)
        my_printf(MSG_DEBUG, 1, "Exp_lval returns %p for %s", lval,
                  id->id_name);

    return lval;
}


PRIVATE void exp_const(struct expression *exp, void **result, enum VAL_TYPE *type) {
    *result = val_to_cell(val_constant(exp->op, !curenv->dataeptr), type);
}

/* Copy numbers out of evaluator cells immediately. A string operand stays
 * owned by this evaluator until its last use in the scalar operation. */
PRIVATE struct scalar exp_operand(struct expression *exp) {
    enum VAL_TYPE type;
    void *ptr;
    struct scalar value;

    if (!exp)
        return (struct scalar){0};
    calc_exp(exp, &ptr, &type);
    value = val_from_cell(ptr, type);
    if (type != V_STRING)
        cell_free(ptr);
    return value;
}

PRIVATE void exp_unary(struct expression *exp, void **result, enum VAL_TYPE *type) {
    struct scalar arg, value;
    if (exp->op == lparenSYM || exp->op == plusSYM) {
        calc_exp(exp->e.exp, result, type);
        return;
    }
    arg = exp_operand(exp->e.exp);
    value = val_unary(exp->op, arg);
    if (arg.type == V_STRING)
        mem_free(arg.s);
    *result = val_to_cell(value, type);
}

PRIVATE void exp_binary(struct expression *exp, void **result, enum VAL_TYPE *type) {
    int op = exp->op;
    struct scalar left = exp_operand(exp->e.twoexp.exp1);
    struct scalar right, value;

    /* A skipped operand can contain calls or errors. Only this evaluator
     * decides whether to enter it, after evaluating the left operand. */
    if (op == andSYM || op == andthenSYM || op == orSYM || op == orthenSYM) {
        int is_or = op == orSYM || op == orthenSYM;
        if ((short_circuit || op == andthenSYM || op == orthenSYM)
            && val_truth(left) == is_or) {
            *result = val_to_cell((struct scalar){V_INT, .i = is_or}, type);
            return;
        }
        op = is_or ? orSYM : andSYM;
    }

    right = exp_operand(exp->e.twoexp.exp2);
    value = op == _RND ? val_random(left, right) : val_binary(op, left, right);
    if (left.type == V_STRING)
        mem_free(left.s);
    if (right.type == V_STRING)
        mem_free(right.s);
    *result = val_to_cell(value, type);
}

PRIVATE void exp_intnum(struct expression *exp, long **result,
                        enum VAL_TYPE *type) {
    *result = (long *) cell_alloc(INT_CPOOL);
    **result = exp->e.num;
    *type = V_INT;
}


PRIVATE void exp_float(struct expression *exp, double **result,
                       enum VAL_TYPE *type) {
    *result = (double *) cell_alloc(FLOAT_CPOOL);
    **result = exp->e.fnum.val;
    *type = V_FLOAT;
}


PRIVATE void exp_string(struct expression *exp, struct string **result,
                        enum VAL_TYPE *type) {
    *result = str_dup(RUN_POOL, exp->e.str);
    *type = V_STRING;
}


PRIVATE int exp_name(struct id_rec *id, struct exp_list *exproot,
                     void **result, enum VAL_TYPE *type) {
    struct sym_item *sym = sym_search(curenv->curenv, id, S_NAME);
    struct sym_env *save_env;
    enum VAL_TYPE ntype;

    if (!sym)
        return 0;

    if (exproot)
        run_error(NAME_ERR,
                  "NAMEs can't take parameters or dimensions");

    if (sym->data.name->unit)
        bytecode_inspect(sym->data.name, NULL, funcSYM, result, type);
    else {
        save_env = curenv->curenv;
        curenv->curenv = sym->data.name->env;
        calc_exp(sym->data.name->exp, result, type);
        curenv->curenv = save_env;
    }

    ntype = id->type;

    if (ntype != *type) {
        struct scalar value = val_from_cell(*result, *type);
        cell_free(*result);
        *result = val_to_cell(val_convert(value, ntype, 0), type);
    }

    return 1;
}


PRIVATE void exp_id(struct expression *exp, void **result,
                    enum VAL_TYPE *type) {
    struct var_item *var;
    void *lval = exp_lval(exp, type, &var, NULL);

    if (!lval) {
        if (!exp_name
                (exp->e.expid.id, exp->e.expid.exproot, result, type))
            exec_call(exp, funcSYM, result, type);

        return;
    }

    if (*type == V_ARRAY)
        run_error(ARRAY_ERR, "Missing array indices for %s", exp->e.expid.id->id_name);
    else if (*type == V_INT) {
        *result = cell_alloc(INT_CPOOL);
        **(long **) result = *(long *) lval;
    } else {
        *result = cell_alloc(FLOAT_CPOOL);
        **(double **) result = *(double *) lval;
    }
}

PRIVATE void exp_array(struct expression *exp, void **result,
                       enum VAL_TYPE *type) {
    struct var_item *var;
    void *lval = exp_lval(exp, type, &var, NULL);

    /*
     * The expression is not an lvalue (array). Maybe it's wrong
     * syntax for a function call? Let's try to run it as a function
     * instead...
     */
    if (!lval) {
        exec_call(exp, funcSYM, result, type);
        return;
    }

    /*
     * If we got here, the lval should be an array. This can also be
     * checked by if (var->array) ...
     */
    if (*type != V_ARRAY)
        run_error(ARRAY_ERR, "%s is not an array", exp->e.expid.id->id_name);

    /*
     * For arrays, the result pointer points to the var item. Since the parse
     * tree of an expression containing an array() can not contain anything
     * else, we're fine...
     */
    *result = var;
}

PUBLIC void calc_substr_bounds(struct two_exp *bounds, long *from, long *to) {
    *from = bounds->exp1 ? calc_intexp(bounds->exp1) : 1;
    /* Only the single-position syntax (:expr:) shares its bound. */
    if (bounds->exp1 && bounds->exp1 == bounds->exp2)
        *to = *from;
    else
        *to = bounds->exp2 ? calc_intexp(bounds->exp2) : -1;
}

PRIVATE struct string *do_substr(struct string *s, struct two_exp *bounds) {
    long from, to;
    calc_substr_bounds(bounds, &from, &to);
    str_read_bounds(s, &from, &to);
    return str_slice(s, from, to);
}

/* A bound may call a function or read a NAME that replaces the source.
 * Borrowing is safe for literals and plain variable reads. This avoids
 * copying an entire string on each character access in a loop. */
PRIVATE int simple_bound(struct expression *exp) {
    while (exp && exp->optype == T_EXP_IS_NUM)
        exp = exp->e.exp;
    return !exp || exp->optype == T_INTNUM || exp->optype == T_FLOAT
           || (exp->optype == T_ID && !exp->e.expid.exproot &&
               sym_search(curenv->curenv, exp->e.expid.id, S_VAR));
}

PRIVATE void exp_sid(struct expression *exp, struct string **result,
                     enum VAL_TYPE *type) {
    struct var_item *var;
    long strl;
    struct string *tresult = NULL;
    struct string **lval = (struct string **) exp_lval(exp, type, &var, &strl);

    if (!lval) {
        if (!exp_name
                (exp->e.expsid.id, exp->e.expsid.exproot, (void **) &tresult,
                 type))
            exec_call(exp, funcSYM, (void **) &tresult, type);

        lval = &tresult;
    } else if (*type == V_ARRAY)
        run_error(ARRAY_ERR, "Missing string array indices on %s", exp->e.expsid.id->id_name);

    if (!*lval)
        lval = &empty_string;

    if (exp->e.expsid.twoexp) {
        struct two_exp *bounds = exp->e.expsid.twoexp;
        if (!tresult && (!simple_bound(bounds->exp1) || !simple_bound(bounds->exp2)))
            tresult = str_dup(RUN_POOL, *lval);
        *result = do_substr(tresult ? tresult : *lval, bounds);
    } else if (tresult) {
        *result = tresult;
        tresult = NULL;
    } else
        *result = str_dup(RUN_POOL, *lval);

    if (tresult)
        mem_free(tresult);
}


PRIVATE void exp_substr(struct expression *exp, void **result, enum
        VAL_TYPE *type) {
    void *tresult;

    calc_exp(exp->e.expsubstr.exp, &tresult, type);
    *result = do_substr(tresult, &exp->e.expsubstr.twoexp);
    mem_free(tresult);
}


PRIVATE void exp_sys(struct expression *exp, void **result, enum
        VAL_TYPE *type) {
    sys_sys_exp(exp->e.exproot, result, type);
}


PRIVATE void exp_syss(struct expression *exp, struct string **result,
                      enum VAL_TYPE *type) {
    sys_syss_exp(exp->e.exproot, result, type);
}


PRIVATE void exp_reexp(struct expression *exp, void **result, enum
        VAL_TYPE *type) {
    calc_exp(exp->e.exp, result, type);
}


PRIVATE struct {
    enum optype type;

    void (*func)(struct expression *exp, void **result, enum VAL_TYPE *type);
} exptab[] = {
        {
                T_EXP_IS_NUM,    (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_reexp},
        {
                T_EXP_IS_STRING, (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_reexp},
        {
                T_ID,            (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_id},
        {
                T_ARRAY,         (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_array},
        {
                T_SID,           (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_sid},
        {
                T_SARRAY,        (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_array},
        {
                T_INTNUM,        (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_intnum},
        {
                T_FLOAT,         (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_float},
        {
                T_STRING,        (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_string},
        {
                T_CONST,         (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_const},
        {
                T_BINARY,        (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_binary},
        {
                T_UNARY,         (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_unary},
        {
                T_SUBSTR,        (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_substr},
        {
                T_SYS,           (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_sys},
        {
                T_SYSS,          (void (*)(struct expression *, void **, enum VAL_TYPE *)) exp_syss},
        {
                (enum optype) 0, 0}
};


PUBLIC void calc_exp(struct expression *exp, void **result,
                     enum VAL_TYPE *type) {
    int i;

    if (bytecode_stats)
        bytecode_stats->calc_exp++;

    if (!exp)
        fatal("Calc_exp finds (null) expression");

    for (i = 0; exptab[i].type && exptab[i].type != exp->optype; i++);

    if (exptab[i].type)
        exptab[i].func(exp, result, type);
    else
        fatal("calc_exp, optype does not occur in table");
}


PUBLIC long calc_intexp(struct expression *exp) {
    return val_to_long(exp_operand(exp), 1);
}

PUBLIC int calc_logexp(struct expression *exp) {
    return val_truth(exp_operand(exp));
}

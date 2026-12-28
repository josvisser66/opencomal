/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal symbol table and related stuff */

#include "pdcglob.h"
#include "pdcsym.h"
#ifdef BC_PROFILE
#include "pdcbyte.h"
#endif
#include "pdcid.h"
#include "pdcstr.h"
#include "pdcmisc.h"
#include "pdclist.h"
#include "pdcval.h"
#include "pdcexec.h"

PUBLIC struct sym_env *sym_newenv(int closed, struct sym_env *prev,
                                  struct sym_env *alias,
                                  struct comal_line *curproc, const char *name) {
    return sym_newenv_slots(closed, prev, alias, curproc, name, 0);
}

/* The VM may grow its frame vector while a parameter is visible through
 * REF, IMPORT, NAME or the prompt. Keep the slots in the stable environment. */
PUBLIC struct sym_env *sym_newenv_slots(int closed, struct sym_env *prev, struct sym_env *alias,
                                        struct comal_line *curproc, const char *name,
                                        unsigned long slots) {
    struct sym_env *work;
    if (slots > (MEM_MAX_PAYLOAD - sizeof(*work)) / sizeof(struct sym_slot))
        run_error(MEM_ERR, "Too many parameter slots");
    work = mem_alloc(RUN_POOL, sizeof(*work) + slots * sizeof(struct sym_slot));

    if (comal_debug) {
        my_printf(MSG_DEBUG, 0,
                  "Handing out new env %s at %p, prev=%p for: ",
                  name, work, prev);
        puts_line(MSG_DEBUG, curproc);
    }

    work->prev = prev;
    work->lexical = NULL;
    work->compiled = NULL;
    work->aliasenv = alias;
    work->closed = closed;
    work->itemroot = NULL;
    work->occupied_slots = 0;
    memset(work->local_vars, 0, sizeof(work->local_vars));
    work->name = name;
    work->curproc = curproc;

    return work;
}


PUBLIC struct sym_env *search_env(char *name, struct sym_env *start) {
    struct sym_env *work = start;

    while (work && strcmp(name, work->name) != 0)
        work = work->prev;

    return work;
}


PUBLIC struct sym_env *sym_parent(struct sym_env *env) {
    struct sym_env *parent;
    int level;

    if (env->lexical)
        return env->lexical;

    /* Interpreted calls identify the enclosing activation by nesting level. */
    level = proclevel(env->curproc);
    parent = env->prev;
    while (parent && proclevel(parent->curproc) >= level)
        parent = parent->prev;
    return parent;
}

PUBLIC struct sym_env *sym_newvarenv(struct sym_env *env) {
    while (!env->closed)
        env = sym_parent(env);
    return env;
}


PRIVATE struct sym_item *enter_symbol(struct sym_env *env, struct id_rec *id,
                                      enum SYM_TYPE type, void *ptr, struct sym_item *slot) {
    struct sym_item *work = env->itemroot;

    if (comal_debug)
        my_printf(MSG_DEBUG, 1,
                  "Entering Symbol %s (type %d) in table %p",
                  id->id_name, type, env);

    while (work && !(work->id == id && work->symtype == type))
        work = work->next;

    if (work) {
        if (comal_debug)
            my_printf(MSG_DEBUG, 1,
                      "Illegally found SYM at %p, %s", work,
                      work->id->id_name);

        return NULL;
    }

    work = slot ? slot : GETCORE(RUN_POOL, struct sym_item);
    work->in_slot = slot != NULL;
    work->id = id;
    work->symtype = type;
    if (type == S_PROCVAR || type == S_FUNCVAR) {
        work->data.routine.line = ptr;
        work->data.routine.lexical = NULL;
        work->data.routine.target = 0;
    } else
        work->data.ptr = ptr;

    work->next = env->itemroot;
    env->itemroot = work;
    env->occupied_slots |= 1u << id->var_slot;
    if (type == S_VAR && !env->aliasenv)
        env->local_vars[id->var_slot] = work;

    return work;
}


PUBLIC struct sym_item *sym_enter(struct sym_env *env, struct id_rec *id,
                                  enum SYM_TYPE type, void *ptr) {
    return enter_symbol(env, id, type, ptr, NULL);
}

PUBLIC struct var_item *sym_enter_number(struct sym_env *env, struct id_rec *id,
                                         unsigned long slot) {
    struct sym_slot *s = &env->slots[slot];
    s->var = (struct var_item){.type = id->type, .strlen = LONG_MAX};
    return enter_symbol(env, id, S_VAR, &s->var, &s->item) ? &s->var : NULL;
}


PRIVATE struct sym_item *search_horse(struct sym_env *env,
                                      struct id_rec *id,
                                      enum SYM_TYPE type) {
    struct sym_item *work;

    if (!env) return NULL;

    if (env->aliasenv)
        return search_horse(env->aliasenv, id, type);

    work = env->itemroot;

    if (comal_debug)
        my_printf(MSG_DEBUG, 1,
                  "Searching Symbol %s (type %d) in table %p",
                  id->id_name, type, env);

    while (work) {
#ifdef BC_PROFILE
        bytecode_profile.probes++;
#endif
        if (work->id == id && work->symtype == type)
            break;
        if (comal_debug)
            my_printf(MSG_DEBUG, 1, "  Examining symbol %s",
                      work->id->id_name);

        work = work->next;
    }

    if (!work && env->curproc && env != env->curproc->lc.pfrec.staticenv) {
        if (comal_debug)
            my_printf(MSG_DEBUG, 1, "  Not found, starting to look in static env");

        work = search_horse(env->curproc->lc.pfrec.staticenv, id, type);
    }

    if (comal_debug) {
        if (work)
            my_printf(MSG_DEBUG, 1,
                      "Found SYM at %p, %s, type %d", work,
                      work->id->id_name, work->symtype);
        else
            my_printf(MSG_DEBUG, 1, "Returning NULL");
    }

    return work;
}


PUBLIC struct sym_item *sym_search(struct sym_env *env, struct id_rec *id,
                                   enum SYM_TYPE type) {
    struct sym_item *ret;

#ifdef BC_PROFILE
    bytecode_profile.searches++;
#endif
    for (;;) {
        ret = search_horse(env, id, type);
        if (ret || env->closed)
            break;
        env = sym_parent(env);
    }

    if (comal_debug)
        my_printf(MSG_DEBUG, 1, "Returning %p", ret);

    return ret;
}


PRIVATE void free_var(struct var_item *var) {
    long nritems;

    if (!var->ref) {
        if (var->array) {
            nritems = var->array->nritems;
            free_list((struct my_list *) var->array->dimroot);
            mem_free(var->array);
        } else
            nritems = 1;

        switch (var->type) {
            case V_INT:
            case V_FLOAT:
                break;

            case V_STRING:
                for (--nritems; nritems >= 0; nritems--)
                    if (var->data.str[nritems])
                        mem_free(var->data.str[nritems]);

                break;

            default:
                fatal("free_var default action");
        }
    }

    mem_free(var);
}


PRIVATE struct sym_item *free_symitem(struct sym_item *item) {
    struct sym_item *next = item->next;

    if (comal_debug)
        my_printf(MSG_DEBUG, 1, "Free item %s", item->id->id_name);

    if (item->in_slot)
        return next;
    switch (item->symtype) {
        case S_PROCVAR:
        case S_FUNCVAR:
            break;

        case S_VAR:
            free_var(item->data.var);
            break;

        case S_NAME:
            mem_free(item->data.name);
            break;

        default:
            fatal("free_symitem default action");
    }

    mem_free(item);

    return next;
}


PUBLIC struct sym_env *sym_freeenv(struct sym_env *env, int recur) {
    struct sym_item *work;

    do {
        if (comal_debug)
            my_printf(MSG_DEBUG, 1, "Free env %p", env);

        work = env->itemroot;

        while (work)
            work = free_symitem(work);

        env = (struct sym_env *) mem_free(env);
    } while (env && recur);

    return env;
}


PUBLIC void sym_reparent_env(struct sym_env *env, struct sym_env *newparent) {
    env->prev = newparent;
}

PRIVATE struct arr_des *make_arrdes(struct arr_dim *arrdim, long max_items) {
    struct arr_des *arrdes;
    struct arr_dim *walk = arrdim;
    int nrdims = 0;
    long nritems = 1;

    while (walk) {
        /* Bounds are ordered. Their distance can exceed LONG_MAX even
         * before adding one for the inclusive upper bound. */
        unsigned long distance = (unsigned long) walk->top - (unsigned long) walk->bottom;
        if (distance >= (unsigned long) (max_items / nritems))
            run_error(MEM_ERR, "Array too large");
        nrdims++;
        nritems *= (long) distance + 1;

        walk = walk->next;
    }

    arrdes = GETCORE(RUN_POOL, struct arr_des);
    arrdes->dimroot = arrdim;
    arrdes->nrdims = nrdims;
    arrdes->nritems = nritems;

    return arrdes;
}


PUBLIC struct var_item *var_newvar(enum VAL_TYPE type,
                                   struct arr_dim *arrdim, long strlen) {
    struct arr_des *arrdes;
    struct var_item *work;
    long nritems;
    long header = sizeof(struct var_item) - sizeof(union var_data);
    int item_size = type_size(type);

    if (arrdim) {
        arrdes = make_arrdes(arrdim, (MEM_MAX_PAYLOAD - header) / item_size);
        nritems = arrdes->nritems;
    } else {
        arrdes = NULL;
        nritems = 1;
    }

    work = mem_alloc(RUN_POOL, header + item_size * nritems);

    work->type = type;
    work->ref = 0;
    work->strlen = strlen;
    work->array = arrdes;

    return work;
}


PRIVATE struct arr_dim *dim_copy(struct arr_dim *a) {
    struct arr_dim *d2root = NULL;
    struct arr_dim *d2;
    struct arr_dim *d = a;

    while (d) {
        d2 = GETCORE(RUN_POOL, struct arr_dim);
        d2->bottom = d->bottom;
        d2->top = d->top;
        d2->next = d2root;
        d2root = d2;

        d = d->next;
    }

    return (struct arr_dim *) my_reverse(d2root);
}

/* Snapshot the bounds and contents at the argument's evaluation point.
 * var_data follows a REF or IMPORT alias back to the owning storage. */
PUBLIC struct var_item *var_copy_array(struct var_item *source) {
    struct var_item *copy = var_newvar(source->type, dim_copy(source->array->dimroot),
                                       source->strlen);
    long count = source->array->nritems;
    if (source->type == V_STRING) {
        struct string **items = var_data(source);
        long i;
        for (i = 0; i < count; i++)
            copy->data.str[i] = items[i] ? str_dup(RUN_POOL, items[i]) : NULL;
    } else
        memcpy(&copy->data, var_data(source), (size_t) count * type_size(source->type));
    return copy;
}


/*
 * Create a new var entry for a REF variable
 */
PUBLIC struct var_item *var_refvar(struct var_item *lvar, enum VAL_TYPE type, long strlen, void *vref) {
    struct var_item *work;

    if (comal_debug)
        my_printf(MSG_DEBUG, 1, "NEW RefVar pointing at %p", vref);

    work =
            (struct var_item *) mem_alloc(RUN_POOL,
                                          sizeof(struct var_item) - sizeof(union var_data) +
                                          sizeof(void *));

    work->type = lvar->type;
    work->ref = 1;
    work->strlen = strlen;
    work->data.vref = vref;

    if (type == V_ARRAY)
        work->array = lvar->array;
    else
        work->array = 0;

    return work;
}


PUBLIC struct name_rec *name_new(struct sym_env *env,
                                 struct expression *exp) {
    struct name_rec *work =
            GETCORE(RUN_POOL, struct name_rec);

    work->env = env;
    work->exp = exp;
    work->entry_pc = 0;
    work->unit = NULL;

    return work;
}

/*
 * Return a pointer to the data araa of a variable. If this
 * variable is a REFerence variable, this function takes that
 * into account...
 */
PUBLIC void *var_data(struct var_item *var) {
    if (!var->ref)
        return &var->data;

    return var->data.vref;
}

PRIVATE void sym_list_error(struct sym_item *sym) {
}

PRIVATE void sym_list_var(struct sym_item *sym) {
    struct var_item *var = sym->data.var;

    val_print(MSG_DIALOG, &var->data, var->type);
}

PRIVATE void sym_list_name(struct sym_item *sym) {
}

PRIVATE void sym_list_proc(struct sym_item *sym) {
}

/*
 * Print a symbol environment 
 */
PRIVATE void sym_list_horse(struct sym_env *env) {
    char line[256];
    char *buf = line;
    struct sym_item *walk;
    char *s;
    void (*fun)(struct sym_item *);

    my_printf(MSG_DIALOG, 0, "Symbol environment: ");

    if (env->curproc) {
        line_list(&buf, env->curproc);
        my_printf(MSG_DIALOG, 1, line);
    } else
        my_printf(MSG_DIALOG, 1, "Global");

    if (env->aliasenv) env = env->aliasenv;

    for (walk = env->itemroot; walk; walk = walk->next) {

        switch (walk->symtype) {
            case S_ERROR:
                s = "Error";
                fun = sym_list_error;
                break;
            case S_VAR:
                s = "Variable";
                fun = sym_list_var;
                break;
            case S_NAME:
                s = "NAME";
                fun = sym_list_name;
                break;
            case S_PROCVAR:
                s = "PROC";
                fun = sym_list_proc;
                break;
            case S_FUNCVAR:
                s = "FUNC";
                fun = sym_list_proc;
                break;
            default:
                fatal("sym_list_horse: Err#1");
        }

        my_printf(MSG_DIALOG, 0, "  Item: %s (is %s) Value: ", walk->id->id_name, s);
        (*fun)(walk);
        my_nl(MSG_DIALOG);
    }
}

/*
 * Print a symbol environment 
 */
PUBLIC void sym_list(struct sym_env *env, int recurse) {
    if (!env) return;

    do {
        sym_list_horse(env);
        env = env->prev;
    } while (env && recurse);
}

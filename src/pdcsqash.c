/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* One traversal of the editable tree defines both directions of OCS1.
 * The SqAsH reader translates the old native fields at the same boundaries.
 * Only the outer file layer owns pools or publishes a program. */

#include "pdcglob.h"
#include "pdcsqash.h"
#include "pdcexec.h"
#include "pdcid.h"
#include "pdcstr.h"
#include "pdcops.h"

#include <float.h>
#include <stdint.h>

/* Native SqAsH 0x1256, read only. */
#define SQ_COPYRIGHT_MSG  "OpenComal (c) Copyright 1992-2026 Jos Visser"
#define SQ_PREVIOUS_MSG   "OpenComal (c) Copyright 1992-2024 Jos Visser"
#define SQ_VERSION        0x1256
#define SQ_MARKER        "SqAsH"
#define SQ_STRING           1
#define SQ_LINE             2
#define SQ_DOUBLE           4
#define SQ_EMPTYSTRING      5
#define SQ_EXPLIST          6
#define SQ_EMPTYEXP         7
#define SQ_EXP              8
#define SQ_EMPTYTWOEXP      9
#define SQ_EMPTYLINE        10
#define SQ_1DIMENSION       11
#define SQ_MODIFIER         12
#define SQ_1PARM            13
#define SQ_ENDEXPLIST       14
#define SQ_ID               15
#define SQ_CONTROL          16
#define SQ_REM              17
#define SQ_LD               18
#define SQ_NOEXTERNAL       19
#define SQ_ONETWOEXP        20
#define SQ_TWOEXP           21
#define SQ_IDLIST           22
#define SQ_ENDIDLIST        23

#define NAME_BUCKETS 257

struct use {
    struct id_rec **slot;
    struct use *next;
};

struct name {
    char text[MAX_IDLEN];
    struct use *uses;
    size_t next;
    int keep;
};

struct codec {
    struct mem_pool *scratch, *pool;
    int writing, legacy, obfuscate;
    struct source_blob buf;
    size_t pos, capacity;
    struct name *names;  /* one based, in first-use order */
    size_t buckets[NAME_BUCKETS], count, allocated, used;
    unsigned depth;
};

PRIVATE void require(int ok, const char *what) {
    if (!ok)
        run_error(SQASH_ERR, "Invalid SAVE file: %s", what);
}

PRIVATE uint32_t checksum(const unsigned char *bytes, size_t len) {
    uint32_t crc = UINT32_MAX;
    while (len--) {
        crc ^= *bytes++;
        for (int bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xedb88320) : 0);
    }
    return ~crc;
}

PRIVATE void *resize(struct codec *c, void *old, size_t size) {
    require(size <= MEM_MAX_PAYLOAD, "program too large");
    return old ? mem_realloc(old, (long)size) : mem_alloc_private(c->scratch, (long)size);
}

PRIVATE void put(struct codec *c, const void *data, size_t size) {
    require(size <= MEM_MAX_PAYLOAD - c->buf.size, "program too large");
    size_t end = c->buf.size + size;
    if (end > c->capacity) {
        size_t cap = c->capacity ? c->capacity : 1024;
        while (cap < end)
            cap = cap > MEM_MAX_PAYLOAD / 2 ? end : cap * 2;
        c->buf.data = resize(c, c->buf.data, cap);
        c->capacity = cap;
    }
    if (size)
        memcpy(c->buf.data + c->buf.size, data, size);
    c->buf.size = end;
}

PRIVATE const unsigned char *take(struct codec *c, size_t n) {
    require(n <= c->buf.size - c->pos, "truncated record");
    const unsigned char *bytes = c->buf.data + c->pos;
    c->pos += n;
    return bytes;
}

PRIVATE unsigned char peek(struct codec *c) {
    require(c->pos < c->buf.size, "unexpected end of file");
    return c->buf.data[c->pos];
}

PRIVATE void expect(struct codec *c, unsigned char byte) {
    require(*take(c, 1) == byte, "unexpected SqAsH marker");
}

PRIVATE int native_int(struct codec *c) {
    int n;
    memcpy(&n, take(c, sizeof(n)), sizeof(n));
    return n;
}

PRIVATE long native_long(struct codec *c) {
    long n;
    memcpy(&n, take(c, sizeof(n)), sizeof(n));
    return n;
}

PRIVATE size_t varint(unsigned char *out, uint64_t n) {
    size_t len = 0;
    do {
        unsigned char b = n & 127;
        n >>= 7;
        out[len++] = b | (n ? 128 : 0);
    } while (n);
    return len;
}

PRIVATE void put_num(struct codec *c, uint64_t n) {
    unsigned char bytes[10];
    size_t len = varint(bytes, n);
    put(c, bytes, len);
}

PRIVATE uint64_t get_num(struct codec *c, uint64_t max) {
    uint64_t n = 0;
    for (unsigned shift = 0; ; shift += 7) {
        unsigned b = *take(c, 1);
        require((shift < 63 || b <= 1) && (!shift || b), "invalid variable-length integer");
        n |= (uint64_t)(b & 127) << shift;
        if (b < 128)
            break;
    }
    require(n <= max, "integer out of range");
    return n;
}

PRIVATE void integer(struct codec *c, long *value) {
    if (c->writing) {
        uint64_t n = (uint64_t)*value;
        put_num(c, (n << 1) ^ (uint64_t)-(*value < 0));
    } else if (c->legacy)
        *value = native_long(c);
    else {
        uint64_t n = get_num(c, UINT64_MAX);
        require((n >> 1) <= LONG_MAX, "integer outside host range");
        *value = n & 1 ? -1L - (long)(n >> 1) : (long)(n >> 1);
    }
}

/* Fixed little-endian fields are used only for binary64 and CRC-32. */
PRIVATE void put_le(struct codec *c, uint64_t value, size_t size) {
    unsigned char b[8];
    for (size_t i = 0; i < size; i++, value >>= 8)
        b[i] = (unsigned char)value;
    put(c, b, size);
}

PRIVATE uint64_t get_le(const unsigned char *b, size_t size) {
    uint64_t value = 0;
    while (size)
        value = (value << 8) | b[--size];
    return value;
}

PRIVATE int get_sym(struct codec *c) {
    if (c->legacy)
        return native_int(c);
    return source_read_sym((unsigned)get_num(c, UINT_MAX));
}

PRIVATE void symbol(struct codec *c, int *sym) {
    if (c->writing)
        put_num(c, source_wire_sym(*sym));
    else
        *sym = get_sym(c);
}

PRIVATE void flag(struct codec *c, int *field, int yes) {
    if (c->writing)
        put_num(c, *field != 0);
    else if (c->legacy) {
        *field = native_int(c);
        require(!*field || *field == yes, "invalid flag");
    } else
        *field = get_num(c, 1) ? yes : 0;
}

PRIVATE void put_blob(struct codec *c, const char *data, size_t len) {
    put_num(c, len);
    put(c, data, len);
}

/* Legacy C strings include a terminator outside their declared length. */
PRIVATE const char *text(struct codec *c, int marker, size_t max, size_t *len) {
    if (c->legacy) {
        expect(c, marker);
        *len = (size_t)native_int(c);
    } else
        *len = (size_t)get_num(c, max);
    require(*len <= max, "text too long");
    const char *s = (const char *)take(c, *len);
    require(!memchr(s, 0, *len), "embedded zero in text");
    if (c->legacy)
        expect(c, 0);
    return s;
}

PRIVATE void string(struct codec *c, struct string **value, int marker) {
    if (c->writing) {
        require(*value && (*value)->len >= 0 && (*value)->len < MAX_LINELEN, "invalid string length");
        put_blob(c, (*value)->s, (*value)->len);
        return;
    }
    if (c->legacy)
        expect(c, marker);
    size_t len = c->legacy ? (size_t)native_long(c) : (size_t)get_num(c, MAX_LINELEN - 1);
    require(len < MAX_LINELEN, "string too long");
    const unsigned char *s = take(c, len);
    *value = STR_ALLOC_PRIVATE(c->pool, len);
    (*value)->len = (long)len;
    memcpy((*value)->s, s, len);
    (*value)->s[len] = 0;
}

PRIVATE void floating(struct codec *c, struct dubbel *d) {
    uint64_t bits;
    require(sizeof(double) == sizeof(bits) && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
            "binary64 unavailable");
    if (c->writing) {
        memcpy(&bits, &d->val, sizeof(bits));
        put_le(c, bits, 8);
        put_blob(c, d->text, strlen(d->text));
        return;
    }
    if (c->legacy)
        memcpy(&d->val, take(c, sizeof(double)), sizeof(double));
    else {
        bits = get_le(take(c, 8), 8);
        memcpy(&d->val, &bits, 8);
    }
    size_t len;
    const char *s = text(c, SQ_DOUBLE, MAX_LINELEN - 1, &len);
    d->text = mem_alloc_private(c->pool, len + 1);
    memcpy(d->text, s, len);
    d->text[len] = 0;
    char *end;
    double parsed = strtod(d->text, &end);
    require(len && end == d->text + len && parsed == d->val, "invalid floating literal");
}

/* Name indices are independent of pointer values and hash bucket order.
 * Resolve handles only after the last line has passed validation. */
PRIVATE size_t name_index(struct codec *c, const char *s, size_t len, int add) {
    unsigned hash = 0;
    require(len && len < MAX_IDLEN && strchr("abcdefghijklmnopqrstuvwxyz_'", *s),
            "invalid identifier");
    for (size_t i = 0; i < len; i++) {
        require(s[i] && (strchr("abcdefghijklmnopqrstuvwxyz_'0123456789", s[i]) ||
                        (i + 1 == len && (s[i] == '#' || s[i] == '$'))), "invalid identifier");
        hash = 31 * hash + (unsigned char)s[i];
    }
    size_t bucket = hash % NAME_BUCKETS;
    for (size_t i = c->buckets[bucket]; i; i = c->names[i].next)
        if (memcmp(c->names[i].text, s, len) == 0 && !c->names[i].text[len])
            return i;
    if (!add)
        return 0;
    if (c->count + 1 >= c->allocated) {
        size_t cap = c->allocated ? c->allocated * 2 : 32;
        require(cap <= MEM_MAX_PAYLOAD / sizeof(*c->names), "too many identifiers");
        c->names = resize(c, c->names, cap * sizeof(*c->names));
        c->allocated = cap;
    }
    struct name *name = &c->names[++c->count];
    *name = (struct name){.next = c->buckets[bucket]};
    memcpy(name->text, s, len);
    c->buckets[bucket] = c->count;
    return c->count;
}

PRIVATE size_t read_name(struct codec *c) {
    size_t len;
    const char *s = text(c, SQ_ID, MAX_IDLEN - 1, &len);
    return name_index(c, s, len, 1);
}

PRIVATE int identifier(struct codec *c, struct id_rec **slot, int optional, int keep) {
    size_t n;
    if (c->writing) {
        char *s = *slot ? (*slot)->id_name : NULL;
        n = s ? name_index(c, s, strlen(s), 1) : 0;
        if (n && keep)
            c->names[n].keep = 1;
        put_num(c, n);
    } else {
        if (!c->legacy)
            n = (size_t)get_num(c, c->count);
        else if (peek(c) == SQ_EMPTYSTRING) {
            c->pos++;
            n = 0;
        } else
            n = read_name(c);
        if (n) {
            if (!c->names[n].uses)
                require(n == ++c->used, "identifier out of order");
            struct use *u = GETCORE_PRIVATE(c->scratch, struct use);
            u->slot = slot;
            u->next = c->names[n].uses;
            c->names[n].uses = u;
        }
    }
    require(n || optional, "missing identifier");
    return n && strchr(c->names[n].text, '$') != NULL;
}

/* SYS subcommands and switches are names interpreted by the host. */
PRIVATE void keep_command(struct codec *c, struct expression *e, int setting) {
    if (!c->obfuscate)
        return;
    while (e && e->optype == T_EXP_IS_NUM)
        e = e->e.exp;
    if (e && e->optype == T_ID) {
        const char *s = e->e.expid.id->id_name;
        if (setting && strcmp(s, "on") && strcmp(s, "off"))
            return;
        size_t n = name_index(c, s, strlen(s), 0);
        if (n)
            c->names[n].keep = 1;
    }
}

PRIVATE void put_names(struct codec *c) {
    size_t serial = 0;
    put_num(c, c->count);
    for (size_t i = 1; i <= c->count; i++) {
        const char *s = c->names[i].text;
        char buf[MAX_IDLEN];
        if (c->obfuscate && !c->names[i].keep) {
            const char *suffix = strpbrk(s, "#$");
            do {
                snprintf(buf, sizeof(buf), "x%zu%s", ++serial, suffix ? suffix : "");
            } while (name_index(c, buf, strlen(buf), 0));
            s = buf;
        }
        put_blob(c, s, strlen(s));
    }
}

/* All list nodes have a typed next link. OCS1 stores counts. Native
 * SqAsH lists continue while the next marker denotes an item. */
PRIVATE int more(struct codec *c, size_t *remaining, int marker) {
    if (c->legacy)
        return peek(c) == marker;
    if (!*remaining)
        return 0;
    --*remaining;
    return 1;
}

#define ITEMS(type, item, head, marker)                                           \
    size_t item##_count = 0;                                                      \
    if (c->writing) {                                                             \
        for (struct type *it = (head); it; it = it->next)                        \
            item##_count++;                                                       \
        put_num(c, item##_count);                                                 \
    } else if (!c->legacy)                                                        \
        item##_count = (size_t)get_num(c, c->buf.size - c->pos);                  \
    for (struct type **item##_link = &(head), *item;                              \
         more(c, &item##_count, marker) &&                                        \
         (item = c->writing ? *item##_link :                                      \
                 (*item##_link = GETCORE_PRIVATE(c->pool, struct type)));         \
         item##_link = &item->next)

PRIVATE void expression(struct codec *c, struct expression **slot, int optional);

enum list_kind { ARGUMENTS, OPTIONAL_ARGS, TARGETS };

PRIVATE void lvalue(struct expression *e) {
    require(e->optype == T_ID || e->optype == T_SID || e->optype == T_ARRAY ||
            e->optype == T_SARRAY, "invalid assignment target");
}

PRIVATE void expressions(struct codec *c, struct exp_list **head, enum list_kind kind) {
    if (c->legacy)
        expect(c, SQ_EXPLIST);
    ITEMS(exp_list, arg, *head, SQ_EXP) {
        expression(c, &arg->exp, 0);
        if (kind == TARGETS)
            lvalue(arg->exp);
        else
            require(arg->exp->optype == T_EXP_IS_NUM || arg->exp->optype == T_EXP_IS_STRING,
                    "untyped argument");
    }
    if (c->legacy)
        expect(c, SQ_ENDEXPLIST);
    require(kind == OPTIONAL_ARGS || *head, "empty expression list");
}

enum pair_kind { BOUNDS, BINARY, RANDOM_ARGS, FILE_ARGS };

/* Mode 1 represents (:index:), where the index is evaluated only once. */
PRIVATE void pair(struct codec *c, struct two_exp **slot, enum pair_kind kind, int optional) {
    struct two_exp *p = *slot;
    unsigned mode;
    if (c->writing) {
        mode = !p ? 0 : p->exp1 && p->exp1 == p->exp2 ? 1 : 2;
        put_num(c, mode);
    } else {
        if (c->legacy) {
            unsigned marker = *take(c, 1);
            require(marker == SQ_EMPTYTWOEXP || marker == SQ_ONETWOEXP ||
                    marker == SQ_TWOEXP, "invalid expression pair");
            mode = marker == SQ_EMPTYTWOEXP ? 0 : marker == SQ_ONETWOEXP ? 1 : 2;
        } else
            mode = (unsigned)get_num(c, 2);
        if (!p && mode)
            *slot = p = GETCORE_PRIVATE(c->pool, struct two_exp);
    }
    if (!mode) {
        require(optional, "missing expression pair");
        return;
    }
    if (mode == 1) {
        require(kind == BOUNDS, "unexpected shared bound");
        expression(c, &p->exp1, 0);
        if (!c->writing)
            p->exp2 = p->exp1;
    } else {
        expression(c, &p->exp1, kind == BOUNDS || kind == RANDOM_ARGS);
        expression(c, &p->exp2, kind != BINARY);
        require(kind != BOUNDS || p->exp1 || p->exp2, "missing substring bounds");
        require(kind != RANDOM_ARGS || !p->exp1 || p->exp2, "invalid RND arguments");
    }
}

/* Fixed OCS1 expression IDs. The inverse mapping is explicit so a change
 * to enum optype cannot renumber files. */
static const enum optype types[] = {
    T_UNUSED, T_CONST, T_UNARY, T_BINARY, T_INTNUM, T_FLOAT, T_SUBSTR, T_STRING,
    T_ID, T_SID, T_SYS, T_SYSS, T_EXP_IS_NUM, T_EXP_IS_STRING, T_ARRAY, T_SARRAY
};

PRIVATE int binary(int op) {
    switch (op) {
#define BINARY_CASE(name, token) case token:
        BC_BINARY_OPS(BINARY_CASE)
#undef BINARY_CASE
        case andthenSYM: case orthenSYM: case _RND:
            return 1;
    }
    return 0;
}

PRIVATE void expression(struct codec *c, struct expression **slot, int optional) {
    struct expression *e = *slot;
    if (c->writing) {
        unsigned tag = 0;
        if (e) {
            for (tag = 1; tag < sizeof(types) / sizeof(types[0]); tag++)
                if (types[tag] == e->optype)
                    break;
            require(tag < sizeof(types) / sizeof(types[0]), "unknown expression");
        }
        put_num(c, tag);
    } else {
        enum optype type;
        if (c->legacy) {
            unsigned marker = *take(c, 1);
            require(marker == SQ_EMPTYEXP || marker == SQ_EXP, "invalid expression marker");
            type = marker == SQ_EXP ? (enum optype)native_int(c) : T_UNUSED;
            require(marker != SQ_EXP || type != T_UNUSED, "unknown legacy expression");
        } else
            type = types[get_num(c, sizeof(types) / sizeof(types[0]) - 1)];
        if (type != T_UNUSED) {
            *slot = e = GETCORE_PRIVATE(c->pool, struct expression);
            e->optype = type;
        }
    }
    if (!e) {
        require(optional, "missing expression");
        return;
    }
    require(++c->depth <= MAX_LINELEN, "excessive expression nesting");
    struct two_exp *p;
    switch (e->optype) {
        case T_CONST:
            symbol(c, &e->op);
            require(e->op == _TRUE || e->op == _FALSE || e->op == _PI ||
                    e->op == _EOD || e->op == _ERR || e->op == _ERRLINE ||
                    e->op == _ERRTEXT || e->op == _DIR || e->op == _UNIT ||
                    e->op == _KEY, "invalid constant");
            break;
        case T_INTNUM:
            integer(c, &e->e.num);
            break;
        case T_FLOAT:
            floating(c, &e->e.fnum);
            break;
        case T_UNARY:
            symbol(c, &e->op);
            expression(c, &e->e.exp, e->op == _INKEY);
            require(e->op == plusSYM || e->op == minusSYM || e->op == lparenSYM ||
                    e->op == _NOT || bc_unary_supported(e->op, e->e.exp != NULL),
                    "invalid unary operation");
            break;
        case T_BINARY:
            symbol(c, &e->op);
            require(binary(e->op), "invalid binary operation");
            p = &e->e.twoexp;
            pair(c, &p, e->op == _RND ? RANDOM_ARGS : BINARY, 0);
            break;
        case T_SYS: case T_SYSS:
            expressions(c, &e->e.exproot, ARGUMENTS);
            keep_command(c, e->e.exproot->exp, 0);
            break;
        case T_SUBSTR:
            expression(c, &e->e.expsubstr.exp, 0);
            p = &e->e.expsubstr.twoexp;
            pair(c, &p, BOUNDS, 0);
            break;
        case T_ID: case T_ARRAY: case T_SARRAY:
            require(identifier(c, &e->e.expid.id, 0, 0) == (e->optype == T_SARRAY),
                    "wrong identifier type");
            if (e->optype == T_ID)
                expressions(c, &e->e.expid.exproot, OPTIONAL_ARGS);
            break;
        case T_STRING:
            string(c, &e->e.str, SQ_STRING);
            break;
        case T_SID:
            require(identifier(c, &e->e.expsid.id, 0, 0), "expected string identifier");
            expressions(c, &e->e.expsid.exproot, OPTIONAL_ARGS);
            pair(c, &e->e.expsid.twoexp, BOUNDS, 1);
            break;
        case T_EXP_IS_NUM: case T_EXP_IS_STRING:
            expression(c, &e->e.exp, 0);
            require(e->e.exp->optype != T_EXP_IS_NUM && e->e.exp->optype != T_EXP_IS_STRING,
                    "nested type marker");
            break;
        default:
            run_error(SQASH_ERR, "Invalid SAVE expression");
    }
    c->depth--;
}

PRIVATE void dimensions(struct codec *c, struct dim_list **head) {
    ITEMS(dim_list, item, *head, SQ_ID) {
        identifier(c, &item->id, 0, 0);
        ITEMS(dim_ension, dim, item->dimensionroot, SQ_1DIMENSION) {
            if (c->legacy)
                expect(c, SQ_1DIMENSION);
            expression(c, &dim->bottom, 1);
            expression(c, &dim->top, 0);
        }
        expression(c, &item->strlen, 1);
    }
    require(*head != NULL, "missing declaration");
}

PRIVATE int present(struct codec *c, const void *value) {
    if (c->writing) {
        put_num(c, value != NULL);
        return value != NULL;
    }
    return (int)get_num(c, 1);
}

PRIVATE void routine(struct codec *c, struct proc_func_rec *r, int module) {
    identifier(c, &r->id, 0, module || r->external);
    flag(c, &r->closed, module ? 1 : closedSYM);
    ITEMS(parm_list, arg, r->parmroot, SQ_1PARM) {
        if (c->legacy)
            expect(c, SQ_1PARM);
        identifier(c, &arg->id, 0, 0);
        symbol(c, &arg->ref);
        flag(c, &arg->array, 1);
        require(!arg->ref || arg->ref == refSYM || (!arg->array &&
                (arg->ref == nameSYM || arg->ref == procSYM || arg->ref == funcSYM)),
                "invalid parameter mode");
    }
    require(!module || (r->closed && !r->parmroot), "invalid module header");
    if (c->legacy) {
        if (peek(c) == SQ_NOEXTERNAL) {
            c->pos++;
            return;
        }
    } else if (!present(c, r->external))
        return;
    if (!c->writing)
        r->external = GETCORE_PRIVATE(c->pool, struct ext_rec);
    symbol(c, &r->external->dynamic);
    require(!r->external->dynamic || r->external->dynamic == staticSYM ||
            r->external->dynamic == dynamicSYM, "invalid external mode");
    expression(c, &r->external->filename, 0);
}

PRIVATE int modifier(struct codec *c, const void *value) {
    if (!c->legacy)
        return present(c, value);
    if (peek(c) != SQ_MODIFIER)
        return 0;
    c->pos++;
    return 1;
}

PRIVATE void input(struct codec *c, struct input_rec *r) {
    if (modifier(c, r->modifier)) {
        if (!c->writing)
            r->modifier = GETCORE_PRIVATE(c->pool, struct input_modifier);
        struct input_modifier *m = r->modifier;
        symbol(c, &m->type);
        if (m->type == fileSYM) {
            struct two_exp *args = &m->data.twoexp;
            pair(c, &args, FILE_ARGS, 0);
        } else {
            require(m->type == stringSYM, "invalid INPUT modifier");
            string(c, &m->data.str, SQ_STRING);
        }
    }
    expressions(c, &r->lvalroot, TARGETS);
}

PRIVATE void separator(struct codec *c, int *sep) {
    symbol(c, sep);
    require(!*sep || *sep == commaSYM || *sep == semicolonSYM, "invalid PRINT separator");
}

PRIVATE void print_items(struct codec *c, struct print_rec *r) {
    if (modifier(c, r->modifier)) {
        if (!c->writing)
            r->modifier = GETCORE_PRIVATE(c->pool, struct print_modifier);
        struct print_modifier *m = r->modifier;
        symbol(c, &m->type);
        if (m->type == fileSYM) {
            struct two_exp *args = &m->data.twoexp;
            pair(c, &args, FILE_ARGS, 0);
        } else {
            require(m->type == usingSYM, "invalid PRINT modifier");
            expression(c, &m->data.str, 0);
        }
    }
    ITEMS(print_list, item, r->printroot, SQ_EXP) {
        expression(c, &item->exp, 0);
        separator(c, &item->pr_sep);
    }
    separator(c, &r->pr_sep);
    require(!r->modifier || r->printroot, "missing PRINT items");
}

PRIVATE void statement(struct codec *c, struct comal_line *line);

PRIVATE void inline_statement(struct codec *c, struct comal_line **slot) {
    if (c->legacy) {
        if (peek(c) == SQ_EMPTYLINE) {
            c->pos++;
            return;
        }
        expect(c, SQ_LINE);
    } else if (!present(c, *slot))
        return;
    if (!c->writing)
        *slot = GETCORE_PRIVATE(c->pool, struct comal_line);
    symbol(c, &(*slot)->cmd);
    statement(c, *slot);
}

PRIVATE void statement(struct codec *c, struct comal_line *line) {
    union line_contents *v = &line->lc;
    int cmd = line->cmd;
    struct two_exp *args;
    switch (cmd) {
        case 0: case elseSYM: case endcaseSYM: case endmoduleSYM: case endfuncSYM:
        case endifSYM: case endloopSYM: case endprocSYM: case endwhileSYM:
        case endforSYM: case otherwiseSYM: case handlerSYM: case loopSYM: case endtrapSYM:
            require(line->ld != NULL, "invalid inline statement");
            break;
        case endSYM: case nullSYM: case retrySYM: case pageSYM:
            break;
        case trapSYM:
            symbol(c, &v->traprec.esc);
            require((!v->traprec.esc && line->ld) || v->traprec.esc == plusSYM ||
                    v->traprec.esc == minusSYM, "invalid TRAP");
            break;
        case idSYM: case restoreSYM:
            identifier(c, &v->id, cmd == restoreSYM, 0);
            break;
        case useSYM: case exportSYM: {
            if (c->legacy)
                expect(c, SQ_IDLIST);
            ITEMS(id_list, id, v->idroot, SQ_ID) {
                identifier(c, &id->id, 0, 1);
            }
            if (c->legacy)
                expect(c, SQ_ENDIDLIST);
            require(v->idroot != NULL, "empty name list");
            break;
        }
        case execSYM: case caseSYM: case runSYM: case delSYM: case chdirSYM:
        case rmdirSYM: case mkdirSYM: case osSYM: case dirSYM: case unitSYM:
        case select_outputSYM: case select_inputSYM: case returnSYM: case stopSYM:
        case elifSYM: case exitSYM: case traceSYM: case untilSYM:
            expression(c, &v->exp, cmd == dirSYM || cmd == returnSYM ||
                       cmd == stopSYM || cmd == exitSYM);
            if (cmd == traceSYM) {
                require(v->exp->optype == T_EXP_IS_NUM && v->exp->e.exp->optype == T_ID,
                        "invalid TRACE setting");
                keep_command(c, v->exp, 0);
            }
            if (cmd == execSYM)
                require(v->exp->optype == T_ID || v->exp->optype == T_ARRAY, "invalid EXEC target");
            break;
        case closeSYM: case sysSYM: case dataSYM:
            expressions(c, &v->exproot, cmd == closeSYM ? OPTIONAL_ARGS : ARGUMENTS);
            if (cmd == sysSYM) {
                keep_command(c, v->exproot->exp, 0);
                if (v->exproot->next)
                    keep_command(c, v->exproot->next->exp, 1);
            }
            break;
        case copySYM: case cursorSYM:
            args = &v->twoexp;
            pair(c, &args, BINARY, 0);
            break;
        case localSYM: case staticSYM: case dimSYM:
            dimensions(c, &v->dimroot);
            break;
        case forSYM: {
            struct for_rec *f = &v->forrec;
            require(line->ld != NULL, "inline FOR");
            symbol(c, &f->mode);
            require(f->mode == toSYM || f->mode == downtoSYM, "invalid FOR direction");
            expression(c, &f->lval, 0);
            lvalue(f->lval);
            expression(c, &f->from, 0);
            expression(c, &f->to, 0);
            expression(c, &f->step, 1);
            inline_statement(c, &f->stat);
            break;
        }
        case procSYM: case funcSYM: case moduleSYM:
            require(line->ld != NULL, "inline routine");
            routine(c, &v->pfrec, cmd == moduleSYM);
            break;
        case importSYM: {
            identifier(c, &v->importrec.id, 1, 1);
            ITEMS(import_list, item, v->importrec.importroot, SQ_1PARM) {
                if (c->legacy)
                    expect(c, SQ_1PARM);
                identifier(c, &item->id, 0, 1);
                flag(c, &item->array, 1);
            }
            require(v->importrec.importroot != NULL, "empty IMPORT");
            break;
        }
        case ifSYM: case repeatSYM: case whileSYM:
            require(line->ld != NULL, "nested inline control statement");
            expression(c, &v->ifwhilerec.exp, cmd == repeatSYM);
            inline_statement(c, &v->ifwhilerec.stat);
            require(cmd != repeatSYM || !!v->ifwhilerec.stat == !!v->ifwhilerec.exp,
                    "invalid REPEAT");
            break;
        case inputSYM:
            input(c, &v->inputrec);
            break;
        case openSYM: {
            struct open_rec *r = &v->openrec;
            expression(c, &r->filenum, 0);
            expression(c, &r->filename, 0);
            expression(c, &r->reclen, 1);
            symbol(c, &r->read_only);
            symbol(c, &r->type);
            require(r->type == randomSYM ? r->reclen && (!r->read_only || r->read_only == read_onlySYM)
                    : !r->reclen && !r->read_only && (r->type == readSYM ||
                      r->type == writeSYM || r->type == appendSYM), "invalid OPEN mode");
            break;
        }
        case printSYM:
            print_items(c, &v->printrec);
            break;
        case readSYM:
            pair(c, &v->readrec.modifier, FILE_ARGS, 1);
            expressions(c, &v->readrec.lvalroot, TARGETS);
            break;
        case writeSYM:
            args = &v->writerec.twoexp;
            pair(c, &args, FILE_ARGS, 0);
            expressions(c, &v->writerec.exproot, ARGUMENTS);
            break;
        case whenSYM: {
            ITEMS(when_list, item, v->whenroot, SQ_EXP) {
                expression(c, &item->exp, 0);
                symbol(c, &item->op);
                int op = item->op;
                require(op == eqlSYM || op == neqSYM || op == lssSYM || op == leqSYM ||
                        op == gtrSYM || op == geqSYM || op == inSYM, "invalid WHEN operator");
            }
            require(v->whenroot != NULL, "empty WHEN");
            break;
        }
        case becomesSYM: {
            ITEMS(assign_list, item, v->assignroot, SQ_EXP) {
                expression(c, &item->lval, 0);
                lvalue(item->lval);
                symbol(c, &item->op);
                require(item->op == becomesSYM || item->op == becplusSYM ||
                        item->op == becminusSYM, "invalid assignment operator");
                expression(c, &item->exp, 0);
            }
            require(v->assignroot != NULL, "empty assignment");
            break;
        }
        default:
            run_error(SQASH_ERR, "Invalid SAVE statement %d", cmd);
    }
}

/* Reserve one byte for the common case. If a record needs a longer
 * prefix, shift just that record, never the preceding program. */
PRIVATE void finish_line(struct codec *c, size_t at) {
    unsigned char prefix[10];
    size_t length = c->buf.size - at - 1;
    size_t width = varint(prefix, length);
    if (width > 1) {
        put(c, prefix, width - 1);
        memmove(c->buf.data + at + width, c->buf.data + at + 1, length);
    }
    memcpy(c->buf.data + at, prefix, width);
}

PUBLIC struct source_blob source_encode(struct mem_pool *scratch, struct comal_line *root,
                                        int obfuscate) {
    struct codec c = {.writing = 1, .scratch = scratch, .obfuscate = obfuscate};
    long previous = 0;
    size_t count = 0;

    /* Build the line stream first to discover the dictionary in source order. */
    for (struct comal_line *line = root; line; line = line->ld->next) {
        struct comal_line_data *ld = line->ld;
        require(ld->lineno >= 0 && (!count || ld->lineno > previous), "line order");
        put_num(&c, ld->lineno - previous);
        previous = ld->lineno;
        size_t at = c.buf.size;
        put_num(&c, 0);
        put_num(&c, 2 * source_wire_sym(line->cmd) + !!ld->rem);
        if (ld->rem)
            string(&c, &ld->rem, SQ_REM);
        statement(&c, line);
        finish_line(&c, at);
        count++;
    }
    struct source_blob lines = c.buf;
    c.buf = (struct source_blob){0};
    c.capacity = 0;
    put(&c, SOURCE_MAGIC, 4);
    put_num(&c, 0);
    put_names(&c);
    put_num(&c, count);
    put(&c, lines.data, lines.size);
    put_le(&c, checksum(c.buf.data, c.buf.size), 4);
    return c.buf;
}

PRIVATE void control(struct codec *c, const char *expected) {
    size_t len;
    const char *s = text(c, SQ_CONTROL, MAX_LINELEN, &len);
    require(strlen(expected) == len && !memcmp(s, expected, len), "incompatible SqAsH header");
}

PRIVATE void legacy_lines(struct codec *c, struct comal_line **tail) {
    require(!memcmp(take(c, 5), SQ_MARKER, 5), "unknown signature");
    if (*take(c, 1) != HOST_OS_CODE)
        run_error(SQASH_ERR, "Load this SqAsH file on its original OS and SAVE as OCS1");
    control(c, HOST_OS);
    require(native_int(c) == SQ_VERSION, "unsupported SqAsH version");
    /* Both released headers occur with the same native layout. Verify
     * that the trailer matches the particular header we read. */
    size_t len;
    const char *label = text(c, SQ_CONTROL, MAX_LINELEN, &len);
    require(!strcmp(label, SQ_COPYRIGHT_MSG) || !strcmp(label, SQ_PREVIOUS_MSG),
            "unknown SqAsH header");
    long previous = -1;
    while (peek(c) == SQ_LINE) {
        c->pos++;
        struct comal_line *line = GETCORE_PRIVATE(c->pool, struct comal_line);
        line->cmd = native_int(c);
        expect(c, SQ_LD);
        line->ld = GETCORE_PRIVATE(c->pool, struct comal_line_data);
        line->ld->lineno = native_long(c);
        require(line->ld->lineno > previous, "line order");
        previous = line->ld->lineno;
        if (peek(c) == SQ_EMPTYSTRING)
            c->pos++;
        else
            string(c, &line->ld->rem, SQ_REM);
        statement(c, line);
        *tail = line;
        tail = &line->ld->next;
    }
    control(c, label);
}

PRIVATE void compact_lines(struct codec *c, struct comal_line **tail) {
    require(c->buf.size >= 11, "truncated OCS1 header");
    c->buf.size -= 4;
    require(checksum(c->buf.data, c->buf.size) == get_le(c->buf.data + c->buf.size, 4),
            "OCS1 checksum mismatch");
    c->pos = 4;
    require(*take(c, 1) == 0, "unsupported OCS1 flags");
    size_t names = (size_t)get_num(c, c->buf.size);
    for (size_t i = 1; i <= names; i++)
        require(read_name(c) == i, "duplicate identifier");
    size_t count = (size_t)get_num(c, c->buf.size);
    long number = 0;
    for (size_t i = 0; i < count; i++) {
        long delta = (long)get_num(c, LONG_MAX - number);
        require(!i || delta, "duplicate line number");
        number += delta;
        size_t length = (size_t)get_num(c, c->buf.size);
        size_t end = c->buf.size;
        require(length <= end - c->pos, "truncated line");
        c->buf.size = c->pos + length;
        unsigned tag = (unsigned)get_num(c, UINT_MAX);
        struct comal_line *line = GETCORE_PRIVATE(c->pool, struct comal_line);
        line->cmd = source_read_sym(tag >> 1);
        line->ld = GETCORE_PRIVATE(c->pool, struct comal_line_data);
        line->ld->lineno = number;
        if (tag & 1)
            string(c, &line->ld->rem, SQ_REM);
        statement(c, line);
        require(c->pos == c->buf.size, "trailing bytes in line");
        c->buf.size = end;
        *tail = line;
        tail = &line->ld->next;
    }
}

PUBLIC void source_decode(struct saved_program *program, struct mem_pool *scratch,
                          struct source_blob file) {
    struct codec c = {.pool = program->pool, .scratch = scratch, .buf = file};
    if (file.size >= 4 && !memcmp(file.data, SOURCE_MAGIC, 4))
        compact_lines(&c, &program->root);
    else if (file.size >= 5 && !memcmp(file.data, SQ_MARKER, 5)) {
        c.legacy = program->legacy = 1;
        legacy_lines(&c, &program->root);
    } else if (file.size >= 4 && !memcmp(file.data, "OCB1", 4))
        run_error(SQASH_ERR, "Compiled program: use CLOAD or CRUN");
    else
        run_error(SQASH_ERR, "Not an OpenComal SAVE file");

    require(c.pos == c.buf.size, "trailing bytes");
    require(c.used == c.count, "unused identifiers");
    for (size_t i = 1; i <= c.count; i++) {
        struct id_rec *id = id_search(c.names[i].text);
        for (struct use *u = c.names[i].uses; u; u = u->next)
            *u->slot = id;
    }
}

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal own string routines */

#include "pdcglob.h"
#include "pdcstr.h"
#include "pdcexec.h"

/* Both the string and the pool allocator add a header to the payload. */
#define MAX_STRING_LEN (MEM_MAX_PAYLOAD - (long) sizeof(struct string))

PUBLIC long str_size(long len) {
    if (len < 0 || len > MAX_STRING_LEN)
        run_error(MEM_ERR, "Invalid string length");
    return (long) sizeof(struct string) + len;
}

PUBLIC long my_strlen(char *s) {
    long l = 0;

    while (*s) {
        s++;
        l++;
    }

    return l;
}


PUBLIC char *my_strcpy(char *s1, char *s2) {
    char HUGE_POINTER *w1 = s1;
    char HUGE_POINTER *w2 = s2;

    while (*w2) {
        *w1 = *w2;
        w1++;
        w2++;
    }

    *w1 = '\0';

    return s1;
}

PRIVATE char *my_strncpy(char *s1, char *s2, long n) {
    char HUGE_POINTER *w1 = s1;
    char HUGE_POINTER *w2 = s2;

    while (*w2 && n) {
        *w1 = *w2;
        w1++;
        w2++;
        n--;
    }

    *w1 = '\0';

    return s1;
}


PUBLIC char *my_strdup(int pool, char *s) {
    char *t = (char *) mem_alloc(pool, my_strlen(s) + 1);

    return my_strcpy(t, s);
}


PUBLIC int str_cmp(struct string *s1, struct string *s2) {
    char HUGE_POINTER *w1 = s1->s;
    char HUGE_POINTER *w2 = s2->s;

    while (*w1 && *w2 && *w1 == *w2)
        w1++, w2++;

    return *w1 - *w2;
}


PUBLIC struct string *str_make(int pool, char *s, int free) {
    long l = my_strlen(s);
    struct string *work = STR_ALLOC(pool, l);

    work->len = l;
    my_strcpy(work->s, s);

    if (free) sys_free(s);

    return work;
}

PUBLIC struct string *str_make2(int pool, long len) {
    struct string *work = STR_ALLOC(pool, len);
    char *s;

    work->len = len;

    for (s = work->s; len; --len, s++) *s = ' ';
    *s = '\0';

    return work;
}

PUBLIC struct string *str_make3(int pool, long len) {
    struct string *work = STR_ALLOC(pool, len);

    work->len = len;

    return work;
}


PUBLIC struct string *str_char(unsigned char ch) {
    struct string *result = str_make3(RUN_POOL, 1);
    result->s[0] = (char) ch;
    result->s[1] = '\0';
    return result;
}

PUBLIC struct string *str_concat(struct string *a, struct string *b) {
    struct string *r;
    if (b->len > MAX_STRING_LEN - a->len)
        run_error(MEM_ERR, "Invalid string length");
    r = str_make3(RUN_POOL, a->len + b->len);
    memcpy(r->s, a->s, a->len);
    memcpy(r->s + a->len, b->s, b->len);
    r->s[r->len] = '\0';
    return r;
}

PUBLIC struct string *str_repeat(struct string *s, long count) {
    struct string *r;
    long pos;
    if (count < 0)
        run_error(TYPE_ERR, "String repeat count must be >= 0");
    if (s->len && count > MAX_STRING_LEN / s->len)
        run_error(MEM_ERR, "Invalid string length");
    r = str_make3(RUN_POOL, s->len * count);
    for (pos = 0; pos < r->len; pos += s->len)
        memcpy(r->s + pos, s->s, s->len);
    r->s[r->len] = '\0';
    return r;
}


PUBLIC long str_search(struct string *needle, struct string *haystack) {
    char HUGE_POINTER *s = haystack->s;
    char HUGE_POINTER *h = s;
    char HUGE_POINTER *n = needle->s;
    char HUGE_POINTER *wn;
    char HUGE_POINTER *wh;
    long hlen = haystack->len;
    long nlen = needle->len;
    long hpos = 0;

    if (nlen == 0) return 1L;

    while (hpos < hlen) {
        if (*h == *n) {
            wn = n;
            wh = h;

            while (*wn == *wh && (wn - n) < nlen)
                wn++, wh++;

            if ((wn - n) == nlen)
                return h - s + 1;
        }

        h++;
        hpos++;
    }

    return 0L;
}


PUBLIC struct string *str_cpy(struct string *s1, struct string *s2) {
    s1->len = s2->len;
    my_strcpy(s1->s, s2->s);

    return s1;
}

PUBLIC struct string *str_ncpy(struct string *s1, struct string *s2, long n) {
    long len = (n < s2->len) ? n : s2->len;

    s1->len = len;
    my_strncpy(s1->s, s2->s, n);

    return s1;
}

PRIVATE void normalize_bounds(long len, long *from, long *to) {
    if (*from < 0)
        *from += len + 1;
    if (*to < 0)
        *to += len + 1;
    if (*from > *to)
        run_error(SUBSTR_ERR, "Substring specifier incorrect (from>to)");
    if (*from < 1)
        run_error(SUBSTR_ERR, "Substring specifier start < 1");
}

PUBLIC void str_read_bounds(struct string *s, long *from, long *to) {
    normalize_bounds(s->len, from, to);
    if (*to > s->len)
        run_error(SUBSTR_ERR, "Substring specifier end > string length");
}

PUBLIC struct string *str_slice(struct string *s, long from, long to) {
    struct string *result = str_make3(RUN_POOL, to - from + 1);
    my_strncpy(result->s, s->s + (from - 1), result->len);
    return result;
}

PUBLIC struct string *str_dup(int pool, struct string *s) {
    struct string *work = STR_ALLOC(pool, s->len);

    str_cpy(work, s);

    return work;
}


PUBLIC struct string *str_maxdup(int pool, struct string *s, long max) {
    struct string *work;
    long len = (max < s->len) ? max : s->len;

    work = STR_ALLOC(pool, len);
    str_ncpy(work, s, len);

    return work;
}

PRIVATE void str_extend(int pool, struct string **s, long newlen) {
    struct string *work;
    char HUGE_POINTER *t;
    long i;
    long oldlen;

    if ((*s) && (*s)->len >= newlen) return;

    work = STR_ALLOC(pool, newlen);

    if (*s) {
        oldlen = (*s)->len;
        my_strcpy(work->s, (*s)->s);
        mem_free(*s);
    } else {
        oldlen = 0;
        work->s[0] = '\0';
    }

    t = &work->s[oldlen];

    for (i = newlen - oldlen; i; --i) {
        *t = ' ';
        t++;
    }

    *t = 0;
    work->len = newlen;
    *s = work;
}

/* The source is a distinct, evaluated value. An uninitialized destination
 * behaves as an empty string. Pad a short replacement without truncating
 * any existing suffix. */
PUBLIC void str_store_slice(struct string **dest, struct string *src, long from, long to) {
    long length, copied;
    char *start;

    normalize_bounds(*dest ? (*dest)->len : 0, &from, &to);
    str_extend(RUN_POOL, dest, to);
    length = to - from + 1;
    start = (*dest)->s + (from - 1);
    /* A string read from a legacy file may have padding after its NUL. */
    for (copied = 0; copied < length && copied < src->len && src->s[copied]; copied++)
        start[copied] = src->s[copied];
    memset(start + copied, ' ', length - copied);
}

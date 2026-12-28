/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* String routines header file */

extern long my_strlen(char *s);

extern char *my_strdup(int pool, char *s);

extern char *my_strcpy(char *to, char *from);

extern int str_cmp(struct string *s1, struct string *s2);

extern struct string *str_make(int pool, char *s, int free);

extern struct string *str_make2(int pool, long len);

extern struct string *str_make3(int pool, long len);

extern struct string *str_char(unsigned char ch);

extern long str_size(long len);

extern struct string *str_concat(struct string *a, struct string *b);

extern struct string *str_repeat(struct string *s, long count);

extern long str_search(struct string *needle, struct string *haystack);

extern struct string *str_cpy(struct string *s1, struct string *s2);

/* Raw bounds default to 1 and -1. Reads validate both ends before
 * copying or looking up one character. Stores may extend the destination. */
extern void str_read_bounds(struct string *s, long *from, long *to);
extern struct string *str_slice(struct string *s, long from, long to);
extern void str_store_slice(struct string **dest, struct string *src, long from, long to);

extern struct string *str_dup(int pool, struct string *s);

extern struct string *str_maxdup(int pool, struct string *s, long n);

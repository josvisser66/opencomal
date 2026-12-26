/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

extern int scan_scan(struct seg_des *seg, char *errtxt,
                     struct comal_line **errline);

extern void prog_structure_scan(void);

extern int scan_nescessary(struct comal_line *line);

extern int assess_scan(struct comal_line *line);

extern struct comal_line *scan_find_routine(struct id_rec *id, int type,
                                             struct comal_line *curproc);

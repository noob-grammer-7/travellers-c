/*
 * staff.h - staff records (drivers, conductors and others).
 */
#ifndef STAFF_H
#define STAFF_H

#include "common.h"

void staff_menu(void);

/* shared with the staff assignment screens */
int  staff_find(int id, struct staff *out);
void staff_print_header(int row);
void staff_print_row(int row, const struct staff *s);

#endif

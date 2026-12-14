/* Staff records: drivers, conductors and anyone else. */
#ifndef STAFF_H
#define STAFF_H

#include "common.h"

void staff_menu(void);

/* the assignment screens use these too */
int  staff_find(int id, struct staff *out);
int  staff_age(const struct staff *s);
void staff_print_header(int row);
void staff_print_row(int row, const struct staff *s);

#endif

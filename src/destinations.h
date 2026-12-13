/*
 * destinations.h - the list of destinations, kept in DESTINATION_FILE.
 */
#ifndef DESTINATIONS_H
#define DESTINATIONS_H

#include "common.h"

/* one for each two-digit code, 01-99 */
#define MAX_DESTINATIONS 99

int destination_count(void);
const struct destination_record *destination_at(int index);
const struct destination_record *destination_by_code(const char *code);
const struct destination_record *destination_by_name(const char *name);
int destination_add(const char *name, const struct destination_record **out);
int destination_choose(const char *title, const struct destination_record **out);

#endif

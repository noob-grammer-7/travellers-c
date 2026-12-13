/*
 * trip.h - a trip is a destination, a date and a departure time.
 * Staff assignments, vehicle numbers and bookings are stored per trip.
 */
#ifndef TRIP_H
#define TRIP_H

#include "common.h"
#include "dates.h"

/* buffer sizes for trip_filename() and trip_describe() */
#define TRIP_FILENAME_SIZE    16
#define TRIP_DESCRIPTION_SIZE 48

/* the kinds of file kept for each trip */
#define TRIP_STAFF     'S'
#define TRIP_PASSENGER 'P'
#define TRIP_VEHICLE   'V'

struct trip {
	struct travel_date date;
	char dest[DEST_CODE_SIZE];  /* destination code, see destinations.h */
	char departure;             /* M (morning), D (day) or N (night) */
};

int  trip_prompt(struct trip *t);
int  trip_is_past(const struct trip *t);
void trip_filename(const struct trip *t, char kind, char *out);
void trip_describe(const struct trip *t, char *out);

#endif

/*
 * trip.h - a trip is a destination, a date and a departure time.
 * Staff assignments, vehicle numbers and bookings are stored per trip.
 */
#ifndef TRIP_H
#define TRIP_H

#include "dates.h"

/* length of a trip filename including the terminating '\0' */
#define TRIP_FILENAME_SIZE 9

/* the kinds of file kept for each trip */
#define TRIP_STAFF     'S'
#define TRIP_PASSENGER 'P'
#define TRIP_VEHICLE   'V'

struct trip {
	struct travel_date date;
	char dest;       /* D, H, M, I or T */
	char departure;  /* M (morning), D (day) or N (night) */
};

void trip_prompt(struct trip *t);
int  trip_is_past(const struct trip *t);
void trip_filename(const struct trip *t, char kind, char *out);
void trip_describe(const struct trip *t, char *out);
const char *destination_name(char code);

#endif

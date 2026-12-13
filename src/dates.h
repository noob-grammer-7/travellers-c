/*
 * dates.h - two-digit-year dates and today's date.
 */
#ifndef DATES_H
#define DATES_H

/* (named travel_date because Turbo C's dos.h already has a struct date) */
struct travel_date {
	int yy, mm, dd;
};

/* today's date, read from the system clock at start-up */
extern struct travel_date today;

int  date_is_valid(const struct travel_date *d);
int  date_compare(const struct travel_date *a, const struct travel_date *b);
void date_show_error(const struct travel_date *d);
void read_today(void);

#endif

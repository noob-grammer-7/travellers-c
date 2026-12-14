/* Dates, and today's date. */
#ifndef DATES_H
#define DATES_H

/* not called "date" because Turbo C's dos.h already has a struct date */
struct travel_date {
	int year, mm, dd;   /* year in full, e.g. 2026 */
};

/*
 * Trip files are named with the last two digits of the year (see
 * trip_filename()), so trips have to fall within one century.
 */
#define FIRST_YEAR 2000
#define LAST_YEAR  2099

/* today's date, read from the system clock at start-up */
extern struct travel_date today;

int  date_is_valid(const struct travel_date *d);
int  date_compare(const struct travel_date *a, const struct travel_date *b);
void date_show_error(const struct travel_date *d);
void read_today(void);
int  current_year(void);

#endif

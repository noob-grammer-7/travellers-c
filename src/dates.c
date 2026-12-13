/*
 * dates.c - date validation and today's date, read from the system clock.
 */
#include <time.h>

#include "dates.h"
#include "ui.h"

struct travel_date today;

static int days_in_month(int yy, int mm)
{
	static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

	if (mm == 2 && yy % 4 == 0)
		return 29;
	return days[mm - 1];
}

int date_is_valid(const struct travel_date *d)
{
	return d->yy >= 0 && d->yy <= 99 &&
	       d->mm >= 1 && d->mm <= 12 &&
	       d->dd >= 1 && d->dd <= days_in_month(d->yy, d->mm);
}

/* returns <0 if a is before b, 0 if equal, >0 if a is after b */
int date_compare(const struct travel_date *a, const struct travel_date *b)
{
	if (a->yy != b->yy)
		return a->yy - b->yy;
	if (a->mm != b->mm)
		return a->mm - b->mm;
	return a->dd - b->dd;
}

/* explains which part of an invalid date is wrong */
void date_show_error(const struct travel_date *d)
{
	if (d->yy < 0 || d->yy > 99)
		show_error("Mistake in entering year");
	else if (d->mm < 1 || d->mm > 12)
		show_error("Mistake in entering month");
	else
		show_error("Mistake in entering date");
}

/* sets today from the computer's date; years are kept as two digits */
void read_today(void)
{
	time_t now = time(NULL);
	struct tm *local = localtime(&now);

	today.yy = (local->tm_year + 1900) % 100;
	today.mm = local->tm_mon + 1;
	today.dd = local->tm_mday;
}

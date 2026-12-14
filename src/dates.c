/* Checking dates and reading today's date from the system clock. */
#include <time.h>

#include "dates.h"
#include "ui.h"

struct travel_date today;

static int is_leap_year(int year)
{
	return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int days_in_month(int year, int mm)
{
	static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

	if (mm == 2 && is_leap_year(year))
		return 29;
	return days[mm - 1];
}

static int year_is_valid(int year)
{
	return year >= FIRST_YEAR && year <= LAST_YEAR;
}

int date_is_valid(const struct travel_date *d)
{
	return year_is_valid(d->year) &&
	       d->mm >= 1 && d->mm <= 12 &&
	       d->dd >= 1 && d->dd <= days_in_month(d->year, d->mm);
}

/* returns <0 if a is before b, 0 if equal, >0 if a is after b */
int date_compare(const struct travel_date *a, const struct travel_date *b)
{
	if (a->year != b->year)
		return a->year - b->year;
	if (a->mm != b->mm)
		return a->mm - b->mm;
	return a->dd - b->dd;
}

/* says which part of a bad date is wrong */
void date_show_error(const struct travel_date *d)
{
	if (!year_is_valid(d->year))
		show_error("Year must be 2000 to 2099");
	else if (d->mm < 1 || d->mm > 12)
		show_error("Mistake in entering month");
	else
		show_error("Mistake in entering date");
}

/* the full year, e.g. 2026 */
int current_year(void)
{
	return today.year;
}

void read_today(void)
{
	time_t now = time(NULL);
	struct tm *local = localtime(&now);

	/* if the clock can't be read, today stays all zeros and no trip counts as past */
	if (local == NULL)
		return;
	today.year = local->tm_year + 1900;
	today.mm = local->tm_mon + 1;
	today.dd = local->tm_mday;
}

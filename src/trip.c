/*
 * trip.c - asking for a trip and building its data filenames.
 */
#include "trip.h"
#include "destinations.h"
#include "ui.h"

static const char *departure_name(char code)
{
	switch (code) {
	case 'M': return "Morning";
	case 'D': return "Day";
	default:  return "Night";
	}
}

static const char *destination_name(const char *code)
{
	const struct destination_record *d = destination_by_code(code);
	return d != NULL ? title_case(d->name) : "Unknown";
}

static void ask_date(struct trip *t)
{
	for (;;) {
		layout_main();
		draw_error_box();

		gotoxy(29, 14);
		printf("Destination : %s", destination_name(t->dest));
		text_at(29, 16, "Year        : ");
		text_at(29, 17, "Month       : ");
		text_at(29, 18, "Date        : ");

		t->date.yy = read_number(44, 16, "");
		t->date.mm = read_number(44, 17, "");
		t->date.dd = read_number(44, 18, "");

		if (date_is_valid(&t->date))
			return;
		date_show_error(&t->date);
	}
}

static void ask_departure(struct trip *t)
{
	char typed[2];

	for (;;) {
		layout_main();
		read_word(14, 16, "Enter departure time [Morning/Day/Night] [M/D/N] : ", typed, sizeof typed);
		t->departure = (char)toupper((unsigned char)typed[0]);
		if (t->departure == 'M' || t->departure == 'D' || t->departure == 'N')
			return;
		text_at(30, 18, "Please enter M, D or N.");
		wait_status("Press any key to try again.");
	}
}

/* asks for the destination, date and departure time; returns 0 if cancelled */
int trip_prompt(struct trip *t)
{
	const struct destination_record *d;

	if (!destination_choose("Choose a destination", &d))
		return 0;
	strcpy(t->dest, d->code);
	ask_date(t);
	ask_departure(t);
	return 1;
}

int trip_is_past(const struct trip *t)
{
	return date_compare(&t->date, &today) < 0;
}

/*
 * Builds the filename of one of the trip's files, all in lowercase: year,
 * month letter (a = January ... l = December), day, kind, destination
 * code and departure code, e.g. 25f01p07m.dat. The vehicle number is
 * plain text, so its file ends in .txt; the others hold records and end
 * in .dat.
 */
void trip_filename(const struct trip *t, char kind, char *out)
{
	sprintf(out, "%02d%c%02d%c%s%c%s", t->date.yy, 'a' + t->date.mm - 1, t->date.dd,
	        tolower((unsigned char)kind), t->dest, tolower((unsigned char)t->departure),
	        kind == TRIP_VEHICLE ? ".txt" : ".dat");
}

/* e.g. "Pokhara  25-06-01  Morning" */
void trip_describe(const struct trip *t, char *out)
{
	sprintf(out, "%s  %02d-%02d-%02d  %s", destination_name(t->dest),
	        t->date.yy, t->date.mm, t->date.dd, departure_name(t->departure));
}

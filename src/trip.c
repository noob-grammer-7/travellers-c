/* Asking the user for a trip and naming the trip's data files. */
#include <dir.h>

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

/* returns 0 if Esc was pressed */
static int ask_date(struct trip *t)
{
	for (;;) {
		layout_main();
		draw_error_box();

		gotoxy(29, 14);
		printf("Destination : %s", destination_name(t->dest));
		text_at(29, 16, "Year (YYYY) : ");
		text_at(29, 17, "Month       : ");
		text_at(29, 18, "Date        : ");

		t->date.year = read_number(44, 16, "");
		t->date.mm = read_number(44, 17, "");
		t->date.dd = read_number(44, 18, "");

		if (input_cancelled())
			return 0;
		if (date_is_valid(&t->date))
			return 1;
		date_show_error(&t->date);
	}
}

/* returns 0 if Esc was pressed */
static int ask_departure(struct trip *t)
{
	char typed[2];

	for (;;) {
		layout_main();
		read_word(14, 16, "Enter departure time [Morning/Day/Night] [M/D/N] : ", typed, sizeof typed);
		if (input_cancelled())
			return 0;
		t->departure = (char)toupper((unsigned char)typed[0]);
		if (t->departure == 'M' || t->departure == 'D' || t->departure == 'N')
			return 1;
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
	return ask_date(t) && ask_departure(t);
}

int trip_is_past(const struct trip *t)
{
	return date_compare(&t->date, &today) < 0;
}

/*
 * The name is the year's last two digits, month letter (a = January ... l = December), day,
 * kind of file, destination code and departure, all lowercase. So the
 * bookings for 1 June 2025, destination 07, morning, are in 25f01p07m.dat.
 * The vehicle file is plain text and ends in .txt instead.
 *
 * Bookings files live in BOOKINGS_FOLDER, which is made the first time
 * it's needed. Older versions kept them next to the program, so one found
 * there is moved into the folder.
 */
void trip_filename(const struct trip *t, char kind, char *out)
{
	char name[TRIP_FILENAME_SIZE];
	FILE *fp;

	sprintf(name, "%02d%c%02d%c%s%c%s", t->date.year % 100, 'a' + t->date.mm - 1, t->date.dd,
	        tolower((unsigned char)kind), t->dest, tolower((unsigned char)t->departure),
	        kind == TRIP_VEHICLE ? ".txt" : ".dat");
	if (kind != TRIP_PASSENGER) {
		strcpy(out, name);
		return;
	}

	mkdir(BOOKINGS_FOLDER);   /* fails harmlessly once it exists */
	sprintf(out, "%s/%s", BOOKINGS_FOLDER, name);

	fp = fopen(out, "rb");
	if (fp != NULL)
		fclose(fp);
	else
		rename(name, out);    /* does nothing if there is no old file */
}

/* e.g. "Pokhara  2025-06-01  Morning" */
void trip_describe(const struct trip *t, char *out)
{
	sprintf(out, "%s  %04d-%02d-%02d  %s", destination_name(t->dest),
	        t->date.year, t->date.mm, t->date.dd, departure_name(t->departure));
}

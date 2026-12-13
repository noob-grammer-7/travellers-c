/*
 * trip.c - asking for a trip and building its data filenames.
 */
#include "trip.h"
#include "ui.h"

struct destination {
	char code;
	const char *key;    /* what the user types (case is ignored) */
	const char *name;   /* how it is displayed */
};

static const struct destination destinations[] = {
	{ 'D', "DAMAK",    "Damak"    },
	{ 'H', "HAIBUNG",  "Haibung"  },
	{ 'M', "MELAMCHI", "Melamchi" },
	{ 'I', "ITAHARI",  "Itahari"  },
	{ 'T', "TIBENI",   "Tibeni"   }
};

#define DESTINATION_COUNT (int)(sizeof destinations / sizeof destinations[0])

/* returns the destination's code, or 0 if the name is not known */
static char destination_code(const char *typed)
{
	int k;

	for (k = 0; k < DESTINATION_COUNT; k++)
		if (strcmp(typed, destinations[k].key) == 0)
			return destinations[k].code;
	return 0;
}

const char *destination_name(char code)
{
	int k;

	for (k = 0; k < DESTINATION_COUNT; k++)
		if (destinations[k].code == code)
			return destinations[k].name;
	return "Unknown";
}

static const char *departure_name(char code)
{
	switch (code) {
	case 'M': return "Morning";
	case 'D': return "Day";
	default:  return "Night";
	}
}

static void ask_destination_and_date(struct trip *t)
{
	char typed[40];

	for (;;) {
		layout_main();
		draw_error_box();

		text_at(29, 15, "Destination : ");
		text_at(29, 16, "Year        : ");
		text_at(29, 17, "Month       : ");
		text_at(29, 18, "Date        : ");
		text_at(13, 25, "Destinations: Damak, Haibung, Melamchi, Itahari, Tibeni");

		read_word(44, 15, "", typed, sizeof typed);
		strupr(typed);
		t->date.yy = read_number(44, 16, "");
		t->date.mm = read_number(44, 17, "");
		t->date.dd = read_number(44, 18, "");

		t->dest = destination_code(typed);
		if (t->dest == 0)
			show_error("Unknown destination");
		else if (!date_is_valid(&t->date))
			date_show_error(&t->date);
		else
			return;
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
		message_wait(30, 18, "Please enter M, D or N.");
	}
}

/* asks for the destination, date and departure time of a trip */
void trip_prompt(struct trip *t)
{
	ask_destination_and_date(t);
	ask_departure(t);
}

int trip_is_past(const struct trip *t)
{
	return date_compare(&t->date, &today) < 0;
}

/*
 * Builds the 8-character filename of one of the trip's files:
 * year, month letter (A = January ... L = December), day, kind,
 * destination code and departure code, e.g. 25F01PDM.
 */
void trip_filename(const struct trip *t, char kind, char *out)
{
	sprintf(out, "%02d%c%02d%c%c%c", t->date.yy, 'A' + t->date.mm - 1, t->date.dd,
	        kind, t->dest, t->departure);
}

/* e.g. "Damak  25-06-01  Morning" (out needs 40 characters) */
void trip_describe(const struct trip *t, char *out)
{
	sprintf(out, "%s  %02d-%02d-%02d  %s", destination_name(t->dest),
	        t->date.yy, t->date.mm, t->date.dd, departure_name(t->departure));
}

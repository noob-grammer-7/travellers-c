/*
 * Booking, cancelling and listing tickets. A trip's bookings go in its
 * TRIP_PASSENGER file, one struct passenger each, strings in lowercase
 * (so the side is saved as "a" or "b").
 */
#include "booking.h"
#include "destinations.h"
#include "seatmap.h"
#include "trip.h"
#include "ui.h"

#define ROWS_PER_PAGE 22

/*
 * The booking form sits on the left half of the screen, with typing
 * starting at column FORM_COL + 14. A name longer than NAME_WIDTH would
 * run over the divider into the seat map.
 */
#define FORM_COL   4
#define NAME_WIDTH 21

/* side is 'A' or 'B'; compares it with a saved "a"/"b" */
static int same_side(const struct passenger *p, char side)
{
	return toupper((unsigned char)p->side[0]) == side;
}

static int seat_is_booked(const char *file, int seat, char side)
{
	FILE *fp = fopen(file, "rb");
	struct passenger p;
	int booked = 0;

	if (fp == NULL)
		return 0;
	while (!booked && fread(&p, sizeof p, 1, fp) == 1)
		booked = p.seat == seat && same_side(&p, side);
	fclose(fp);
	return booked;
}

/*
 * Copies every other booking into a temporary file that then replaces the
 * trip's file. Returns 1 if the seat was booked. When the last ticket goes,
 * the file goes too, so the trip reads as having no bookings.
 */
static int remove_booking(const char *file, int seat, char side)
{
	FILE *in, *out;
	struct passenger p;
	int found = 0, kept = 0;

	in = fopen(file, "rb");
	if (in == NULL)
		return 0;
	out = fopen(CANCEL_TEMP_FILE, "wb");
	if (out == NULL) {
		fclose(in);
		return 0;
	}

	while (fread(&p, sizeof p, 1, in) == 1) {
		if (!found && p.seat == seat && same_side(&p, side))
			found = 1;
		else {
			fwrite(&p, sizeof p, 1, out);
			kept++;
		}
	}
	fclose(in);
	fclose(out);

	if (found) {
		remove(file);
		if (kept > 0)
			rename(CANCEL_TEMP_FILE, file);
		else
			remove(CANCEL_TEMP_FILE);
	} else
		remove(CANCEL_TEMP_FILE);
	return found;
}

static void passenger_page_header(const char *description)
{
	blank_screen();
	text_at(18, 2, description);
	gotoxy(18, 3);
	printf("%-6s%-6s%s", "Seat", "Side", "Name");
}

void view_passengers(void)
{
	struct trip t;
	struct passenger p;
	char file[TRIP_FILENAME_SIZE], description[TRIP_DESCRIPTION_SIZE];
	char name[sizeof p.name1 + sizeof p.name2];
	FILE *fp;
	int shown = 0;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_PASSENGER, file);
	trip_describe(&t, description);

	fp = fopen(file, "rb");
	if (fp == NULL) {
		layout_main();
		message_wait(20, 18, "No ticket has been booked for this trip.");
		return;
	}

	passenger_page_header(description);
	while (fread(&p, sizeof p, 1, fp) == 1) {
		if (shown > 0 && shown % ROWS_PER_PAGE == 0) {
			wait_for_more();
			passenger_page_header(description);
		}
		sprintf(name, "%s %s", p.name1, p.name2);
		squeeze_spaces(name);
		gotoxy(18, 5 + shown % ROWS_PER_PAGE);
		printf("%-6d%-6s%s", p.seat, upper_case(p.side), title_case(name));
		shown++;
	}
	fclose(fp);
	press_any_key();
}

/* logo on the left half, seat map on the right */
static void draw_booking_screen(const char *file)
{
	blank_screen();
	line(CX, 0, CX, STATUS_TOP);
	draw_logo_small();
	draw_seat_map(CX + 70, 300, file);
	draw_legend_box(CX + 40, CY + 155, 20, GREEN, "Available");
	draw_legend_box(CX + 168, CY + 155, 20, RED, "Reserved");
}

void book_ticket(void)
{
	struct trip t;
	struct passenger p;
	const struct destination_record *d;
	char file[TRIP_FILENAME_SIZE], side;
	FILE *fp;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_PASSENGER, file);

	if (trip_is_past(&t)) {
		draw_booking_screen(file);
		outtextxy(40, CY + 60, "Sorry! you can not book");
		outtextxy(40, CY + 80, "a ticket for a past date.");
		press_any_key();
		return;
	}

	do {
		draw_booking_screen(file);
		memset(&p, 0, sizeof p);

		p.seat = read_number(FORM_COL, 15, "Seat number : ");
		read_word(FORM_COL, 16, "Side [A/B]  : ", p.side, sizeof p.side);
		if (input_cancelled())
			return;
		to_lower(p.side);
		side = (char)toupper((unsigned char)p.side[0]);

		if (!seat_is_valid(side, p.seat))
			text_at(FORM_COL, 20, "Invalid seat number or side.");
		else if (seat_is_booked(file, p.seat, side))
			text_at(FORM_COL, 20, "Sorry! seat is already booked.");
		else {
			read_name(FORM_COL, 17, "Name        : ", p.name1, p.name2, sizeof p.name1, NAME_WIDTH);
			if (input_cancelled())
				return;
			to_lower(p.name1);
			to_lower(p.name2);
			/* the passenger goes where the trip goes, so dtn is just a copy of it */
			if ((d = destination_by_code(t.dest)) != NULL)
				strcpy(p.dtn, d->name);

			fp = fopen(file, "ab");
			if (fp == NULL)
				text_at(FORM_COL, 20, "Unable to save the ticket.");
			else {
				fwrite(&p, sizeof p, 1, fp);
				fclose(fp);
				draw_booking_screen(file);   /* redraw so the new seat turns red */
				text_at(FORM_COL, 20, "Ticket booked :)");
			}
		}
	} while (ask_yes_no(FORM_COL, 22, "Book another ticket [y/n] ? "));
	press_any_key();
}

void cancel_ticket(void)
{
	struct trip t;
	char file[TRIP_FILENAME_SIZE], side[2];
	FILE *fp;
	int seat;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_PASSENGER, file);
	layout_main();

	if (trip_is_past(&t)) {
		message_wait(20, 18, "Ticket cannot be cancelled for a past date.");
		return;
	}
	fp = fopen(file, "rb");
	if (fp == NULL) {
		message_wait(20, 18, "No ticket has been booked for this trip.");
		return;
	}
	fclose(fp);

	seat = read_number(28, 15, "Seat Number : ");
	read_word(28, 16, "Side [A/B]  : ", side, sizeof side);
	if (input_cancelled())
		return;

	if (remove_booking(file, seat, (char)toupper((unsigned char)side[0])))
		message_wait(32, 20, "Ticket cancelled.");
	else
		message_wait(22, 20, "Sorry! this seat is not booked yet.");
}

void show_availability(void)
{
	struct trip t;
	char file[TRIP_FILENAME_SIZE], description[TRIP_DESCRIPTION_SIZE];
	int booked;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_PASSENGER, file);
	trip_describe(&t, description);

	layout_plain();
	text_at(40, 2, description);
	booked = draw_seat_map(CX - 210, 330, file);
	draw_legend_box(CX + 60, CY - 120, 30, GREEN, "Available");
	draw_legend_box(CX + 60, CY - 60, 30, RED, "Reserved");

	gotoxy(46, 18);
	if (booked == 0)
		printf("No ticket has been booked yet.");
	else
		printf("%d of %d seats booked.", booked, TOTAL_SEATS);
	press_any_key();
}

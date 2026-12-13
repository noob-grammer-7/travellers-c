/*
 * booking.c - booking, cancelling and listing passenger tickets.
 * Each trip's bookings are kept in its TRIP_PASSENGER file, with every
 * string in lowercase (the side is saved as "a" or "b").
 */
#include "booking.h"
#include "seatmap.h"
#include "trip.h"
#include "ui.h"

#define ROWS_PER_PAGE 22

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

/* removes the booking of one seat; returns 1 if it was booked */
static int remove_booking(const char *file, int seat, char side)
{
	FILE *in, *out;
	struct passenger p;
	int found = 0;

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
		else
			fwrite(&p, sizeof p, 1, out);
	}
	fclose(in);
	fclose(out);

	if (found) {
		remove(file);
		rename(CANCEL_TEMP_FILE, file);
	} else
		remove(CANCEL_TEMP_FILE);
	return found;
}

static void passenger_page_header(const char *description)
{
	blank_screen();
	text_at(18, 2, description);
	gotoxy(18, 3);
	printf("%-6s%-6s%-22s%s", "Seat", "Side", "Name", "Destination");
}

void view_passengers(void)
{
	struct trip t;
	struct passenger p;
	char file[TRIP_FILENAME_SIZE], description[TRIP_DESCRIPTION_SIZE];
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
		gotoxy(18, 5 + shown % ROWS_PER_PAGE);
		printf("%-6d%-6s%-10s %-11s%s", p.seat, upper_case(p.side), title_case(p.name1),
		       title_case(p.name2), title_case(p.dtn));
		shown++;
	}
	fclose(fp);
	press_any_key();
}

/* seat map on the right half, logo on the left half */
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

		p.seat = read_number(9, 15, "Seat number : ");
		read_word(9, 16, "Side [A/B]  : ", p.side, sizeof p.side);
		to_lower(p.side);
		side = (char)toupper((unsigned char)p.side[0]);

		if (!seat_is_valid(side, p.seat))
			text_at(9, 20, "Invalid seat number or side.");
		else if (seat_is_booked(file, p.seat, side))
			text_at(9, 20, "Sorry! seat is already booked.");
		else {
			read_name(9, 17, "Name        : ", p.name1, p.name2, sizeof p.name1);
			read_word(9, 18, "Destination : ", p.dtn, sizeof p.dtn);
			to_lower(p.name1);
			to_lower(p.name2);
			to_lower(p.dtn);

			fp = fopen(file, "ab");
			if (fp == NULL)
				text_at(9, 20, "Unable to save the ticket.");
			else {
				fwrite(&p, sizeof p, 1, fp);
				fclose(fp);
				draw_booking_screen(file);   /* show the seat as reserved */
				text_at(9, 20, "Ticket booked :)");
			}
		}
	} while (ask_yes_no(9, 22, "Book another ticket [y/n] ? "));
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

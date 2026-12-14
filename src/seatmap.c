/*
 * The seat map is six seats wide:
 *
 *   col:  0   1   2   3   4   5
 *                         B1  B2     side B is one row longer
 *         A1  A2          B3  B4
 *         ..  ..          ..  ..
 *         A15 A16         B17 B18
 *         A17 A18 A19 B19 B20 B21    rear row
 */
#include "seatmap.h"
#include "ui.h"

/* finds a seat's top-left corner; returns 0 if there's no such seat */
static int seat_position(char side, int seat, int left, int rear_top, int *x, int *y)
{
	int col, rows_above_rear;

	if (side == 'A' && seat >= 1 && seat <= SIDE_A_SEATS) {
		if (seat == SIDE_A_SEATS) {
			col = 2;
			rows_above_rear = 0;
		} else {
			col = (seat - 1) % 2;
			rows_above_rear = 8 - (seat - 1) / 2;
		}
	} else if (side == 'B' && seat >= 1 && seat <= SIDE_B_SEATS) {
		if (seat >= 19) {
			col = seat - 16;
			rows_above_rear = 0;
		} else {
			col = 4 + (seat - 1) % 2;
			rows_above_rear = 9 - (seat - 1) / 2;
		}
	} else
		return 0;

	*x = left + col * SEAT_SIZE;
	*y = rear_top - rows_above_rear * SEAT_SIZE;
	return 1;
}

int seat_is_valid(char side, int seat)
{
	int x, y;
	return seat_position(side, seat, 0, 0, &x, &y);
}

static int seat_count(char side)
{
	return side == 'A' ? SIDE_A_SEATS : SIDE_B_SEATS;
}

/* a negative colour draws just the outline */
static void draw_seat(char side, int seat, int left, int rear_top, int colour)
{
	int x, y;

	if (!seat_position(side, seat, left, rear_top, &x, &y))
		return;
	setcolor(WHITE);
	if (colour < 0)
		rectangle(x, y, x + SEAT_SIZE, y + SEAT_SIZE);
	else {
		setfillstyle(SOLID_FILL, colour);
		floodfill(x + SEAT_SIZE / 2, y + SEAT_SIZE / 2, WHITE);
	}
}

static void label_seat(char side, int seat, int left, int rear_top)
{
	char number[4];
	int x, y;

	if (!seat_position(side, seat, left, rear_top, &x, &y))
		return;
	sprintf(number, "%d", seat);
	setcolor(WHITE);
	outtextxy(x + (seat < 10 ? 11 : 7), y + 11, number);
}

/* booked seats are red and free ones green; returns how many are booked */
int draw_seat_map(int left, int rear_top, const char *booking_file)
{
	static const char sides[2] = { 'A', 'B' };
	struct passenger p;
	FILE *fp;
	int s, seat, booked = 0;

	setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
	for (s = 0; s < 2; s++)
		for (seat = 1; seat <= seat_count(sides[s]); seat++)
			draw_seat(sides[s], seat, left, rear_top, -1);

	for (s = 0; s < 2; s++)
		for (seat = 1; seat <= seat_count(sides[s]); seat++)
			draw_seat(sides[s], seat, left, rear_top, GREEN);

	fp = fopen(booking_file, "rb");
	if (fp != NULL) {
		while (fread(&p, sizeof p, 1, fp) == 1) {
			char side = (char)toupper((unsigned char)p.side[0]);   /* saved as a/b */

			if (seat_is_valid(side, p.seat)) {
				draw_seat(side, p.seat, left, rear_top, RED);
				booked++;
			}
		}
		fclose(fp);
	}

	/* numbers go on last, otherwise the flood fills would stop at them */
	for (s = 0; s < 2; s++)
		for (seat = 1; seat <= seat_count(sides[s]); seat++)
			label_seat(sides[s], seat, left, rear_top);

	setcolor(WHITE);
	/* just above the top seat of each side */
	outtextxy(left + 5, rear_top - 8 * SEAT_SIZE - 18, "Side A");
	outtextxy(left + 4 * SEAT_SIZE + 5, rear_top - 9 * SEAT_SIZE - 18, "Side B");
	return booked;
}

void draw_legend_box(int x, int y, int size, int colour, const char *label)
{
	setcolor(WHITE);
	rectangle(x, y, x + size, y + size);
	setfillstyle(SOLID_FILL, colour);
	floodfill(x + size / 2, y + size / 2, WHITE);
	outtextxy(x + size + 10, y + size / 2 - 4, label);
}

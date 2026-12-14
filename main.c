/*
 * Traveller's - bus ticket booking and staff management.
 *
 * Written for Turbo C / Turbo C++ 3.0 (DOS, 640x480 VGA graphics). All of
 * the program is in this one file; the sections below are, in order:
 * shared constants and records, screen and input helpers, dates,
 * destinations, trips, the seat map, the password and loading screen,
 * staff, staff assignment, bookings, ticket prices and the main menu.
 *
 * Every data file except the password file stores its text in lowercase;
 * text is formatted (Title Case or capitals) only when it is shown.
 */
#include <conio.h>
#include <ctype.h>
#include <dos.h>
#include <graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* folder holding EGAVGA.BGI and TRIP.CHR (the program's own folder is tried next) */
#define BGI_PATH "C:\\TURBOC3\\BGI"

/* ================================================================== */
/*
 * COMMON DEFINITIONS
 *
 * Constants and record layouts shared by every section.
 */

/*
 * Screen frame used by all layouts (640x480). The layouts are drawn
 * around (CX, CY); the strip below STATUS_TOP is the status bar, where
 * "Press any key to continue." and similar prompts appear.
 */
#define SCREEN_RIGHT  639
#define SCREEN_BOTTOM 479
#define CX            319
#define CY            200
#define STATUS_TOP    440
#define STATUS_ROW    29   /* text row inside the status bar */

/*
 * Data files, stored in the program's working folder. DOS allows at most
 * 8 characters plus a 3-character extension. Plain text files end in
 * .txt; the others hold binary records (.tmp while being rewritten).
 */
#define STAFF_FILE       "staff.dat"
#define STAFF_TEMP_FILE  "staff.tmp"
#define TICKET_FILE      "prices.dat"
#define CANCEL_TEMP_FILE "cancel.tmp"
#define PASSWORD_FILE    "password.dat"
#define DESTINATION_FILE "dest.txt"

/* bus layout: side A has seats 1-19, side B has seats 1-21 */
#define SIDE_A_SEATS 19
#define SIDE_B_SEATS 21
#define TOTAL_SEATS  (SIDE_A_SEATS + SIDE_B_SEATS)

/*
 * These records are saved to disk with fwrite(), so changing a field
 * would make existing data files unreadable.
 */
struct passenger {
	int seat;
	char name1[20], name2[20], dtn[40], side[2];
};

struct staff {
	int age, id;
	char fname[20], lname[20], bloodgroup[4], address[40], phno[15], profession[10];
};

/* the login password, stored scrambled (see the password section) */
#define CREDENTIAL_SIZE 40

struct credential {
	char password[CREDENTIAL_SIZE];
};

struct ticket {
	char location[20];   /* destination name, lowercase */
	int price;
};

/* code: two digits, 01-99, given in the order destinations are added */
#define DEST_CODE_SIZE 3
#define DEST_NAME_SIZE 20

struct destination_record {
	char code[DEST_CODE_SIZE];
	char name[DEST_NAME_SIZE];
};

/* a date with a two-digit year (dos.h already has a struct date) */
struct travel_date {
	int yy, mm, dd;
};

/*
 * A trip is a destination, a date and a departure time.
 * Staff assignments, vehicle numbers and bookings are stored per trip.
 */

/* buffer sizes for trip_filename() and trip_describe() */
#define TRIP_FILENAME_SIZE    16
#define TRIP_DESCRIPTION_SIZE 48

/* the kinds of file kept for each trip, used as the file extension */
#define TRIP_STAFF     ".stf"   /* assigned driver and conductor (binary) */
#define TRIP_PASSENGER ".pas"   /* bookings (binary) */
#define TRIP_VEHICLE   ".txt"   /* vehicle number (plain text) */

struct trip {
	struct travel_date date;
	char dest[DEST_CODE_SIZE];  /* destination code, see the destinations section */
	char departure;             /* M (morning), D (day) or N (night) */
};

/* destinations: one for each two-digit code, 01-99 */
#define MAX_DESTINATIONS 99

/* size of one seat on the seat map, in pixels */
#define SEAT_SIZE 30

/* ================================================================== */
/*
 * SCREEN AND INPUT
 *
 * Screen layouts, the status bar, letter case and keyboard input
 * (including the hidden password input).
 */

/* discards anything left on the input line after a read */
static void clear_input(void)
{
	fflush(stdin);
}

/* clears the screen and draws the white frame with its status bar */
void blank_screen(void)
{
	clrscr();
	cleardevice();
	setcolor(WHITE);
	setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
	rectangle(0, 0, SCREEN_RIGHT, SCREEN_BOTTOM);
	line(0, STATUS_TOP, SCREEN_RIGHT, STATUS_TOP);
}

static void draw_logo(void)
{
	setcolor(WHITE);
	settextstyle(TRIPLEX_FONT, HORIZ_DIR, 6);
	outtextxy(CX - 123, 87, "Traveller's");
	settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
	outtextxy(CX - 123, 144, "********              **********");
	outtextxy(CX - 50, 144, "Safe Journey");
}

/* standard screen: frame, green corner stripes and the logo */
void layout_main(void)
{
	blank_screen();
	line(0, 40, 40, 0);
	line(0, 80, 80, 0);
	line(0, 100, 100, 0);
	line(0, 140, 140, 0);
	setfillstyle(SOLID_FILL, GREEN);
	floodfill(5, 45, WHITE);
	floodfill(5, 105, WHITE);
	draw_logo();
}

/* frame with small corner stripes and no logo, for full-screen content */
void layout_plain(void)
{
	blank_screen();
	line(0, 20, 20, 0);
	line(0, 40, 40, 0);
	line(0, 60, 60, 0);
	line(0, 80, 80, 0);
	setfillstyle(SOLID_FILL, GREEN);
	floodfill(5, 25, WHITE);
	floodfill(5, 65, WHITE);
}

/* smaller logo for the left half of the booking screen */
void draw_logo_small(void)
{
	setcolor(WHITE);
	settextstyle(TRIPLEX_FONT, HORIZ_DIR, 4);
	outtextxy(CX - 235, CY - 85, "Traveller's");
	settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
	outtextxy(CX - 238, 150, "***             ****");
	outtextxy(CX - 210, 150, "Safe Journey");
}

/* three green dots under a menu */
void draw_dots(void)
{
	int dx;

	setcolor(WHITE);
	setfillstyle(SOLID_FILL, GREEN);
	for (dx = -30; dx <= 30; dx += 30) {
		circle(CX + dx, 380, 5);
		floodfill(CX + dx, 380, WHITE);
	}
}

/* box under input forms where validation errors appear */
void draw_error_box(void)
{
	setcolor(WHITE);
	rectangle(CX - 115, CY + 150, CX + 110, CY + 168);
}

void text_at(int col, int row, const char *text)
{
	gotoxy(col, row);
	printf("%s", text);
}

/* shows a prompt centred in the status bar and waits for a key */
void wait_status(const char *prompt)
{
	gotoxy(2, STATUS_ROW);
	printf("%78s", "");
	text_at(41 - (int)strlen(prompt) / 2, STATUS_ROW, prompt);
	getch();
	gotoxy(2, STATUS_ROW);
	printf("%78s", "");
}

/* used whenever a task is finished */
void press_any_key(void)
{
	wait_status("Press any key to continue.");
}

/* used between the pages of a long list */
void wait_for_more(void)
{
	wait_status("Press any key for more...");
}

/* shows an error inside the error box and waits for a key */
void show_error(const char *text)
{
	setcolor(RED);
	outtextxy(CX - (int)strlen(text) * 4, CY + 155, text);
	setcolor(WHITE);
	wait_status("Press any key to try again.");
}

/* shows the result of a task, then waits for a key */
void message_wait(int col, int row, const char *text)
{
	text_at(col, row, text);
	press_any_key();
}

void to_lower(char *s)
{
	for (; *s != '\0'; s++)
		*s = (char)tolower((unsigned char)*s);
}

#define CASE_BUFFERS     8
#define CASE_BUFFER_SIZE 64

static char *next_case_buffer(void)
{
	static char buffers[CASE_BUFFERS][CASE_BUFFER_SIZE];
	static int next = 0;

	next = (next + 1) % CASE_BUFFERS;
	return buffers[next];
}

/* "new road" -> "New Road" */
const char *title_case(const char *s)
{
	char *out = next_case_buffer();
	int k, new_word = 1;

	for (k = 0; s[k] != '\0' && k < CASE_BUFFER_SIZE - 1; k++) {
		out[k] = (char)(new_word ? toupper((unsigned char)s[k]) : tolower((unsigned char)s[k]));
		new_word = s[k] == ' ' || s[k] == '-';
	}
	out[k] = '\0';
	return out;
}

/* "ba 1 kha" -> "BA 1 KHA" */
const char *upper_case(const char *s)
{
	char *out = next_case_buffer();
	int k;

	for (k = 0; s[k] != '\0' && k < CASE_BUFFER_SIZE - 1; k++)
		out[k] = (char)toupper((unsigned char)s[k]);
	out[k] = '\0';
	return out;
}

/* reads a non-negative whole number; returns -1 if the input is not one */
int read_number(int col, int row, const char *label)
{
	int value;

	text_at(col, row, label);
	if (scanf("%d", &value) != 1 || value < 0)
		value = -1;
	clear_input();
	return value;
}

/* reads one word into buf (at most size - 1 characters) */
void read_word(int col, int row, const char *label, char *buf, int size)
{
	char format[32];

	sprintf(format, "%%%ds", size - 1);
	text_at(col, row, label);
	if (scanf(format, buf) != 1)
		buf[0] = '\0';
	clear_input();
}

/* reads a first and a last name typed on one line */
void read_name(int col, int row, const char *label, char *first, char *last, int size)
{
	char format[48];

	sprintf(format, "%%%ds %%%ds", size - 1, size - 1);
	text_at(col, row, label);
	first[0] = last[0] = '\0';
	scanf(format, first, last);
	clear_input();
}

/* reads a whole line, spaces included; trailing spaces are removed */
void read_text(int col, int row, const char *label, char *buf, int size)
{
	char format[32];
	int len;

	sprintf(format, " %%%d[^\n]", size - 1);
	text_at(col, row, label);
	if (scanf(format, buf) != 1)
		buf[0] = '\0';
	clear_input();

	len = (int)strlen(buf);
	while (len > 0 && buf[len - 1] == ' ')
		buf[--len] = '\0';
}

/*
 * Reads a password without showing it: each typed character appears as
 * '*'. Backspace removes the last character and Enter finishes. Spaces
 * and special keys (arrows, F1...) are ignored.
 */
void read_password(int col, int row, char *buf, int size)
{
	int len = 0, key;

	gotoxy(col, row);
	for (;;) {
		key = getch();
		if (key == 0 || key == 0xE0) {   /* special key: skip its second code */
			getch();
			continue;
		}
		if (key == '\r' || key == '\n')
			break;
		if (key == '\b') {
			if (len > 0) {
				len--;
				gotoxy(col + len, row);
				printf(" ");
				gotoxy(col + len, row);
			}
		} else if (len < size - 1 && isprint(key) && key != ' ') {
			buf[len++] = (char)key;
			printf("*");
		}
	}
	buf[len] = '\0';
}

int ask_yes_no(int col, int row, const char *question)
{
	text_at(col, row, question);
	return toupper(getche()) == 'Y';
}

/* ================================================================== */
/*
 * DATES
 *
 * Date validation and today's date, read from the system clock.
 */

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

/* ================================================================== */
/*
 * DESTINATIONS
 *
 * The list of destinations, kept in DESTINATION_FILE.
 *
 * The list starts empty: the admin adds every destination from the main
 * menu. The file is plain text with one destination per line, its
 * two-digit code then its name in lowercase, e.g. "01 pokhara".
 */

#define DEST_COLUMN_ROWS   18
#define DEST_PER_PAGE      (2 * DEST_COLUMN_ROWS)

static struct destination_record dest_list[MAX_DESTINATIONS];
static int dest_total = 0;
static int dest_loaded = 0;

static int same_name(const char *a, const char *b)
{
	while (*a && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
		a++;
		b++;
	}
	return toupper((unsigned char)*a) == toupper((unsigned char)*b);
}

/* trims extra spaces and lowercases: "  New  ROAD" -> "new road" */
static void tidy_name(const char *typed, char *out)
{
	int len = 0, new_word = 1;

	for (; *typed != '\0' && len < DEST_NAME_SIZE - 1; typed++) {
		if (*typed == ' ') {
			new_word = 1;
			continue;
		}
		if (new_word && len > 0)
			out[len++] = ' ';
		if (len < DEST_NAME_SIZE - 1)
			out[len++] = (char)tolower((unsigned char)*typed);
		new_word = 0;
	}
	out[len] = '\0';
}

static int dest_save(void)
{
	FILE *fp = fopen(DESTINATION_FILE, "w");
	int k;

	if (fp == NULL)
		return 0;
	for (k = 0; k < dest_total; k++)
		fprintf(fp, "%s %s\n", dest_list[k].code, dest_list[k].name);
	fclose(fp);
	return 1;
}

static const struct destination_record *find_name(const char *name)
{
	int k;

	for (k = 0; k < dest_total; k++)
		if (same_name(dest_list[k].name, name))
			return &dest_list[k];
	return NULL;
}

static int add_record(const char *name)
{
	int k, code, highest = 0;

	if (dest_total >= MAX_DESTINATIONS)
		return 0;
	for (k = 0; k < dest_total; k++)
		if (atoi(dest_list[k].code) > highest)
			highest = atoi(dest_list[k].code);
	code = highest + 1;
	if (code > 99)
		return 0;

	dest_list[dest_total].code[0] = (char)('0' + code / 10);
	dest_list[dest_total].code[1] = (char)('0' + code % 10);
	dest_list[dest_total].code[2] = '\0';
	tidy_name(name, dest_list[dest_total].name);
	dest_total++;
	return 1;
}

/* reads the "code name" lines of DESTINATION_FILE, skipping bad ones */
static void dest_load(void)
{
	char text_line[DEST_CODE_SIZE + DEST_NAME_SIZE + 8];
	FILE *fp;

	if (dest_loaded)
		return;
	dest_loaded = 1;

	fp = fopen(DESTINATION_FILE, "r");
	if (fp == NULL)
		return;
	while (dest_total < MAX_DESTINATIONS && fgets(text_line, sizeof text_line, fp) != NULL) {
		text_line[strcspn(text_line, "\r\n")] = '\0';
		if (!isdigit((unsigned char)text_line[0]) || !isdigit((unsigned char)text_line[1])
		    || text_line[2] != ' ' || text_line[3] == '\0')
			continue;
		dest_list[dest_total].code[0] = text_line[0];
		dest_list[dest_total].code[1] = text_line[1];
		dest_list[dest_total].code[2] = '\0';
		tidy_name(text_line + 3, dest_list[dest_total].name);
		dest_total++;
	}
	fclose(fp);
}

int destination_count(void)
{
	dest_load();
	return dest_total;
}

const struct destination_record *destination_at(int index)
{
	dest_load();
	return index >= 0 && index < dest_total ? &dest_list[index] : NULL;
}

const struct destination_record *destination_by_code(const char *code)
{
	int k;

	dest_load();
	for (k = 0; k < dest_total; k++)
		if (strcmp(dest_list[k].code, code) == 0)
			return &dest_list[k];
	return NULL;
}

const struct destination_record *destination_by_name(const char *name)
{
	char tidy[DEST_NAME_SIZE];

	dest_load();
	tidy_name(name, tidy);
	return find_name(tidy);
}

/*
 * Adds a destination. Returns 1 if added, 0 if it already existed and
 * -1 if the list is full or cannot be saved. *out is set unless -1.
 */
int destination_add(const char *name, const struct destination_record **out)
{
	const struct destination_record *existing = destination_by_name(name);

	if (existing != NULL) {
		*out = existing;
		return 0;
	}
	if (!add_record(name))
		return -1;
	if (!dest_save()) {
		dest_total--;
		return -1;
	}
	*out = &dest_list[dest_total - 1];
	return 1;
}

static void draw_page(const char *title, int first)
{
	int k;

	layout_plain();
	text_at(30, 2, title);
	for (k = first; k < dest_total && k < first + DEST_PER_PAGE; k++) {
		gotoxy((k - first) < DEST_COLUMN_ROWS ? 8 : 44, 4 + (k - first) % DEST_COLUMN_ROWS);
		printf("%3d. %s", k + 1, title_case(dest_list[k].name));
	}
}

static int all_digits(const char *s)
{
	if (*s == '\0')
		return 0;
	for (; *s != '\0'; s++)
		if (!isdigit((unsigned char)*s))
			return 0;
	return 1;
}

/* shows the numbered list and lets the user pick one; returns 0 if cancelled */
int destination_choose(const char *title, const struct destination_record **out)
{
	char typed[DEST_NAME_SIZE + 10];
	int first, number;

	dest_load();
	if (dest_total == 0) {
		layout_main();
		message_wait(16, 16, "No destinations yet. Add one from the main menu [8].");
		return 0;
	}

	for (;;) {
		for (first = 0; ; first += DEST_PER_PAGE) {
			draw_page(title, first);
			if (first + DEST_PER_PAGE >= dest_total)
				break;
			wait_for_more();
		}

		read_text(8, 23, "Destination number or name (0 to cancel) : ", typed, sizeof typed);
		if (all_digits(typed)) {
			number = atoi(typed);
			if (number == 0)
				return 0;
			if (number <= dest_total) {
				*out = &dest_list[number - 1];
				return 1;
			}
		} else if ((*out = destination_by_name(typed)) != NULL)
			return 1;

		text_at(8, 25, "Unknown destination.");
		wait_status("Press any key to try again.");
	}
}

/* ================================================================== */
/*
 * TRIPS
 *
 * Asking for a trip and building its data file names.
 */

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
 * Builds the 8.3 filename of one of the trip's files, all in lowercase:
 * year, month letter (a = January ... l = December), day, destination
 * code and departure code, then the kind as the extension, e.g.
 * 25f0107m.pas for the bookings of destination 07.
 */
void trip_filename(const struct trip *t, const char *kind, char *out)
{
	sprintf(out, "%02d%c%02d%s%c%s", t->date.yy, 'a' + t->date.mm - 1, t->date.dd,
	        t->dest, tolower((unsigned char)t->departure), kind);
}

/* e.g. "Pokhara  25-06-01  Morning" */
void trip_describe(const struct trip *t, char *out)
{
	sprintf(out, "%s  %02d-%02d-%02d  %s", destination_name(t->dest),
	        t->date.yy, t->date.mm, t->date.dd, departure_name(t->departure));
}

/* ================================================================== */
/*
 * SEAT MAP
 *
 * Drawing the bus seat map.
 *
 * The map is six seat columns wide:
 *
 *   col:  0   1   2   3   4   5
 *                         B1  B2     side B is one row longer
 *         A1  A2          B3  B4
 *         ..  ..          ..  ..
 *         A15 A16         B17 B18
 *         A17 A18 A19 B19 B20 B21    rear row
 */

/* gets the top-left corner of a seat; returns 0 if the seat does not exist */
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

/* colour is used to fill the seat; < 0 draws only its outline */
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

/*
 * Draws the seat map with its rear row at rear_top: booked seats red,
 * free seats green. Returns the number of booked seats.
 */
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

	/* numbers go on last so the fills do not stop at them */
	for (s = 0; s < 2; s++)
		for (seat = 1; seat <= seat_count(sides[s]); seat++)
			label_seat(sides[s], seat, left, rear_top);

	setcolor(WHITE);
	outtextxy(left + 5, rear_top - 9 * SEAT_SIZE + 20, "Side A");
	outtextxy(left + 4 * SEAT_SIZE + 5, rear_top - 10 * SEAT_SIZE + 20, "Side B");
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

/* ================================================================== */
/*
 * PASSWORD
 *
 * First-run password setup, login (with the loading animation) and
 * password change.
 *
 * The password is saved in PASSWORD_FILE as one binary struct credential
 * record (fwrite/fread). Each byte is XOR-ed with CREDENTIAL_KEY so the
 * password can't be read by opening the file in a text editor; this hides
 * it, but it is not real encryption.
 */

/* the login and loading screens have no status bar, so they are
   centred on the whole screen */
#define MID_Y          (SCREEN_BOTTOM / 2)

#define MAX_ATTEMPTS   3
#define PASSWORD_SIZE  CREDENTIAL_SIZE
#define CREDENTIAL_KEY 0x5A

/* loading animation: the bus moves LOAD_DISTANCE pixels in LOAD_STEP steps */
#define LOAD_DISTANCE 400
#define LOAD_STEP     4
#define LOAD_DELAY    15
#define BAR_LEFT      (CX - 160)
#define BAR_RIGHT     (CX + 160)
#define BAR_TOP       (MID_Y + 117)
#define BAR_BOTTOM    (MID_Y + 129)

/* XOR is its own inverse, so this both hides and reveals the password */
static void scramble(struct credential *c)
{
	int k;

	for (k = 0; k < CREDENTIAL_SIZE; k++)
		c->password[k] ^= CREDENTIAL_KEY;
}

/* reads the saved password; returns 0 if none has been set yet */
static int load_password(char *out)
{
	struct credential c;
	FILE *fp = fopen(PASSWORD_FILE, "rb");
	int found = 0;

	out[0] = '\0';
	if (fp == NULL)
		return 0;
	if (fread(&c, sizeof c, 1, fp) == 1) {
		scramble(&c);
		c.password[CREDENTIAL_SIZE - 1] = '\0';
		strcpy(out, c.password);
		found = out[0] != '\0';
	}
	fclose(fp);
	return found;
}

static int save_password(const char *password)
{
	struct credential c;
	FILE *fp = fopen(PASSWORD_FILE, "wb");
	size_t written;

	if (fp == NULL)
		return 0;
	memset(&c, 0, sizeof c);
	strncpy(c.password, password, CREDENTIAL_SIZE - 1);
	scramble(&c);
	written = fwrite(&c, sizeof c, 1, fp);
	fclose(fp);
	return written == 1;
}

/* the outline of the bus, moved dx pixels to the right */
static void draw_bus_outline(int dx)
{
	int x = CX + dx;

	/* wheels */
	circle(x - 30, MID_Y, 10);
	arc(x - 30, MID_Y, 0, 180, 12);
	circle(x + 50, MID_Y, 10);
	arc(x + 50, MID_Y, 0, 180, 12);

	/* body: roof, floor between the wheels, front and back */
	line(x - 77, MID_Y - 40, x + 76, MID_Y - 40);
	line(x - 80, MID_Y, x - 42, MID_Y);
	line(x - 18, MID_Y, x + 38, MID_Y);
	line(x + 62, MID_Y, x + 80, MID_Y);
	arc(x, MID_Y - 15, 350, 18, 81);
	arc(x, MID_Y - 15, 162, 190, 81);
	line(x - 80, MID_Y - 2, x - 80, MID_Y);   /* close the lower corners */
	line(x + 80, MID_Y - 2, x + 80, MID_Y);

	/* roof rack */
	rectangle(x - 72, MID_Y - 45, x + 30, MID_Y - 40);

	/* side windows and door */
	rectangle(x - 72, MID_Y - 33, x + 40, MID_Y - 25);
	arc(x + 50, MID_Y, 10, 90, 17);
	line(x + 50, MID_Y - 17, x + 50, MID_Y - 33);
	line(x + 50, MID_Y - 33, x + 72, MID_Y - 33);
	line(x + 72, MID_Y - 33, x + 72, MID_Y - 3);
	line(x + 72, MID_Y - 3, x + 68, MID_Y - 3);
}

/* the coloured bus standing on the login screen */
static void draw_bus(void)
{
	setcolor(WHITE);
	draw_bus_outline(0);

	setfillstyle(SOLID_FILL, BLACK);
	floodfill(CX - 30, MID_Y, WHITE);
	floodfill(CX + 50, MID_Y, WHITE);
	floodfill(CX - 69, MID_Y - 42, WHITE);   /* roof rack */

	outtextxy(CX - 80, MID_Y + 10, "----------------------");

	setfillstyle(SOLID_FILL, RED);
	floodfill(CX - 10, MID_Y - 10, WHITE);
	setfillstyle(SOLID_FILL, CYAN);
	floodfill(CX - 70, MID_Y - 30, WHITE);
	floodfill(CX + 53, MID_Y - 20, WHITE);
}

static void draw_title(void)
{
	settextstyle(TRIPLEX_FONT, HORIZ_DIR, 6);
	outtextxy(CX - 122, MID_Y - 150, "Traveller's");
	settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
	outtextxy(CX - 54, MID_Y - 95, " Safe Journey");
	outtextxy(CX + 55, MID_Y - 94, "**********");
	outtextxy(CX - 129, MID_Y - 94, "**********");
}

/* one frame of the loading screen; step goes from 0 to LOAD_DISTANCE */
static void draw_loading_frame(int step)
{
	char label[24];
	int k, percent = (int)((long)step * 100 / LOAD_DISTANCE);   /* int is 16-bit */

	cleardevice();
	setcolor(WHITE);
	setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
	rectangle(0, 0, SCREEN_RIGHT, SCREEN_BOTTOM);
	rectangle(2, 2, SCREEN_RIGHT - 2, SCREEN_BOTTOM - 2);
	draw_title();

	/* the bus drives right while the road and its posts move left */
	draw_bus_outline(step);
	setlinestyle(DASHED_LINE, 0, NORM_WIDTH);
	line(3, MID_Y + 12, SCREEN_RIGHT - 3, MID_Y + 12);
	setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
	for (k = -250; k <= 650; k += 100)
		rectangle(CX + k - 3 - step, MID_Y, CX + k - step, MID_Y + 12);

	/* progress bar */
	sprintf(label, "Loading... %d%%", percent);
	outtextxy(CX - 56, BAR_TOP - 16, label);
	rectangle(BAR_LEFT, BAR_TOP, BAR_RIGHT, BAR_BOTTOM);
	if (percent > 0) {
		setfillstyle(SOLID_FILL, GREEN);
		bar(BAR_LEFT + 2, BAR_TOP + 2,
		    BAR_LEFT + 2 + (int)((long)(BAR_RIGHT - BAR_LEFT - 4) * percent / 100), BAR_BOTTOM - 2);
	}
}

/* the moving bus, shown after a successful login until loading reaches 100% */
static void loading(void)
{
	int step;

	for (step = 0; step <= LOAD_DISTANCE; step += LOAD_STEP) {
		draw_loading_frame(step);
		delay(LOAD_DELAY);
	}
	delay(500);
	clrscr();
	cleardevice();
}

static void draw_login_screen(void)
{
	clrscr();
	cleardevice();
	setcolor(WHITE);

	/* green background inside a red border */
	rectangle(0, 0, SCREEN_RIGHT, SCREEN_BOTTOM);
	setfillstyle(SOLID_FILL, GREEN);
	floodfill(10, 10, WHITE);
	rectangle(2, 2, SCREEN_RIGHT - 2, SCREEN_BOTTOM - 2);
	setfillstyle(SOLID_FILL, RED);
	floodfill(1, 1, WHITE);

	draw_title();
	draw_bus();

	/* password bar */
	setcolor(WHITE);
	rectangle(0, MID_Y + 113, SCREEN_RIGHT, MID_Y + 133);
	setfillstyle(SOLID_FILL, BLACK);
	floodfill(CX, MID_Y + 115, WHITE);
	outtextxy(CX - 57, MID_Y + 97, "Enter password");
}

static void full_screen_colour(int colour)
{
	clrscr();
	cleardevice();
	setfillstyle(SOLID_FILL, colour);
	bar(0, 0, SCREEN_RIGHT, SCREEN_BOTTOM);
	setcolor(WHITE);
	rectangle(0, 0, SCREEN_RIGHT, SCREEN_BOTTOM);
}

static void beep(unsigned frequency, unsigned milliseconds)
{
	sound(frequency);
	delay(milliseconds);
	nosound();
}

/* flashes the screen and sounds an alarm after too many wrong passwords */
static void lockout(void)
{
	int flash, step;

	for (flash = 0; flash < 5; flash++) {
		full_screen_colour(flash % 2 ? RED : BLUE);
		outtextxy(CX - 150, MID_Y, "You entered wrong password for three times");
		for (step = 0; step <= 250; step += 50)
			beep(1042 + step, 250);
	}
}

/* a failed attempt inside a password form; the form is shown again */
static void retry_message(const char *text)
{
	text_at(20, 21, text);
	wait_status("Press any key to try again.");
}

/* the change-password form's failures; the last one ends the task */
static void attempt_failed(const char *text, int attempt)
{
	if (attempt < MAX_ATTEMPTS)
		retry_message(text);
	else
		message_wait(20, 21, text);
}

/* first run: asks the user to choose a password before anything else */
static void set_first_password(void)
{
	char new_pw[PASSWORD_SIZE], confirm[PASSWORD_SIZE];

	for (;;) {
		layout_main();
		text_at(20, 13, "Welcome! Please set a password to continue.");
		rectangle(CX, CY + 55, CX + 150, CY + 73);
		rectangle(CX, CY + 86, CX + 150, CY + 104);
		text_at(20, 17, "New password");
		text_at(20, 19, "Confirm password");

		read_password(43, 17, new_pw, sizeof new_pw);
		read_password(43, 19, confirm, sizeof confirm);

		if (new_pw[0] == '\0')
			retry_message("The password can not be empty :(");
		else if (strcmp(new_pw, confirm) != 0)
			retry_message("Password confirmation failed :(");
		else if (!save_password(new_pw))
			retry_message("Unable to save the password :(");
		else {
			message_wait(20, 21, "Password saved :)");
			return;
		}
	}
}

static void success_tune(void)
{
	beep(260, 500);
	beep(360, 500);
	beep(460, 500);
}

/*
 * Asks for the password (or for a new one on the first run), then shows
 * the loading animation. Exits the program after MAX_ATTEMPTS wrong tries.
 */
void login(void)
{
	char saved[PASSWORD_SIZE], typed[PASSWORD_SIZE];
	int attempt;

	if (!load_password(saved)) {
		set_first_password();
		loading();
		return;
	}

	for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
		draw_login_screen();
		read_password(38, 23, typed, sizeof typed);   /* inside the password bar */

		if (strcmp(typed, saved) == 0) {
			success_tune();
			loading();
			return;
		}

		if (attempt < MAX_ATTEMPTS) {
			/* show the message while the beep plays, then retry */
			full_screen_colour(RED);
			outtextxy(CX - 55, MID_Y, "Wrong password");
			beep(261, 1000);
		}
	}

	lockout();
	exit(1);
}

void change_password(void)
{
	char saved[PASSWORD_SIZE], old_pw[PASSWORD_SIZE], new_pw[PASSWORD_SIZE], confirm[PASSWORD_SIZE];
	int attempt;

	load_password(saved);

	for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
		layout_main();
		rectangle(CX, CY + 22, CX + 150, CY + 40);
		rectangle(CX, CY + 55, CX + 150, CY + 73);
		rectangle(CX, CY + 86, CX + 150, CY + 104);
		text_at(20, 15, "Old password");
		text_at(20, 17, "New password");
		text_at(20, 19, "Confirm password");

		read_password(43, 15, old_pw, sizeof old_pw);
		read_password(43, 17, new_pw, sizeof new_pw);
		read_password(43, 19, confirm, sizeof confirm);

		if (strcmp(saved, old_pw) != 0)
			attempt_failed("You entered old password wrong :(", attempt);
		else if (strcmp(new_pw, confirm) != 0)
			attempt_failed("Password confirmation failed :(", attempt);
		else if (strcmp(saved, new_pw) == 0)
			attempt_failed("New password and old password are same :(", attempt);
		else if (!save_password(new_pw)) {
			message_wait(20, 21, "Unable to save the new password :(");
			return;
		} else {
			message_wait(20, 21, "New password saved :)");
			return;
		}
	}
}

/* ================================================================== */
/*
 * STAFF
 *
 * Adding, viewing, modifying and deleting staff records.
 */

#define STAFF_ROWS_PER_PAGE 24

/* finds the staff member with this ID; returns 1 if found */
int staff_find(int id, struct staff *out)
{
	FILE *fp = fopen(STAFF_FILE, "rb");
	int found = 0;

	if (fp == NULL)
		return 0;
	while (!found && fread(out, sizeof *out, 1, fp) == 1)
		found = out->id == id;
	fclose(fp);
	return found;
}

void staff_print_header(int row)
{
	gotoxy(3, row);
	printf("%-5s %-21s %-6s %-13s %-10s %-5s %s",
		   "ID", "Name", "Age", "Profession", "Address", "BG", "Phone No");
}

void staff_print_row(int row, const struct staff *s)
{
	gotoxy(3, row);
	printf("%-5d %-10s %-10s %-6d %-13s %-10s %-5s %s",
		   s->id, title_case(s->fname), title_case(s->lname), s->age, title_case(s->profession),
		   title_case(s->address), upper_case(s->bloodgroup), s->phno);
}

/* reads every field except the ID, starting at the given row; returns 0 if the age is invalid */
static int read_staff_form(struct staff *s, int row)
{
	read_name(26, row, "Name         : ", s->fname, s->lname, sizeof s->fname);
	read_word(26, row + 1, "Profession   : ", s->profession, sizeof s->profession);
	s->age = read_number(26, row + 2, "Age          : ");
	read_word(26, row + 3, "Blood group  : ", s->bloodgroup, sizeof s->bloodgroup);
	read_word(26, row + 4, "Phone number : ", s->phno, sizeof s->phno);
	read_word(26, row + 5, "Address      : ", s->address, sizeof s->address);

	/* saved in lowercase; staff_print_row() formats them for the screen */
	to_lower(s->fname);
	to_lower(s->lname);
	to_lower(s->profession);
	to_lower(s->bloodgroup);
	to_lower(s->phno);
	to_lower(s->address);

	return s->age > 0 && s->age < 120;
}

static void add_staff(void)
{
	struct staff s, existing;
	FILE *fp;

	do
	{
		layout_main();
		text_at(26, 12, "Enter staff detail");
		memset(&s, 0, sizeof s);

		s.id = read_number(26, 14, "Id           : ");
		if (s.id <= 0)
			text_at(26, 22, "Invalid ID.");
		else if (staff_find(s.id, &existing))
			text_at(15, 22, "Detail of same id is already present in the record.");
		else if (!read_staff_form(&s, 15))
			text_at(26, 22, "Invalid age. Detail not added.");
		else if ((fp = fopen(STAFF_FILE, "ab")) == NULL)
			text_at(26, 22, "Unable to open the staff record.");
		else
		{
			fwrite(&s, sizeof s, 1, fp);
			fclose(fp);
			text_at(26, 22, "Details added.");
		}
	} while (ask_yes_no(26, 24, "Add another detail [y|n] ? "));
	press_any_key();
}

static void view_staff(void)
{
	FILE *fp = fopen(STAFF_FILE, "rb");
	struct staff s;
	int shown = 0;

	blank_screen();
	staff_print_header(2);

	if (fp != NULL)
	{
		while (fread(&s, sizeof s, 1, fp) == 1)
		{
			if (shown > 0 && shown % STAFF_ROWS_PER_PAGE == 0)
			{
				wait_for_more();
				blank_screen();
				staff_print_header(2);
			}
			staff_print_row(4 + shown % STAFF_ROWS_PER_PAGE, &s);
			shown++;
		}
		fclose(fp);
	}

	if (shown == 0)
		text_at(18, 13, "Details of employees have not been added yet.");
	press_any_key();
}

/* replaces a record in place, so the order of the file is kept */
static void modify_staff(void)
{
	struct staff s;
	FILE *fp;
	int id, found = 0;

	layout_main();
	id = read_number(24, 13, "Enter staff ID to modify : ");

	fp = fopen(STAFF_FILE, "r+b");
	if (fp == NULL)
	{
		message_wait(18, 16, "Details of employees have not been added yet.");
		return;
	}
	while (!found && fread(&s, sizeof s, 1, fp) == 1)
		found = s.id == id;
	if (!found)
	{
		fclose(fp);
		message_wait(20, 16, "No details of employee found with this ID.");
		return;
	}

	layout_main();
	gotoxy(26, 14);
	printf("Enter the new details of ID : %d", id);
	if (!read_staff_form(&s, 16))
	{
		fclose(fp);
		message_wait(26, 23, "Invalid age. Detail not modified.");
		return;
	}

	fseek(fp, -(long)sizeof s, SEEK_CUR);
	fwrite(&s, sizeof s, 1, fp);
	fclose(fp);
	message_wait(26, 23, "Detail modified.");
}

/* copies every other record to a temporary file, then replaces the original */
static void delete_staff(void)
{
	struct staff s;
	FILE *in, *out;
	int id, found = 0;

	layout_main();
	id = read_number(24, 13, "Enter staff ID to delete : ");

	in = fopen(STAFF_FILE, "rb");
	if (in == NULL)
	{
		message_wait(18, 16, "Details of employees have not been added yet.");
		return;
	}
	out = fopen(STAFF_TEMP_FILE, "wb");
	if (out == NULL)
	{
		fclose(in);
		message_wait(24, 16, "Unable to update the staff record.");
		return;
	}

	while (fread(&s, sizeof s, 1, in) == 1)
	{
		if (s.id == id)
			found = 1;
		else
			fwrite(&s, sizeof s, 1, out);
	}
	fclose(in);
	fclose(out);

	if (found)
	{
		remove(STAFF_FILE);
		rename(STAFF_TEMP_FILE, STAFF_FILE);
		message_wait(26, 16, "Detail removed successfully.");
	}
	else
	{
		remove(STAFF_TEMP_FILE);
		message_wait(26, 16, "No details found with this ID.");
	}
}

void staff_menu(void)
{
	for (;;)
	{
		layout_main();
		setcolor(YELLOW);
		outtextxy(CX - 115, CY + 20, "Add new staff details    [1]");
		outtextxy(CX - 115, CY + 40, "View staff details       [2]");
		outtextxy(CX - 115, CY + 60, "Modify staff detail      [3]");
		outtextxy(CX - 115, CY + 80, "Delete staff detail      [4]");
		outtextxy(CX - 115, CY + 100, "Go back to main menu     [5]");
		setcolor(WHITE);
		text_at(26, 22, "Enter your choice : ");

		switch (getche())
		{
		case '1':
			add_staff();
			break;
		case '2':
			view_staff();
			break;
		case '3':
			modify_staff();
			break;
		case '4':
			delete_staff();
			break;
		case '5':
			return;
		default:
			message_wait(34, 24, "Invalid choice!");
		}
	}
}

/* ================================================================== */
/*
 * STAFF ASSIGNMENT
 *
 * Assigning a driver, a conductor and a vehicle to a trip.
 *
 * For each trip the assigned staff (driver first, then conductor) are
 * stored in its TRIP_STAFF file and the vehicle number in its
 * TRIP_VEHICLE file.
 */

#define LIST_FIRST_ROW 5
#define PICK_ROWS_PER_PAGE  18

static void pick_list_header(const char *title)
{
	blank_screen();
	text_at(3, 2, title);
	staff_print_header(3);
}

/* lists the staff with the given profession; returns how many there are */
static int list_staff(const char *profession, const char *title)
{
	FILE *fp = fopen(STAFF_FILE, "rb");
	struct staff s;
	int shown = 0;

	pick_list_header(title);
	if (fp == NULL)
		return 0;

	while (fread(&s, sizeof s, 1, fp) == 1) {
		if (strcmp(s.profession, profession) != 0)
			continue;
		if (shown > 0 && shown % PICK_ROWS_PER_PAGE == 0) {
			wait_for_more();
			pick_list_header(title);
		}
		staff_print_row(LIST_FIRST_ROW + shown % PICK_ROWS_PER_PAGE, &s);
		shown++;
	}
	fclose(fp);
	return shown;
}

/* lets the user choose a staff member by ID; returns 0 if cancelled */
static int pick_staff(const char *profession, const char *role, const char *title, struct staff *out)
{
	char message[64];
	int id;

	for (;;) {
		if (list_staff(profession, title) == 0) {
			sprintf(message, "No %s has been added to the staff record.", role);
			message_wait(3, 24, message);
			return 0;
		}

		id = read_number(3, 24, "Enter ID to assign (0 to cancel) : ");
		if (id == 0)
			return 0;
		if (staff_find(id, out) && strcmp(out->profession, profession) == 0)
			return 1;

		sprintf(message, "Sorry! no %s with this ID was found.", role);
		text_at(3, 26, message);
		wait_status("Press any key to try again.");
	}
}

static void assign_staff(void)
{
	struct trip t;
	struct staff driver, conductor;
	char staff_file[TRIP_FILENAME_SIZE], vehicle_file[TRIP_FILENAME_SIZE], vehicle_no[21];
	FILE *fp;

	if (!trip_prompt(&t))
		return;
	if (trip_is_past(&t)) {
		layout_main();
		message_wait(17, 16, "Sorry! you can not assign staff to a past date.");
		return;
	}

	trip_filename(&t, TRIP_STAFF, staff_file);
	trip_filename(&t, TRIP_VEHICLE, vehicle_file);

	fp = fopen(staff_file, "rb");
	if (fp != NULL) {
		fclose(fp);
		layout_main();
		message_wait(18, 16, "Staff have already been assigned to this trip.");
		return;
	}

	if (!pick_staff("driver", "driver", "Driver's detail :", &driver))
		return;
	if (!pick_staff("conductor", "conductor", "Conductor's detail :", &conductor))
		return;

	layout_main();
	read_word(24, 16, "Enter the vehicle number : ", vehicle_no, sizeof vehicle_no);
	to_lower(vehicle_no);

	fp = fopen(staff_file, "wb");
	if (fp == NULL) {
		message_wait(24, 18, "Unable to save the assignment.");
		return;
	}
	fwrite(&driver, sizeof driver, 1, fp);
	fwrite(&conductor, sizeof conductor, 1, fp);
	fclose(fp);

	fp = fopen(vehicle_file, "w");
	if (fp != NULL) {
		fprintf(fp, "%s", vehicle_no);
		fclose(fp);
	}

	message_wait(24, 18, "Staff assigned :)");
}

static void print_staff_card(int col, const char *role, const struct staff *s)
{
	gotoxy(col, 13); printf("%s", role);
	gotoxy(col, 15); printf("ID           : %d", s->id);
	gotoxy(col, 16); printf("Name         : %s %s", title_case(s->fname), title_case(s->lname));
	gotoxy(col, 17); printf("Age          : %d", s->age);
	gotoxy(col, 18); printf("Profession   : %s", title_case(s->profession));
	gotoxy(col, 19); printf("Blood group  : %s", upper_case(s->bloodgroup));
	gotoxy(col, 20); printf("Address      : %s", title_case(s->address));
	gotoxy(col, 21); printf("Phone number : %s", s->phno);
}

static void view_assigned_staff(void)
{
	struct trip t;
	struct staff s;
	char staff_file[TRIP_FILENAME_SIZE], vehicle_file[TRIP_FILENAME_SIZE];
	char vehicle_no[21], description[TRIP_DESCRIPTION_SIZE];
	FILE *fp;
	int count = 0;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_STAFF, staff_file);
	trip_filename(&t, TRIP_VEHICLE, vehicle_file);

	layout_main();
	fp = fopen(staff_file, "rb");
	if (fp == NULL) {
		message_wait(20, 18, "No staff has been assigned to this trip.");
		return;
	}
	while (count < 2 && fread(&s, sizeof s, 1, fp) == 1) {
		print_staff_card(count == 0 ? 6 : 44, count == 0 ? "Driver" : "Conductor", &s);
		count++;
	}
	fclose(fp);

	strcpy(vehicle_no, "N/A");
	fp = fopen(vehicle_file, "r");
	if (fp != NULL) {
		fscanf(fp, "%20s", vehicle_no);
		fclose(fp);
	}

	trip_describe(&t, description);
	gotoxy(6, 23); printf("Trip         : %s", description);
	gotoxy(6, 24); printf("Vehicle no   : %s", upper_case(vehicle_no));
	press_any_key();
}

void assign_menu(void)
{
	for (;;) {
		layout_main();
		setcolor(YELLOW);
		outtextxy(CX - 115, CY + 30, "Assign staffs              [1]");
		outtextxy(CX - 115, CY + 50, "View assigned staffs       [2]");
		outtextxy(CX - 115, CY + 70, "Go back to main menu       [3]");
		setcolor(WHITE);
		text_at(26, 20, "Enter your choice : ");

		switch (getche()) {
		case '1': assign_staff();        break;
		case '2': view_assigned_staff(); break;
		case '3': return;
		default:  message_wait(34, 23, "Invalid choice!");
		}
	}
}

/* ================================================================== */
/*
 * BOOKINGS
 *
 * Booking, cancelling and listing passenger tickets.
 * Each trip's bookings are kept in its TRIP_PASSENGER file, with every
 * string in lowercase (the side is saved as "a" or "b").
 */

#define PASSENGER_ROWS_PER_PAGE 22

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
		if (shown > 0 && shown % PASSENGER_ROWS_PER_PAGE == 0) {
			wait_for_more();
			passenger_page_header(description);
		}
		gotoxy(18, 5 + shown % PASSENGER_ROWS_PER_PAGE);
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

/* ================================================================== */
/*
 * TICKET PRICES
 *
 * Destinations and their ticket prices.
 * Prices are kept in TICKET_FILE, keyed by the destination name (lowercase).
 */

#define PRICE_FIRST_ROW     5
#define PRICE_ROWS_PER_PAGE 20

/* returns the ticket price of a destination, or -1 if none is set */
static int find_price(const char *name)
{
	struct ticket t;
	FILE *fp = fopen(TICKET_FILE, "rb");
	int price = -1;

	if (fp == NULL)
		return -1;
	while (price < 0 && fread(&t, sizeof t, 1, fp) == 1)
		if (strcmp(t.location, name) == 0)
			price = t.price;
	fclose(fp);
	return price;
}

/* sets a destination's price, replacing any earlier one */
static int save_price(const char *name, int price)
{
	struct ticket entry, existing;
	FILE *fp;
	int found = 0;

	memset(&entry, 0, sizeof entry);
	strncpy(entry.location, name, sizeof entry.location - 1);
	entry.price = price;

	fp = fopen(TICKET_FILE, "r+b");
	if (fp != NULL) {
		while (!found && fread(&existing, sizeof existing, 1, fp) == 1)
			found = strcmp(existing.location, entry.location) == 0;
		fseek(fp, found ? -(long)sizeof existing : 0L, found ? SEEK_CUR : SEEK_END);
	} else
		fp = fopen(TICKET_FILE, "wb");

	if (fp == NULL)
		return 0;
	fwrite(&entry, sizeof entry, 1, fp);
	fclose(fp);
	return 1;
}

static void price_list_header(void)
{
	layout_plain();
	text_at(30, 2, "Destinations and prices");
	gotoxy(20, PRICE_FIRST_ROW - 1);
	printf("%-6s%-24s%s", "S.N.", "Destination", "Price");
}

void show_destinations(void)
{
	const struct destination_record *d;
	int k, price, total = destination_count();

	if (total == 0) {
		layout_main();
		message_wait(14, 16, "No destinations yet. Add one from the main menu [8].");
		return;
	}

	price_list_header();
	for (k = 0; k < total; k++) {
		if (k > 0 && k % PRICE_ROWS_PER_PAGE == 0) {
			wait_for_more();
			price_list_header();
		}
		d = destination_at(k);
		price = find_price(d->name);
		gotoxy(20, PRICE_FIRST_ROW + k % PRICE_ROWS_PER_PAGE);
		if (price >= 0)
			printf("%-6d%-24sRs.%d", k + 1, title_case(d->name), price);
		else
			printf("%-6d%-24s%s", k + 1, title_case(d->name), "not set");
	}
	press_any_key();
}

/* asks for a price and saves it */
static void ask_price(const char *name, int row)
{
	int price = read_number(22, row, "Ticket price (Rs.) : ");

	if (price < 0)
		message_wait(22, row + 2, "Invalid price. Price not saved.");
	else if (!save_price(name, price))
		message_wait(22, row + 2, "Unable to save the price.");
	else
		message_wait(22, row + 2, "Price saved.");
}

/*
 * Adds a new destination with its price. If the destination is already
 * listed, shows its price and asks whether to change it.
 */
void add_destination(void)
{
	const struct destination_record *d;
	char name[DEST_NAME_SIZE];
	int price;

	layout_main();
	read_text(22, 14, "Destination name   : ", name, sizeof name);
	if (name[0] == '\0') {
		message_wait(22, 16, "No name entered.");
		return;
	}

	d = destination_by_name(name);
	if (d != NULL) {
		gotoxy(22, 16);
		printf("%s is already listed.", title_case(d->name));
		price = find_price(d->name);
		gotoxy(22, 17);
		if (price >= 0)
			printf("Current price      : Rs.%d", price);
		else
			printf("Current price      : not set");

		if (ask_yes_no(22, 19, "Do you want to update the price [y/n] ? "))
			ask_price(d->name, 21);
		else
			press_any_key();
		return;
	}

	if (destination_add(name, &d) < 0) {
		message_wait(22, 16, "Cannot add more destinations.");
		return;
	}
	gotoxy(22, 16);
	printf("New destination added: %s", title_case(d->name));
	ask_price(d->name, 18);
}

/* ================================================================== */
/*
 * MAIN MENU
 */

static void draw_main_menu(void)
{
	layout_main();
	draw_dots();

	setcolor(YELLOW);
	outtextxy(CX - 250, 190, "Staff details            [1]");
	outtextxy(CX - 250, 220, "Assigning staff          [2]");
	outtextxy(CX - 250, 250, "View Passenger Record    [3]");
	outtextxy(CX - 250, 280, "Book ticket              [4]");
	outtextxy(CX - 250, 310, "Cancel Ticket            [5]");

	outtextxy(CX + 50, 190, "Seat availability         [6]");
	outtextxy(CX + 50, 220, "Destinations & prices     [7]");
	outtextxy(CX + 50, 250, "Add destination / price   [8]");
	outtextxy(CX + 50, 280, "Change password           [9]");
	outtextxy(CX + 50, 310, "Quit                      [q]");

	setcolor(WHITE);
	line(CX, 190, CX, 320);
	text_at(29, 22, "What do you want to do? ");
}

int main(void)
{
	int gd = DETECT, gm, error;

#ifdef __TURBOC__
	directvideo = 0;   /* print text through the BIOS so it shows in graphics mode */
#endif
	/* look in BGI_PATH first, then in the program's own folder */
	initgraph(&gd, &gm, BGI_PATH);
	error = graphresult();
	if (error != grOk) {
		gd = DETECT;
		initgraph(&gd, &gm, "");
		error = graphresult();
	}
	if (error != grOk) {
		printf("Graphics error: %s\n", grapherrormsg(error));
		printf("Set BGI_PATH at the top of main.c to the folder with EGAVGA.BGI.\n");
		printf("Press any key to exit.");
		getch();
		return 1;
	}

	read_today();
	login();

	for (;;) {
		draw_main_menu();

		switch (tolower(getche())) {
		case '1': staff_menu();         break;
		case '2': assign_menu();        break;
		case '3': view_passengers();    break;
		case '4': book_ticket();        break;
		case '5': cancel_ticket();      break;
		case '6': show_availability();  break;
		case '7': show_destinations();  break;
		case '8': add_destination();    break;
		case '9': change_password();    break;
		case 'q':
			closegraph();
			return 0;
		default:
			message_wait(34, 24, "Invalid choice!");
		}
	}
}

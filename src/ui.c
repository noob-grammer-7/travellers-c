/*
 * ui.c - screen layouts and keyboard input helpers.
 */
#include "ui.h"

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

/* shows an error inside the error box and waits for a key */
void show_error(const char *text)
{
	setcolor(RED);
	outtextxy(CX - (int)strlen(text) * 4, CY + 155, text);
	setcolor(WHITE);
	wait_status("Press any key to try again.");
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

int ask_yes_no(int col, int row, const char *question)
{
	text_at(col, row, question);
	return toupper(getche()) == 'Y';
}

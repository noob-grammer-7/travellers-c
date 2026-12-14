#include "ui.h"

#define KEY_ENTER     '\r'
#define KEY_BACKSPACE '\b'
#define KEY_ESC       27

/* set when Esc is pressed in any input box; cleared back at the main menu */
static int esc_pressed = 0;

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
	rectangle(CX - 115, CY + 148, CX + 110, CY + 172);
}

/* shows an error inside the error box and waits for a key */
void show_error(const char *text)
{
	setcolor(RED);
	outtextxy(CX - (int)strlen(text) * 4, CY + 153, text);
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

void press_any_key(void)
{
	wait_status("Press any key to continue.");
}

/* between the pages of a long list */
void wait_for_more(void)
{
	wait_status("Press any key for more...");
}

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

/* "  new   road " -> "new road" */
void squeeze_spaces(char *s)
{
	char *out = s;
	const char *in = s;

	for (; *in != '\0'; in++)
		if (*in != ' ' || (out != s && out[-1] != ' '))
			*out++ = *in;
	if (out != s && out[-1] == ' ')
		out--;
	*out = '\0';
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

/* cuts s down to width characters, ending in ".." when it is too long */
const char *fit(const char *s, int width)
{
	char *out = next_case_buffer();
	int len = (int)strlen(s);

	if (width > CASE_BUFFER_SIZE - 1)
		width = CASE_BUFFER_SIZE - 1;
	if (len <= width) {
		strcpy(out, s);
		return out;
	}
	memcpy(out, s, (size_t)(width - 2));
	strcpy(out + width - 2, "..");
	return out;
}

int input_cancelled(void)
{
	return esc_pressed;
}

void clear_cancelled(void)
{
	esc_pressed = 0;
}

/*
 * The one place that reads typed lines. It echoes what's typed (or a '*'
 * for each key when masked), handles Backspace and stops at Enter, and
 * never lets more than size - 1 characters in.
 *
 * Esc gives up on the whole task, not just this box: the message goes in
 * the status bar and every read after it comes back empty straight away,
 * so the screen that asked can step out and the menus lead back to the
 * main menu, where clear_cancelled() is called.
 */
#define MASKED     1   /* show '*' and refuse spaces */
#define CAN_CANCEL 2   /* Esc cancels; without it Esc is ignored */

static void read_line(int col, int row, const char *label, char *buf, int size, int flags)
{
	int len = 0, key;

	buf[0] = '\0';
	if (esc_pressed)
		return;

	text_at(col, row, label);
	for (;;) {
		printf("_\b");            /* draw the cursor without moving */
		key = getch();

		if (key == KEY_ENTER || key == '\n') {
			printf(" ");
			break;
		}
		if (key == KEY_ESC && (flags & CAN_CANCEL)) {
			printf(" ");
			len = 0;
			esc_pressed = 1;
			wait_status("Operation cancelled. Press any key to go to the main menu.");
			break;
		}
		if (key == 0) {           /* arrows and F-keys send a second code */
			getch();
			continue;
		}
		if (key == KEY_BACKSPACE) {
			if (len > 0) {
				len--;
				printf(" \b\b"); /* rub out the cursor and step back onto the last character */
			}
			continue;
		}
		if (key == ' ' && (flags & MASKED))
			continue;
		if (key >= ' ' && key < 127 && len < size - 1) {
			buf[len++] = (char)key;
			printf("%c", (flags & MASKED) ? '*' : key);
		}
	}
	buf[len] = '\0';
}

/* reads a non-negative whole number; -1 if what was typed isn't one, NO_INPUT if nothing was */
int read_number(int col, int row, const char *label)
{
	char line[12];
	long value = 0;
	int k;

	read_line(col, row, label, line, (int)sizeof line, CAN_CANCEL);
	squeeze_spaces(line);
	if (line[0] == '\0')
		return NO_INPUT;
	for (k = 0; line[k] != '\0'; k++) {
		if (!isdigit((unsigned char)line[k]) || value > 99999999L)
			return -1;
		value = value * 10 + (line[k] - '0');
	}
	return (int)value;
}

/* keeps only the first word typed */
void read_word(int col, int row, const char *label, char *buf, int size)
{
	read_line(col, row, label, buf, size, CAN_CANCEL);
	squeeze_spaces(buf);
	buf[strcspn(buf, " ")] = '\0';
}

/* the whole line, with the spaces tidied */
void read_text(int col, int row, const char *label, char *buf, int size)
{
	read_line(col, row, label, buf, size, CAN_CANCEL);
	squeeze_spaces(buf);
}

/*
 * The first word typed is the first name and everything after it is the
 * last name, so "Ram Bahadur Thapa" works and so does a single name.
 * At most width characters can be typed, so the name stays inside the form.
 */
void read_name(int col, int row, const char *label, char *first, char *last, int size, int width)
{
	char line[128];
	const char *rest;
	size_t len;

	if (width > (int)sizeof line - 1)
		width = (int)sizeof line - 1;
	read_text(col, row, label, line, width + 1);
	len = strcspn(line, " ");
	rest = line[len] == ' ' ? line + len + 1 : line + len;

	if (len > (size_t)(size - 1))
		len = (size_t)(size - 1);
	memcpy(first, line, len);
	first[len] = '\0';
	strncpy(last, rest, (size_t)(size - 1));
	last[size - 1] = '\0';
}

/*
 * Every key shows up as a '*' and spaces aren't allowed. Login and the
 * first-run setup pass can_cancel = 0, since there's no main menu to go
 * back to yet.
 */
void read_password(int col, int row, char *buf, int size, int can_cancel)
{
	read_line(col, row, "", buf, size, MASKED | (can_cancel ? CAN_CANCEL : 0));
}

/* Esc or anything but y counts as no */
int ask_yes_no(int col, int row, const char *question)
{
	if (esc_pressed)
		return 0;
	text_at(col, row, question);
	return toupper(getche()) == 'Y';
}

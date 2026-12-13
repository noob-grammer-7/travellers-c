/*
 * password.c - first-run password setup, login (with the loading
 * animation) and password change.
 *
 * The password is saved in PASSWORD_FILE as one binary struct credential
 * record (fwrite/fread). Each byte is XOR-ed with CREDENTIAL_KEY so the
 * password can't be read by opening the file in a text editor; this hides
 * it, but it is not real encryption.
 */
#include "password.h"
#include "ui.h"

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
	int k, percent = step * 100 / LOAD_DISTANCE;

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
		    BAR_LEFT + 2 + (BAR_RIGHT - BAR_LEFT - 4) * percent / 100, BAR_BOTTOM - 2);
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

		read_word(43, 17, "", new_pw, sizeof new_pw);
		read_word(43, 19, "", confirm, sizeof confirm);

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
		read_word(38, 23, "", typed, sizeof typed);   /* inside the password bar */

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

		read_word(43, 15, "", old_pw, sizeof old_pw);
		read_word(43, 17, "", new_pw, sizeof new_pw);
		read_word(43, 19, "", confirm, sizeof confirm);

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

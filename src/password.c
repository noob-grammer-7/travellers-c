/*
 * Login, the first-run password setup and changing the password.
 *
 * The password lives in PASSWORD_FILE as a single binary struct credential
 * written with fwrite(). Every byte is XOR-ed with CREDENTIAL_KEY first, so
 * opening the file in Notepad shows only junk. That keeps out a curious
 * eye, but it isn't real encryption.
 */
#include "password.h"
#include "ui.h"

/* the login and loading screens have no status bar, so they use the whole height */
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

/*
 * The boxes on the password forms. Typing starts at BOX_COL, and the box
 * is wide enough for the longest password, PASSWORD_SIZE - 1 characters.
 */
#define BOX_COL   38
#define BOX_LEFT  ((BOX_COL - 1) * 8 - 8)
#define BOX_RIGHT ((BOX_COL - 1) * 8 + PASSWORD_SIZE * 8 + 8)

/* a box around text row `row` */
#define password_box(row) rectangle(BOX_LEFT, ((row) - 1) * 16 - 2, BOX_RIGHT, (row) * 16)

/* XOR-ing twice gives back the original, so this both hides and reveals */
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
	outtextxy(CX - 57, MID_Y + 92, "Enter password");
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
			beep((unsigned)(1042 + step), 250);
	}
}

static void retry_message(const char *text)
{
	text_at(20, 21, text);
	wait_status("Press any key to try again.");
}

/* the very first run has no password yet, so the user picks one */
static void set_first_password(void)
{
	char new_pw[PASSWORD_SIZE], confirm[PASSWORD_SIZE];

	for (;;) {
		layout_main();
		text_at(20, 13, "Welcome! Please set a password to continue.");
		password_box(17);
		password_box(19);
		text_at(20, 17, "New password");
		text_at(20, 19, "Confirm password");

		read_password(BOX_COL, 17, new_pw, sizeof new_pw, 0);
		read_password(BOX_COL, 19, confirm, sizeof confirm, 0);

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

/* three wrong tries and the program locks up and quits */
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
		read_password(38, 23, typed, sizeof typed, 0);   /* inside the password bar */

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

/* one try only: if anything is wrong the user is sent back to the main menu */
void change_password(void)
{
	char saved[PASSWORD_SIZE], old_pw[PASSWORD_SIZE], new_pw[PASSWORD_SIZE], confirm[PASSWORD_SIZE];
	const char *problem = NULL;

	load_password(saved);

	layout_main();
	password_box(15);
	password_box(17);
	password_box(19);
	text_at(20, 15, "Old password");
	text_at(20, 17, "New password");
	text_at(20, 19, "Confirm password");

	read_password(BOX_COL, 15, old_pw, sizeof old_pw, 1);
	read_password(BOX_COL, 17, new_pw, sizeof new_pw, 1);
	read_password(BOX_COL, 19, confirm, sizeof confirm, 1);
	if (input_cancelled())
		return;

	if (strcmp(saved, old_pw) != 0)
		problem = "You entered the old password wrong :(";
	else if (new_pw[0] == '\0')
		problem = "The new password can not be empty :(";
	else if (strcmp(new_pw, confirm) != 0)
		problem = "Password confirmation failed :(";
	else if (strcmp(saved, new_pw) == 0)
		problem = "New password and old password are same :(";
	else if (!save_password(new_pw))
		problem = "Unable to save the new password :(";

	if (problem == NULL) {
		message_wait(20, 21, "New password saved :)");
		return;
	}
	text_at(20, 21, problem);
	text_at(20, 22, "Password not changed.");
	wait_status("Press any key to go back to the main menu.");
}

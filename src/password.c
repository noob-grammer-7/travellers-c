/*
 * password.c - start-up login and password change.
 * The password is kept as plain text in PASSWORD_FILE.
 */
#include "password.h"
#include "ui.h"

#define MAX_ATTEMPTS 3
#define PASSWORD_SIZE 40

/* reads the saved password; creates the file with the default on first run */
static void load_password(char *out)
{
	FILE *fp;

	strcpy(out, DEFAULT_PASSWORD);
	fp = fopen(PASSWORD_FILE, "r");
	if (fp != NULL) {
		if (fscanf(fp, "%39s", out) != 1)
			strcpy(out, DEFAULT_PASSWORD);
		fclose(fp);
		return;
	}

	fp = fopen(PASSWORD_FILE, "w");
	if (fp != NULL) {
		fprintf(fp, "%s", DEFAULT_PASSWORD);
		fclose(fp);
	}
}

static int save_password(const char *password)
{
	FILE *fp = fopen(PASSWORD_FILE, "w");

	if (fp == NULL)
		return 0;
	fprintf(fp, "%s", password);
	fclose(fp);
	return 1;
}

static void draw_bus(void)
{
	/* wheels */
	setcolor(WHITE);
	setfillstyle(SOLID_FILL, BLACK);
	circle(CX - 30, CY, 10);
	floodfill(CX - 30, CY, WHITE);
	arc(CX - 30, CY, 0, 180, 12);
	circle(CX + 50, CY, 10);
	floodfill(CX + 50, CY, WHITE);
	arc(CX + 50, CY, 0, 180, 12);

	/* body: roof, floor between the wheels, front and back */
	line(CX - 77, CY - 40, CX + 76, CY - 40);
	line(CX - 80, CY, CX - 42, CY);
	line(CX - 18, CY, CX + 38, CY);
	line(CX + 62, CY, CX + 80, CY);
	arc(CX, CY - 15, 350, 18, 81);
	arc(CX, CY - 15, 162, 190, 81);
	line(CX - 80, CY - 2, CX - 80, CY);   /* close the lower corners */
	line(CX + 80, CY - 2, CX + 80, CY);

	/* roof rack */
	rectangle(CX - 72, CY - 45, CX + 30, CY - 40);
	floodfill(CX - 69, CY - 42, WHITE);

	/* side windows and door */
	rectangle(CX - 72, CY - 33, CX + 40, CY - 25);
	arc(CX + 50, CY, 10, 90, 17);
	line(CX + 50, CY - 17, CX + 50, CY - 33);
	line(CX + 50, CY - 33, CX + 72, CY - 33);
	line(CX + 72, CY - 33, CX + 72, CY - 3);
	line(CX + 72, CY - 3, CX + 68, CY - 3);

	/* road */
	outtextxy(CX - 80, CY + 10, "----------------------");

	/* colours */
	setfillstyle(SOLID_FILL, RED);
	floodfill(CX - 10, CY - 10, WHITE);
	setfillstyle(SOLID_FILL, CYAN);
	floodfill(CX - 70, CY - 30, WHITE);
	floodfill(CX + 53, CY - 20, WHITE);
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

	settextstyle(TRIPLEX_FONT, HORIZ_DIR, 6);
	outtextxy(CX - 122, CY - 150, "Traveller's");
	settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
	outtextxy(CX - 54, CY - 95, " Safe Journey");
	outtextxy(CX + 55, CY - 94, "**********");
	outtextxy(CX - 129, CY - 94, "**********");

	draw_bus();

	/* password bar */
	setcolor(WHITE);
	rectangle(0, CY + 117, SCREEN_RIGHT, CY + 137);
	setfillstyle(SOLID_FILL, BLACK);
	floodfill(CX, CY + 119, WHITE);
	outtextxy(CX - 57, CY + 105, "Enter password");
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
		outtextxy(CX - 150, CY, "You entered wrong password for three times");
		for (step = 0; step <= 250; step += 50)
			beep(1042 + step, 250);
	}
}

/* asks for the password; exits the program after MAX_ATTEMPTS wrong tries */
void login(void)
{
	char saved[PASSWORD_SIZE], typed[PASSWORD_SIZE];
	int attempt;

	load_password(saved);

	for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
		draw_login_screen();
		read_word(38, 21, "", typed, sizeof typed);

		if (strcmp(typed, saved) == 0) {
			beep(260, 500);
			beep(360, 500);
			beep(460, 500);
			return;
		}

		if (attempt < MAX_ATTEMPTS) {
			/* show the message while the beep plays, then retry */
			full_screen_colour(RED);
			outtextxy(CX - 55, CY, "Wrong password");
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
			message_wait(20, 21, "You entered old password wrong :(");
		else if (strcmp(new_pw, confirm) != 0)
			message_wait(20, 21, "Password confirmation failed :(");
		else if (strcmp(saved, new_pw) == 0)
			message_wait(20, 21, "New password and old password are same :(");
		else if (!save_password(new_pw)) {
			message_wait(20, 21, "Unable to save the new password :(");
			return;
		} else {
			message_wait(20, 21, "New password saved :)");
			return;
		}
	}
}

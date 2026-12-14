/*
 * Putting a driver, a conductor and a vehicle on a trip.
 *
 * Each trip gets two files: TRIP_STAFF holds copies of the driver's and
 * the conductor's records (in that order) and TRIP_VEHICLE holds the
 * vehicle number as one line of text.
 */
#include "assign.h"
#include "staff.h"
#include "trip.h"
#include "ui.h"

#define LIST_FIRST_ROW 5
#define ROWS_PER_PAGE 18

#define VEHICLE_NO_SIZE 21
#define CARD_VALUE_WIDTH 20

static void list_page_header(const char *title)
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

	list_page_header(title);
	if (fp == NULL)
		return 0;

	while (fread(&s, sizeof s, 1, fp) == 1)
	{
		if (strcmp(s.profession, profession) != 0)
			continue;
		if (shown > 0 && shown % ROWS_PER_PAGE == 0)
		{
			wait_for_more();
			list_page_header(title);
		}
		staff_print_row(LIST_FIRST_ROW + shown % ROWS_PER_PAGE, &s);
		shown++;
	}
	fclose(fp);
	return shown;
}

/* returns 0 if the user gives up with 0 or Esc */
static int pick_staff(const char *profession, const char *title, struct staff *out)
{
	char message[64];
	int id;

	for (;;)
	{
		if (list_staff(profession, title) == 0)
		{
			sprintf(message, "No %s has been added to the staff record.", profession);
			message_wait(3, 24, message);
			return 0;
		}

		id = read_number(3, 24, "Enter ID to assign (0 to cancel) : ");
		if (id == 0 || input_cancelled())
			return 0;
		if (staff_find(id, out) && strcmp(out->profession, profession) == 0)
			return 1;

		sprintf(message, "Sorry! no %s with this ID was found.", profession);
		text_at(3, 26, message);
		wait_status("Press any key to try again.");
	}
}

static void assign_staff(void)
{
	struct trip t;
	struct staff driver, conductor;
	char staff_file[TRIP_FILENAME_SIZE], vehicle_file[TRIP_FILENAME_SIZE];
	char vehicle_no[VEHICLE_NO_SIZE];
	FILE *fp;

	if (!trip_prompt(&t))
		return;
	if (trip_is_past(&t))
	{
		layout_main();
		message_wait(17, 16, "Sorry! you can not assign staff to a past date.");
		return;
	}

	trip_filename(&t, TRIP_STAFF, staff_file);
	trip_filename(&t, TRIP_VEHICLE, vehicle_file);

	fp = fopen(staff_file, "rb");
	if (fp != NULL)
	{
		fclose(fp);
		layout_main();
		message_wait(18, 16, "Staff have already been assigned to this trip.");
		return;
	}

	if (!pick_staff("driver", "Driver's detail :", &driver))
		return;
	if (!pick_staff("conductor", "Conductor's detail :", &conductor))
		return;

	layout_main();
	/* the whole line, since plates have spaces in them, e.g. "Ba 1 Kha 2345" */
	read_text(24, 16, "Enter the vehicle number : ", vehicle_no, sizeof vehicle_no);
	if (input_cancelled())
		return;
	to_lower(vehicle_no);

	fp = fopen(staff_file, "wb");
	if (fp == NULL)
	{
		message_wait(24, 18, "Unable to save the assignment.");
		return;
	}
	fwrite(&driver, sizeof driver, 1, fp);
	fwrite(&conductor, sizeof conductor, 1, fp);
	fclose(fp);

	fp = fopen(vehicle_file, "w");
	if (fp != NULL)
	{
		fprintf(fp, "%s\n", vehicle_no);
		fclose(fp);
	}

	message_wait(24, 18, "Staff assigned :)");
}

/*
 * Prints text over two lines of CARD_VALUE_WIDTH columns, breaking at the
 * last space that fits: "Lakeside Road, Ward" / "No. 6, Pokhara".
 */
static void print_two_lines(int col, int row, const char *text)
{
	char first[CARD_VALUE_WIDTH + 1];
	int cut = CARD_VALUE_WIDTH;

	if ((int)strlen(text) <= CARD_VALUE_WIDTH)
	{
		gotoxy(col, row);
		printf("%s", text);
		return;
	}
	while (cut > 0 && text[cut] != ' ')
		cut--;
	if (cut == 0)
		cut = CARD_VALUE_WIDTH; /* one long word, so break it anywhere */

	memcpy(first, text, (size_t)cut);
	first[cut] = '\0';
	gotoxy(col, row);
	printf("%s", first);
	gotoxy(col, row + 1);
	printf("%s", fit(text + cut + (text[cut] == ' '), CARD_VALUE_WIDTH));
}

static void print_staff_card(int col, const char *role, const struct staff *s)
{
	char name[sizeof s->fname + sizeof s->lname];

	sprintf(name, "%s %s", s->fname, s->lname);
	squeeze_spaces(name);

	gotoxy(col, 13);
	printf("%s", role);
	gotoxy(col, 15);
	printf("ID           : %d", s->id);
	gotoxy(col, 16);
	printf("Name         : %s", fit(title_case(name), CARD_VALUE_WIDTH));
	gotoxy(col, 17);
	printf("Age          : %d", staff_age(s));
	gotoxy(col, 18);
	printf("Profession   : %s", title_case(s->profession));
	gotoxy(col, 19);
	printf("Blood group  : %s", upper_case(s->bloodgroup));
	gotoxy(col, 20);
	printf("Address      : ");
	print_two_lines(col + 15, 20, title_case(s->address));
	gotoxy(col, 22);
	printf("Phone number : %s", s->phno);
}

static void view_assigned_staff(void)
{
	struct trip t;
	struct staff s;
	char staff_file[TRIP_FILENAME_SIZE], vehicle_file[TRIP_FILENAME_SIZE];
	char vehicle_no[VEHICLE_NO_SIZE], description[TRIP_DESCRIPTION_SIZE];
	FILE *fp;
	int count = 0;

	if (!trip_prompt(&t))
		return;
	trip_filename(&t, TRIP_STAFF, staff_file);
	trip_filename(&t, TRIP_VEHICLE, vehicle_file);

	layout_main();
	fp = fopen(staff_file, "rb");
	if (fp == NULL)
	{
		message_wait(20, 18, "No staff has been assigned to this trip.");
		return;
	}
	while (count < 2 && fread(&s, sizeof s, 1, fp) == 1)
	{
		print_staff_card(count == 0 ? 6 : 44, count == 0 ? "Driver" : "Conductor", &s);
		count++;
	}
	fclose(fp);

	vehicle_no[0] = '\0';
	fp = fopen(vehicle_file, "r");
	if (fp != NULL)
	{
		if (fgets(vehicle_no, sizeof vehicle_no, fp) == NULL)
			vehicle_no[0] = '\0';
		vehicle_no[strcspn(vehicle_no, "\r\n")] = '\0';
		fclose(fp);
	}
	if (vehicle_no[0] == '\0')
		strcpy(vehicle_no, "n/a");

	trip_describe(&t, description);
	gotoxy(6, 23);
	printf("Trip         : %s", description);
	gotoxy(6, 24);
	printf("Vehicle no   : %s", upper_case(vehicle_no));
	press_any_key();
}

void assign_menu(void)
{
	for (;;)
	{
		layout_main();
		setcolor(YELLOW);
		outtextxy(CX - 115, CY + 30, "Assign staffs              [1]");
		outtextxy(CX - 115, CY + 50, "View assigned staffs       [2]");
		outtextxy(CX - 115, CY + 70, "Go back to main menu       [3]");
		setcolor(WHITE);
		text_at(26, 20, "Enter your choice : ");

		switch (getche())
		{
		case '1':
			assign_staff();
			break;
		case '2':
			view_assigned_staff();
			break;
		case '3':
			return;
		default:
			message_wait(34, 23, "Invalid choice!");
		}
		if (input_cancelled())
			return;
	}
}

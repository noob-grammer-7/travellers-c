/*
 * assign.c - assigning a driver, a conductor and a vehicle to a trip.
 *
 * For each trip the assigned staff (driver first, then conductor) are
 * stored in its TRIP_STAFF file and the vehicle number in its
 * TRIP_VEHICLE file.
 */
#include "assign.h"
#include "staff.h"
#include "trip.h"
#include "ui.h"

#define LIST_FIRST_ROW 5
#define ROWS_PER_PAGE  18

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

	while (fread(&s, sizeof s, 1, fp) == 1) {
		if (strcmp(s.profession, profession) != 0)
			continue;
		if (shown > 0 && shown % ROWS_PER_PAGE == 0) {
			wait_for_more();
			list_page_header(title);
		}
		staff_print_row(LIST_FIRST_ROW + shown % ROWS_PER_PAGE, &s);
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

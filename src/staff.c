/*
 * Adding, viewing, changing and deleting staff. Every record is a struct
 * staff written to STAFF_FILE with fwrite(), strings in lowercase.
 */
#include "staff.h"
#include "dates.h"
#include "ui.h"

#define ROWS_PER_PAGE 24

/* staff must be 16 to 100 years old */
#define MIN_AGE 16
#define MAX_AGE 100

/*
 * Worked out from the birth year, so it stays right as the years go by.
 * Records from before the birth year was asked for hold the age itself,
 * which is easy to tell apart because it's far below 1900.
 */
int staff_age(const struct staff *s)
{
	if (s->birth_year < 1900)
		return s->birth_year;
	return current_year() - s->birth_year;
}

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

/* the columns add up to 77 characters, so long names and addresses get cut */
#define STAFF_ROW_FORMAT "%-4s %-19s %-3s %-10s %-17s %-3s %s"

void staff_print_header(int row)
{
	gotoxy(3, row);
	printf(STAFF_ROW_FORMAT, "ID", "Name", "Age", "Profession", "Address", "BG", "Phone No");
}

void staff_print_row(int row, const struct staff *s)
{
	char id[8], age[8], name[sizeof s->fname + sizeof s->lname];

	sprintf(id, "%d", s->id);
	sprintf(age, "%d", staff_age(s));
	sprintf(name, "%s %s", s->fname, s->lname);
	squeeze_spaces(name);   /* no stray space when there is no last name */

	gotoxy(3, row);
	printf(STAFF_ROW_FORMAT, id, fit(title_case(name), 19), age, title_case(s->profession),
	       fit(title_case(s->address), 17), upper_case(s->bloodgroup), s->phno);
}

static const char *const form_labels[6] = {
	"Name         : ", "Profession   : ", "Born in (AD) : ",
	"Blood group  : ", "Phone number : ", "Address      : "
};

/* when updating, a field left empty keeps what was there */
static void take(char *field, const char *typed, int keep_old)
{
	if (!keep_old || typed[0] != '\0')
		strcpy(field, typed);
}

/*
 * Fills in everything but the ID, one field a row from (col, row). With
 * keep_old the labels are left out (the update screen has its own) and
 * pressing Enter on a field keeps the value already in *s.
 * Returns 0 if the birth year makes no sense.
 */
static int read_staff_form(struct staff *s, int col, int row, int keep_old)
{
	struct staff in;
	int k, year_kept;

	memset(&in, 0, sizeof in);
	for (k = 0; k < 6; k++)
		if (!keep_old)
			text_at(col, row + k, form_labels[k]);
	if (!keep_old)
		col += (int)strlen(form_labels[0]);

	read_name(col, row, "", in.fname, in.lname, sizeof in.fname, 80 - col);
	read_word(col, row + 1, "", in.profession, sizeof in.profession);
	in.birth_year = read_number(col, row + 2, "");
	read_word(col, row + 3, "", in.bloodgroup, sizeof in.bloodgroup);
	read_word(col, row + 4, "", in.phno, sizeof in.phno);
	read_text(col, row + 5, "", in.address, sizeof in.address);

	if (!keep_old || in.fname[0] != '\0') {
		strcpy(s->fname, in.fname);
		strcpy(s->lname, in.lname);   /* a new name replaces both parts */
	}
	take(s->profession, in.profession, keep_old);
	take(s->bloodgroup, in.bloodgroup, keep_old);
	take(s->phno, in.phno, keep_old);
	take(s->address, in.address, keep_old);

	year_kept = keep_old && in.birth_year == NO_INPUT;
	if (!year_kept)
		s->birth_year = in.birth_year;

	to_lower(s->fname);
	to_lower(s->lname);
	to_lower(s->profession);
	to_lower(s->bloodgroup);
	to_lower(s->phno);
	to_lower(s->address);

	/* a kept value is fine as it is, even an age saved by an older version */
	return year_kept ||
	       (s->birth_year >= current_year() - MAX_AGE &&
	        s->birth_year <= current_year() - MIN_AGE);
}

/* the record as it is now, on the left half of the update screen */
static void print_current_details(const struct staff *s, int row)
{
	char name[sizeof s->fname + sizeof s->lname], born[16];

	sprintf(name, "%s %s", s->fname, s->lname);
	squeeze_spaces(name);
	if (s->birth_year < 1900)
		sprintf(born, "age %d", s->birth_year);
	else
		sprintf(born, "%d", s->birth_year);

	gotoxy(3, row);     printf("%s%s", form_labels[0], fit(title_case(name), 21));
	gotoxy(3, row + 1); printf("%s%s", form_labels[1], title_case(s->profession));
	gotoxy(3, row + 2); printf("%s%s", form_labels[2], born);
	gotoxy(3, row + 3); printf("%s%s", form_labels[3], upper_case(s->bloodgroup));
	gotoxy(3, row + 4); printf("%s%s", form_labels[4], s->phno);
	gotoxy(3, row + 5); printf("%s%s", form_labels[5], fit(title_case(s->address), 21));
}

/*
 * The last ID handed out is kept in STAFF_ID_FILE, so deleting the newest
 * employee doesn't free their ID for someone else. Trips keep copies of
 * the staff assigned to them, and a reused ID would point at the wrong person.
 */
static int last_issued_id(void)
{
	FILE *fp = fopen(STAFF_ID_FILE, "r");
	int id = 0;

	if (fp != NULL) {
		if (fscanf(fp, "%d", &id) != 1 || id < 0)
			id = 0;
		fclose(fp);
	}
	return id;
}

static void save_issued_id(int id)
{
	FILE *fp = fopen(STAFF_ID_FILE, "w");

	if (fp != NULL) {
		fprintf(fp, "%d\n", id);
		fclose(fp);
	}
}

/* one more than the highest ID ever used, so IDs start at 1 */
static int next_staff_id(void)
{
	struct staff s;
	FILE *fp = fopen(STAFF_FILE, "rb");
	int highest = last_issued_id();

	if (fp != NULL) {
		while (fread(&s, sizeof s, 1, fp) == 1)
			if (s.id > highest)
				highest = s.id;
		fclose(fp);
	}
	return highest + 1;
}

static void add_staff(void)
{
	struct staff s;
	char message[48];
	FILE *fp;
	int valid;

	do {
		layout_main();
		text_at(26, 12, "Enter staff detail");
		memset(&s, 0, sizeof s);

		s.id = next_staff_id();
		gotoxy(26, 14);
		printf("Id           : %d  (given automatically)", s.id);

		valid = read_staff_form(&s, 26, 15, 0);
		if (input_cancelled())
			return;
		if (!valid)
			text_at(26, 22, "Invalid birth year. Detail not added.");
		else if ((fp = fopen(STAFF_FILE, "ab")) == NULL)
			text_at(26, 22, "Unable to open the staff record.");
		else {
			fwrite(&s, sizeof s, 1, fp);
			fclose(fp);
			save_issued_id(s.id);
			sprintf(message, "Details added with ID %d.", s.id);
			text_at(26, 22, message);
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

	if (fp != NULL) {
		while (fread(&s, sizeof s, 1, fp) == 1) {
			if (shown > 0 && shown % ROWS_PER_PAGE == 0) {
				wait_for_more();
				blank_screen();
				staff_print_header(2);
			}
			staff_print_row(4 + shown % ROWS_PER_PAGE, &s);
			shown++;
		}
		fclose(fp);
	}

	if (shown == 0)
		text_at(18, 13, "Details of employees have not been added yet.");
	press_any_key();
}

/* overwrites the record where it is, so the order of the file stays the same */
static void modify_staff(void)
{
	struct staff s;
	FILE *fp;
	int id, found = 0;

	layout_main();
	id = read_number(24, 13, "Enter staff ID to modify : ");
	if (input_cancelled())
		return;

	fp = fopen(STAFF_FILE, "r+b");
	if (fp == NULL) {
		message_wait(18, 16, "Details of employees have not been added yet.");
		return;
	}
	while (!found && fread(&s, sizeof s, 1, fp) == 1)
		found = s.id == id;
	if (!found) {
		fclose(fp);
		message_wait(20, 16, "No details of employee found with this ID.");
		return;
	}

	/* current details on the left, new ones typed on the right of the same rows */
	layout_main();
	gotoxy(14, 12);
	printf("Updating ID %d. Press Enter on a line to keep it as it is.", id);
	text_at(3, 14, "Current details");
	text_at(41, 14, "New details");
	print_current_details(&s, 15);
	if (!read_staff_form(&s, 41, 15, 1)) {
		fclose(fp);
		if (!input_cancelled())
			message_wait(26, 23, "Invalid birth year. Detail not modified.");
		return;
	}

	fseek(fp, -(long)sizeof s, SEEK_CUR);
	fwrite(&s, sizeof s, 1, fp);
	fclose(fp);
	message_wait(30, 23, "Detail modified.");
}

/* copies every other record into a temporary file, which then takes the old one's place */
static void delete_staff(void)
{
	struct staff s;
	FILE *in, *out;
	int id, found = 0;

	layout_main();
	id = read_number(24, 13, "Enter staff ID to delete : ");
	if (input_cancelled())
		return;

	in = fopen(STAFF_FILE, "rb");
	if (in == NULL) {
		message_wait(18, 16, "Details of employees have not been added yet.");
		return;
	}
	out = fopen(STAFF_TEMP_FILE, "wb");
	if (out == NULL) {
		fclose(in);
		message_wait(24, 16, "Unable to update the staff record.");
		return;
	}

	while (fread(&s, sizeof s, 1, in) == 1) {
		if (s.id == id)
			found = 1;
		else
			fwrite(&s, sizeof s, 1, out);
	}
	fclose(in);
	fclose(out);

	if (found) {
		remove(STAFF_FILE);
		rename(STAFF_TEMP_FILE, STAFF_FILE);
		message_wait(26, 16, "Detail removed successfully.");
	} else {
		remove(STAFF_TEMP_FILE);
		message_wait(26, 16, "No details found with this ID.");
	}
}

void staff_menu(void)
{
	for (;;) {
		layout_main();
		setcolor(YELLOW);
		outtextxy(CX - 115, CY + 20, "Add new staff details    [1]");
		outtextxy(CX - 115, CY + 40, "View staff details       [2]");
		outtextxy(CX - 115, CY + 60, "Modify staff detail      [3]");
		outtextxy(CX - 115, CY + 80, "Delete staff detail      [4]");
		outtextxy(CX - 115, CY + 100, "Go back to main menu     [5]");
		setcolor(WHITE);
		text_at(26, 22, "Enter your choice : ");

		switch (getche()) {
		case '1': add_staff();    break;
		case '2': view_staff();   break;
		case '3': modify_staff(); break;
		case '4': delete_staff(); break;
		case '5': return;
		default:  message_wait(34, 24, "Invalid choice!");
		}
		if (input_cancelled())
			return;
	}
}

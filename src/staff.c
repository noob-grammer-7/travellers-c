/*
 * staff.c - adding, viewing, modifying and deleting staff records.
 */
#include "staff.h"
#include "ui.h"

#define ROWS_PER_PAGE 24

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
			if (shown > 0 && shown % ROWS_PER_PAGE == 0)
			{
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

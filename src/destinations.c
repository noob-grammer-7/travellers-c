/*
 * destinations.c - the list of destinations, kept in DESTINATION_FILE.
 *
 * The list starts empty: the admin adds every destination from the main
 * menu. The file is plain text with one destination per line, its
 * two-digit code then its name in lowercase, e.g. "01 pokhara".
 */
#include "destinations.h"
#include "ui.h"

#define COLUMN_ROWS   18
#define PER_PAGE      (2 * COLUMN_ROWS)

static struct destination_record list[MAX_DESTINATIONS];
static int count = 0;
static int loaded = 0;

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

static int save(void)
{
	FILE *fp = fopen(DESTINATION_FILE, "w");
	int k;

	if (fp == NULL)
		return 0;
	for (k = 0; k < count; k++)
		fprintf(fp, "%s %s\n", list[k].code, list[k].name);
	fclose(fp);
	return 1;
}

static const struct destination_record *find_name(const char *name)
{
	int k;

	for (k = 0; k < count; k++)
		if (same_name(list[k].name, name))
			return &list[k];
	return NULL;
}

static int add_record(const char *name)
{
	int k, code, highest = 0;

	if (count >= MAX_DESTINATIONS)
		return 0;
	for (k = 0; k < count; k++)
		if (atoi(list[k].code) > highest)
			highest = atoi(list[k].code);
	code = highest + 1;
	if (code > 99)
		return 0;

	list[count].code[0] = (char)('0' + code / 10);
	list[count].code[1] = (char)('0' + code % 10);
	list[count].code[2] = '\0';
	tidy_name(name, list[count].name);
	count++;
	return 1;
}

/* reads the "code name" lines of DESTINATION_FILE, skipping bad ones */
static void load(void)
{
	char line[DEST_CODE_SIZE + DEST_NAME_SIZE + 8];
	FILE *fp;

	if (loaded)
		return;
	loaded = 1;

	fp = fopen(DESTINATION_FILE, "r");
	if (fp == NULL)
		return;
	while (count < MAX_DESTINATIONS && fgets(line, sizeof line, fp) != NULL) {
		line[strcspn(line, "\r\n")] = '\0';
		if (!isdigit((unsigned char)line[0]) || !isdigit((unsigned char)line[1])
		    || line[2] != ' ' || line[3] == '\0')
			continue;
		list[count].code[0] = line[0];
		list[count].code[1] = line[1];
		list[count].code[2] = '\0';
		tidy_name(line + 3, list[count].name);
		count++;
	}
	fclose(fp);
}

int destination_count(void)
{
	load();
	return count;
}

const struct destination_record *destination_at(int index)
{
	load();
	return index >= 0 && index < count ? &list[index] : NULL;
}

const struct destination_record *destination_by_code(const char *code)
{
	int k;

	load();
	for (k = 0; k < count; k++)
		if (strcmp(list[k].code, code) == 0)
			return &list[k];
	return NULL;
}

const struct destination_record *destination_by_name(const char *name)
{
	char tidy[DEST_NAME_SIZE];

	load();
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
	if (!save()) {
		count--;
		return -1;
	}
	*out = &list[count - 1];
	return 1;
}

static void draw_page(const char *title, int first)
{
	int k;

	layout_plain();
	text_at(30, 2, title);
	for (k = first; k < count && k < first + PER_PAGE; k++) {
		gotoxy((k - first) < COLUMN_ROWS ? 8 : 44, 4 + (k - first) % COLUMN_ROWS);
		printf("%3d. %s", k + 1, title_case(list[k].name));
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

	load();
	if (count == 0) {
		layout_main();
		message_wait(16, 16, "No destinations yet. Add one from the main menu [8].");
		return 0;
	}

	for (;;) {
		for (first = 0; ; first += PER_PAGE) {
			draw_page(title, first);
			if (first + PER_PAGE >= count)
				break;
			wait_for_more();
		}

		read_text(8, 23, "Destination number or name (0 to cancel) : ", typed, sizeof typed);
		if (all_digits(typed)) {
			number = atoi(typed);
			if (number == 0)
				return 0;
			if (number <= count) {
				*out = &list[number - 1];
				return 1;
			}
		} else if ((*out = destination_by_name(typed)) != NULL)
			return 1;

		text_at(8, 25, "Unknown destination.");
		wait_status("Press any key to try again.");
	}
}

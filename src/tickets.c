/*
 * tickets.c - ticket prices per location, kept in TICKET_FILE.
 */
#include "tickets.h"
#include "ui.h"

#define FIRST_ROW     16
#define ROWS_PER_PAGE 8

static void price_page_header(void)
{
	layout_main();
	gotoxy(22, FIRST_ROW - 1);
	printf("%-6s%-24s%s", "S.N.", "Destination", "Price");
}

void show_ticket_prices(void)
{
	FILE *fp = fopen(TICKET_FILE, "rb");
	struct ticket t;
	int shown = 0;

	price_page_header();
	if (fp == NULL) {
		message_wait(27, FIRST_ROW + 2, "No ticket price has been added.");
		return;
	}

	while (fread(&t, sizeof t, 1, fp) == 1) {
		if (shown > 0 && shown % ROWS_PER_PAGE == 0) {
			getch();
			price_page_header();
		}
		gotoxy(22, FIRST_ROW + shown % ROWS_PER_PAGE);
		printf("%-6d%-24sRs.%d", shown + 1, t.location, t.price);
		shown++;
	}
	fclose(fp);
	getch();
}

/* adds a location, or updates its price if it is already listed */
void set_ticket_price(void)
{
	struct ticket entry, existing;
	FILE *fp;
	int found = 0;

	layout_main();
	memset(&entry, 0, sizeof entry);
	read_word(32, 17, "Location : ", entry.location, sizeof entry.location);
	strupr(entry.location);
	entry.price = read_number(32, 18, "Price    : ");

	if (entry.location[0] == '\0' || entry.price < 0) {
		message_wait(32, 21, "Invalid detail.");
		return;
	}

	fp = fopen(TICKET_FILE, "r+b");
	if (fp != NULL) {
		while (!found && fread(&existing, sizeof existing, 1, fp) == 1)
			found = strcmp(existing.location, entry.location) == 0;
		if (found)
			fseek(fp, -(long)sizeof existing, SEEK_CUR);
		else
			fseek(fp, 0L, SEEK_END);
	} else
		fp = fopen(TICKET_FILE, "wb");

	if (fp == NULL) {
		message_wait(32, 21, "Unable to save the detail.");
		return;
	}
	fwrite(&entry, sizeof entry, 1, fp);
	fclose(fp);
	message_wait(32, 21, found ? "Price updated." : "Detail added.");
}

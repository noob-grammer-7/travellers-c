/*
 * Ticket prices. Each one is a struct ticket in TICKET_FILE, looked up by
 * the destination's name in lowercase.
 */
#include "tickets.h"
#include "destinations.h"
#include "ui.h"

#define FIRST_ROW     5
#define ROWS_PER_PAGE 20

/* -1 means no price has been set */
static int find_price(const char *name)
{
	struct ticket t;
	FILE *fp = fopen(TICKET_FILE, "rb");
	int price = -1;

	if (fp == NULL)
		return -1;
	while (price < 0 && fread(&t, sizeof t, 1, fp) == 1)
		if (strcmp(t.location, name) == 0)
			price = t.price;
	fclose(fp);
	return price;
}

/* overwrites the old price if there is one, otherwise adds it at the end */
static int save_price(const char *name, int price)
{
	struct ticket entry, existing;
	FILE *fp;
	int found = 0;

	memset(&entry, 0, sizeof entry);
	strncpy(entry.location, name, sizeof entry.location - 1);
	entry.price = price;

	fp = fopen(TICKET_FILE, "r+b");
	if (fp != NULL) {
		while (!found && fread(&existing, sizeof existing, 1, fp) == 1)
			found = strcmp(existing.location, entry.location) == 0;
		fseek(fp, found ? -(long)sizeof existing : 0L, found ? SEEK_CUR : SEEK_END);
	} else
		fp = fopen(TICKET_FILE, "wb");

	if (fp == NULL)
		return 0;
	fwrite(&entry, sizeof entry, 1, fp);
	fclose(fp);
	return 1;
}

static void list_page_header(void)
{
	layout_plain();
	text_at(30, 2, "Destinations and prices");
	gotoxy(20, FIRST_ROW - 1);
	printf("%-6s%-24s%s", "S.N.", "Destination", "Price");
}

void show_destinations(void)
{
	const struct destination_record *d;
	int k, price, total = destination_count();

	if (total == 0) {
		layout_main();
		message_wait(14, 16, "No destinations yet. Add one from the main menu [8].");
		return;
	}

	list_page_header();
	for (k = 0; k < total; k++) {
		if (k > 0 && k % ROWS_PER_PAGE == 0) {
			wait_for_more();
			list_page_header();
		}
		d = destination_at(k);
		price = find_price(d->name);
		gotoxy(20, FIRST_ROW + k % ROWS_PER_PAGE);
		if (price >= 0)
			printf("%-6d%-24sRs.%d", k + 1, title_case(d->name), price);
		else
			printf("%-6d%-24s%s", k + 1, title_case(d->name), "not set");
	}
	press_any_key();
}

/* the price is checked by the caller */
static void store_price(const char *name, int price, int row)
{
	if (price < 0)
		message_wait(22, row + 2, "Invalid price. Price not saved.");
	else if (!save_price(name, price))
		message_wait(22, row + 2, "Unable to save the price.");
	else
		message_wait(22, row + 2, "Price saved.");
}

/* for a destination that's already listed, this offers to change its price instead */
void add_destination(void)
{
	const struct destination_record *d;
	char name[DEST_NAME_SIZE];
	int price;

	layout_main();
	read_text(22, 14, "Destination name   : ", name, sizeof name);
	if (input_cancelled())
		return;
	if (name[0] == '\0') {
		message_wait(22, 16, "No name entered.");
		return;
	}

	d = destination_by_name(name);
	if (d != NULL) {
		gotoxy(22, 16);
		printf("%s is already listed.", title_case(d->name));
		price = find_price(d->name);
		gotoxy(22, 17);
		if (price >= 0)
			printf("Current price      : Rs.%d", price);
		else
			printf("Current price      : not set");

		if (!ask_yes_no(22, 19, "Do you want to update the price [y/n] ? ")) {
			press_any_key();
			return;
		}
		price = read_number(22, 21, "Ticket price (Rs.) : ");
		if (!input_cancelled())
			store_price(d->name, price, 21);
		return;
	}

	/* the destination is only saved once the price is in, so Esc leaves nothing behind */
	price = read_number(22, 16, "Ticket price (Rs.) : ");
	if (input_cancelled())
		return;
	if (destination_add(name, &d) < 0) {
		message_wait(22, 18, "Cannot add more destinations.");
		return;
	}
	gotoxy(22, 18);
	printf("New destination added: %s", title_case(d->name));
	store_price(d->name, price, 18);
}

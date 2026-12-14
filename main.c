/* Traveller's: bus ticket booking and staff management. */
#include "src/ui.h"
#include "src/dates.h"
#include "src/password.h"
#include "src/staff.h"
#include "src/assign.h"
#include "src/booking.h"
#include "src/tickets.h"

static void draw_main_menu(void)
{
	layout_main();
	draw_dots();

	setcolor(YELLOW);
	outtextxy(CX - 250, 190, "Staff details            [1]");
	outtextxy(CX - 250, 220, "Assigning staff          [2]");
	outtextxy(CX - 250, 250, "View Passenger Record    [3]");
	outtextxy(CX - 250, 280, "Book ticket              [4]");
	outtextxy(CX - 250, 310, "Cancel Ticket            [5]");

	outtextxy(CX + 50, 190, "Seat availability         [6]");
	outtextxy(CX + 50, 220, "Destinations & prices     [7]");
	outtextxy(CX + 50, 250, "Add destination / price   [8]");
	outtextxy(CX + 50, 280, "Change password           [9]");
	outtextxy(CX + 50, 310, "Quit                      [q]");

	setcolor(WHITE);
	line(CX, 190, CX, 320);
	text_at(29, 22, "What do you want to do? ");
}

int main(void)
{
	int gd = DETECT, gm;

	/* Turbo C needs the BGI folder; the compat layer ignores it */
	initgraph(&gd, &gm, "C:\\TURBOC3\\BGI");

	read_today();
	login();

	for (;;) {
		clear_cancelled();   /* Esc in any form ends up back here */
		draw_main_menu();

		switch (tolower(getche())) {
		case '1': staff_menu();         break;
		case '2': assign_menu();        break;
		case '3': view_passengers();    break;
		case '4': book_ticket();        break;
		case '5': cancel_ticket();      break;
		case '6': show_availability();  break;
		case '7': show_destinations();  break;
		case '8': add_destination();    break;
		case '9': change_password();    break;
		case 'q':
			closegraph();
			return 0;
		default:
			message_wait(34, 26, "Invalid choice!");   /* below the dots */
		}
	}
}

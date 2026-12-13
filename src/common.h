/*
 * common.h - constants and record layouts shared by every module.
 */
#ifndef TRAVELLERS_COMMON_H
#define TRAVELLERS_COMMON_H

/* screen frame used by all layouts */
#define SCREEN_RIGHT  639
#define SCREEN_BOTTOM 400
#define CX (SCREEN_RIGHT / 2)
#define CY (SCREEN_BOTTOM / 2)

/* data files (stored in the program's working folder) */
#define STAFF_FILE       "staff.det"
#define STAFF_TEMP_FILE  "staff_dup"
#define TICKET_FILE      "ticket"
#define CANCEL_TEMP_FILE "cancel.txt"
#define PASSWORD_FILE    "pw.dt"
#define DEFAULT_PASSWORD "pass"

/* bus layout: side A has seats 1-19, side B has seats 1-21 */
#define SIDE_A_SEATS 19
#define SIDE_B_SEATS 21
#define TOTAL_SEATS  (SIDE_A_SEATS + SIDE_B_SEATS)

/*
 * These records are saved to disk with fwrite(), so changing a field
 * would make existing data files unreadable.
 */
struct passenger {
	int seat;
	char name1[20], name2[20], dtn[40], side[2];
};

struct staff {
	int age, id;
	char fname[20], lname[20], bloodgroup[4], address[40], phno[15], profession[10];
};

struct ticket {
	char location[20];
	int price;
};

#endif

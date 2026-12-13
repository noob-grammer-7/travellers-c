/*
 * common.h - constants and record layouts shared by every module.
 */
#ifndef TRAVELLERS_COMMON_H
#define TRAVELLERS_COMMON_H

/*
 * Screen frame used by all layouts (640x480). The layouts are drawn
 * around (CX, CY); the strip below STATUS_TOP is the status bar, where
 * "Press any key to continue." and similar prompts appear.
 */
#define SCREEN_RIGHT  639
#define SCREEN_BOTTOM 479
#define CX            319
#define CY            200
#define STATUS_TOP    440
#define STATUS_ROW    29   /* text row inside the status bar */

/*
 * Data files, stored in the program's working folder.
 * Binary record files end in .dat (or .tmp while being rewritten),
 * plain text files end in .txt.
 */
#define STAFF_FILE       "staff.dat"
#define STAFF_TEMP_FILE  "staff.tmp"
#define TICKET_FILE      "prices.dat"
#define CANCEL_TEMP_FILE "cancel.tmp"
#define PASSWORD_FILE    "password.dat"
#define DESTINATION_FILE "destinations.txt"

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

/* the login password, stored scrambled (see password.c) */
#define CREDENTIAL_SIZE 40

struct credential {
	char password[CREDENTIAL_SIZE];
};

struct ticket {
	char location[20];   /* destination name, lowercase */
	int price;
};

/* code: two digits, 01-99, given in the order destinations are added */
#define DEST_CODE_SIZE 3
#define DEST_NAME_SIZE 20

struct destination_record {
	char code[DEST_CODE_SIZE];
	char name[DEST_NAME_SIZE];
};

#endif

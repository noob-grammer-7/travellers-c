/* Constants and record layouts that every part of the program uses. */
#ifndef TRAVELLERS_COMMON_H
#define TRAVELLERS_COMMON_H

/*
 * The screen is 640x480 and the layouts are drawn around (CX, CY). The
 * strip below STATUS_TOP is the status bar, where prompts such as
 * "Press any key to continue." show up.
 */
#define SCREEN_RIGHT  639
#define SCREEN_BOTTOM 479
#define CX            319
#define CY            200
#define STATUS_TOP    440
#define STATUS_ROW    29   /* text row inside the status bar */

/*
 * Data files go in whatever folder the program runs from. Binary records
 * end in .dat (.tmp while one is being rewritten), plain text in .txt.
 */
#define STAFF_FILE       "staff.dat"
#define STAFF_ID_FILE    "staff_id.txt"
#define STAFF_TEMP_FILE  "staff.tmp"
#define TICKET_FILE      "prices.dat"
#define CANCEL_TEMP_FILE "cancel.tmp"
#define PASSWORD_FILE    "password.dat"
#define DESTINATION_FILE "destinations.txt"
#define BOOKINGS_FOLDER  "bookings"   /* each trip's bookings file goes in here */

/* bus layout: side A has seats 1-19, side B has seats 1-21 */
#define SIDE_A_SEATS 19
#define SIDE_B_SEATS 21
#define TOTAL_SEATS  (SIDE_A_SEATS + SIDE_B_SEATS)

/*
 * These structs are written to disk as they are with fwrite(), so changing
 * a field would make the old data files unreadable.
 */
struct passenger {
	int seat;
	char name1[20], name2[20], dtn[40], side[2];   /* dtn is the trip's destination */
};

/*
 * birth_year (AD) sits where an age used to be. Both are ints, so staff
 * files saved by older versions still load; see staff_age().
 */
struct staff {
	int birth_year, id;
	char fname[20], lname[20], bloodgroup[4], address[40], phno[15], profession[10];
};

/* the login password, saved scrambled (see password.c) */
#define CREDENTIAL_SIZE 40

struct credential {
	char password[CREDENTIAL_SIZE];
};

struct ticket {
	char location[20];   /* destination name, lowercase */
	int price;
};

/* codes run 01-99 in the order the destinations were added */
#define DEST_CODE_SIZE 3
#define DEST_NAME_SIZE 20

struct destination_record {
	char code[DEST_CODE_SIZE];
	char name[DEST_NAME_SIZE];
};

#endif

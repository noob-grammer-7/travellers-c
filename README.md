# Traveller's

A bus ticket booking and staff management system written in C. It uses a
Turbo C–style graphical interface (`graphics.h`, `conio.h`) and runs on
Windows through a small compatibility layer, so it builds with a modern
MinGW-w64 `gcc`.

## Table of contents

- [Features](#features)
- [Requirements](#requirements)
- [Getting started](#getting-started)
- [Usage](#usage)
- [Project structure](#project-structure)
- [Data files](#data-files)
- [Known limitations](#known-limitations)

## Features

- **Password-protected login**: you set the password on the first run; three
  wrong attempts lock the program out. Passwords show as `*` while you type
  them and are saved in a binary file. A moving-bus loading screen plays
  after a successful login.
- **Staff records**: add, view, modify and delete drivers, conductors and other staff.
  Each new employee gets the next free ID automatically, shown once they're added.
- **Staff assignment**: assign a driver, a conductor and a vehicle number to a trip.
- **Ticket booking**: book a seat on a graphical seat map and cancel bookings.
  Each trip's bookings are saved in its own file in the `bookings` folder.
- **Seat availability**: see free and reserved seats for any trip.
- **Passenger records**: list everyone booked on a trip.
- **Destinations**: add your own destinations and set a ticket price for each.
  Adding a destination that already exists offers to update its price.
- **Date checks**: today's date is read from the computer's clock, and past
  trips can't be booked or assigned staff.

A trip is a destination, a date and a departure time (morning, day or
night). No destinations are built in: the admin adds each one, up to 99,
from the main menu. The bus has 40 seats:
19 on side A and 21 on side B.

## Requirements

- Windows
- [MinGW-w64](https://www.mingw-w64.org/) `gcc` on your `PATH`

No external graphics library is needed. The files in `compat/` provide the
Turbo C functions on top of the Windows GDI.

## Getting started

Clone or download the project, then build it from the project folder by
running:

```bat
build.bat
```

or by running the compiler directly:

```bat
gcc -Wall -Wextra -Icompat main.c src\ui.c src\dates.c src\trip.c src\destinations.c src\password.c src\staff.c src\assign.c src\seatmap.c src\booking.c src\tickets.c compat\turboc.c -o build\travellers.exe -lgdi32 -luser32
```

Then start the program:

```bat
build\travellers.exe
```

The program opens a 1260×840 window: the 640×480 Turbo C screen is
enlarged by 7/4 and then stretched a little wider (9/8). To change the
size, edit `SCALE_NUM`/`SCALE_DEN` (overall size) and `WIDEN_NUM`/`WIDEN_DEN`
(extra width) in `compat/turboc.c`; `WIDEN` `1`/`1` keeps the original 4:3
shape.

### In VS Code

- **Terminal:** open a terminal (`` Ctrl+` ``) and run `.\build.bat`, then
  `build\travellers.exe`.
- **C/C++ Compile Run extension:** `.vscode/settings.json` already lists
  every module to link. Open `main.c` and press `F6`. The program is built
  into `output\` and runs from there, so its data files are created in
  `output\` too.

## Usage

1. **Set a password or log in.** On the first run you are asked to choose a
   password. After that, enter it to log in. You can change it from the main
   menu.
2. **Choose an option from the main menu** by pressing its key:

   | Key | Option                  |
   | --- | ----------------------- |
   | `1` | Staff details           |
   | `2` | Assign staff to a trip  |
   | `3` | View passenger record   |
   | `4` | Book a ticket           |
   | `5` | Cancel a ticket         |
   | `6` | Seat availability       |
   | `7` | Destinations & prices   |
   | `8` | Add destination / price |
   | `9` | Change password         |
   | `q` | Quit                    |

On the first run the destination list is empty, so add destinations with
`8` before booking tickets or assigning staff. Options that work on a trip
first show the list of destinations: type its number or its name. Then
enter the date and the departure time.

Trip dates are entered as a four-digit year, month and day (for example
`2027`, `1`, `5` for 5 January 2027). Every year is typed in full, including
a staff member's birth year. Make sure the computer's date is
correct: it decides which trips are in the past.

Typed input is confirmed with **Enter**. Menu choices respond to a single
key press. Text can be typed in any letter case. When a task is finished,
the status bar at the bottom of the window shows **Press any key to
continue.**

### Typing names, addresses and other text

- **Names** are typed on one line. The first word is saved as the first
  name and the rest as the last name, so `Ram Bahadur Thapa` and a single
  name both work.
- **Addresses, vehicle numbers and destination names** can have several
  words, e.g. `Lakeside Road, Pokhara` or
  `Ba 1 Kha 2345`. Extra spaces are removed.
- **Staff IDs** aren't typed: the next number is given automatically, and
  an ID is never reused, even after that employee is deleted.
- **Birth year** is asked for in AD (e.g. `1990`) instead of the age, and
  the age shown in the staff list is worked out from it. Staff have to be
  16 to 100 years old.
- **Single-word fields** are birth year, profession, blood group, phone number
  and seat side. Anything after the first word is ignored.

### Booking a ticket

Option `4` asks for the trip first: destination, date and departure time.
Then pick a free (green) seat on the map and type its number, the side
(`A` or `B`) and the passenger's name. The passenger's destination is the
trip's destination, so it isn't asked for again. The seat turns red once
the ticket is booked.

### Updating a staff member

Option `3` in the staff menu shows the current details on the left and
asks for the new ones on the right. Press **Enter** on an empty line to
keep that value as it is, so you only type what changes. A new name
replaces both the first and the last name.

### Cancelling with Esc

Press **Esc** in any box you are typing in to cancel what you are doing.
That includes adding or changing staff, assigning staff and a vehicle,
booking or cancelling a ticket, adding a destination or price, choosing a
trip and changing the password. The status bar shows **Operation
cancelled. Press any key to go to the main menu.** The entry you
were typing is not saved (anything you had already finished, such as an
earlier ticket booked on the same screen, stays saved), and the next key
takes you back to the main menu.

Esc does nothing on the login screen or when setting the first password,
because there is no main menu to go back to yet.

### Changing the password

Option `9` asks for the old password, the new one and the new one again,
showing `*` for each key. You get one try: if the old password is wrong,
the new one is empty, the two new ones don't match, the new one is the
same as the old one or it can't be saved, the screen says why and you go
back to the main menu with the old password unchanged.

## Project structure

```text
travellers-c/
├── main.c            Start-up and main menu
├── build.bat         Build script
├── src/
│   ├── common.h      Screen size, data file names and record layouts
│   ├── ui.c/.h       Screen layouts and input helpers
│   ├── dates.c/.h    Date validation; today's date from the system clock
│   ├── trip.c/.h     Destination, date and departure prompt; data filenames
│   ├── destinations.c/.h  Destination list and picker
│   ├── password.c/.h Password setup, login, loading screen, password change
│   ├── staff.c/.h    Add, view, modify and delete staff
│   ├── assign.c/.h   Assign a driver, conductor and vehicle to a trip
│   ├── seatmap.c/.h  Bus seat map
│   ├── booking.c/.h  Book, cancel and list tickets; seat availability
│   └── tickets.c/.h  Destinations and ticket prices screens
└── compat/           Turbo C graphics.h, conio.h, dos.h and dir.h for Windows
```

## Data files

All data is stored in the folder the program is started from: the project
folder when you run `build\travellers.exe` from there, or `output\` when
you use the Compile Run extension. Bookings go in a `bookings` folder
inside it, which the program creates the first time it needs it. Files that hold binary records end in
`.dat`; plain text files end in `.txt`. They are listed in `.gitignore`,
so your data and password are never committed.

Every file except `password.dat` stores its text in lowercase. The program
formats it only when showing it: names, places and professions in Title
Case; blood groups, vehicle numbers and seat sides in capitals.

| File               | Contents                                            |
| ------------------ | --------------------------------------------------- |
| `password.dat`     | Login password (one binary record, scrambled)       |
| `staff.dat`        | Staff records                                       |
| `staff_id.txt`     | The last staff ID given out                         |
| `destinations.txt` | Destinations, one `<code> <name>` per line          |
| `prices.dat`       | Ticket prices per destination                       |
| `bookings\`        | One bookings file per trip (`.dat`)                 |
| Other trip files   | Assigned staff (`.dat`) and vehicle number (`.txt`) |

Each trip has its own files, named in lowercase
`<yy><month letter><dd><kind><destination><departure>.<ext>`, where `yy`
is the last two digits of the year:

- **Month letter:** `a` for January through `l` for December.
- **Kind:** `p` for passengers, `s` for assigned staff, `v` for the vehicle number.
- **Destination:** the destination's two-digit code (`01`–`99`), given in
  the order destinations are added.
- **Departure:** `m` (morning), `d` (day) or `n` (night).

For example, `bookings\25f03p01m.dat` holds the passengers for the
morning bus to the first destination added on 3 June 2025, and
`25f03v01m.txt` the number of the vehicle on that trip.

Earlier versions kept the bookings files next to the other data files.
Any such file is moved into `bookings\` automatically the first time its
trip is opened.

## Known limitations

- Windows only.
- The password file is scrambled, not encrypted: it only stops the password
  being read in a text editor.
- Trip dates must be between 2000 and 2099, because the trip files only
  hold the last two digits of the year.
- Up to 99 destinations can be added, and they can't be renamed or removed
  from within the program.
- A passenger's name can be at most 21 characters long, so that it fits
  beside the seat map on the booking screen.
- Long names and addresses are shortened with `..` in the staff list.

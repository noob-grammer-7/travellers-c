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
  wrong attempts lock the program out. A moving-bus loading screen plays
  after a successful login.
- **Staff records**: add, view, modify and delete drivers, conductors and other staff.
- **Staff assignment**: assign a driver, a conductor and a vehicle number to a trip.
- **Ticket booking**: book a seat on a graphical seat map and cancel bookings.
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

In VS Code, the **C/C++ Compile Run** extension is already configured in
`.vscode/settings.json` to link all modules.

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

Trip dates are entered as a two-digit year, month and day (for example
`27`, `1`, `5` for 5 January 2027). Make sure the computer's date is
correct: it decides which trips are in the past.

Typed input is confirmed with **Enter**. Menu choices respond to a single
key press. Text can be typed in any letter case. When a task is finished,
the status bar at the bottom of the window shows **Press any key to
continue.**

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
└── compat/           Turbo C graphics.h, conio.h and dos.h for Windows
```

## Data files

All data is stored in the folder the program is started from. Files that
hold binary records end in `.dat`; plain text files end in `.txt`.

Every file except `password.dat` stores its text in lowercase. The program
formats it only when showing it: names, places and professions in Title
Case; blood groups, vehicle numbers and seat sides in capitals.

| File               | Contents                                                      |
| ------------------ | ------------------------------------------------------------- |
| `password.dat`     | Login password (binary record, scrambled)                     |
| `staff.dat`        | Staff records                                                 |
| `destinations.txt` | Destinations, one `<code> <name>` per line                    |
| `prices.dat`       | Ticket prices per destination                                 |
| Trip files         | Bookings and assigned staff (`.dat`), vehicle number (`.txt`) |

Each trip has its own files, named in lowercase
`<yy><month letter><dd><kind><destination><departure>.<ext>`:

- **Month letter:** `a` for January through `l` for December.
- **Kind:** `p` for passengers, `s` for assigned staff, `v` for the vehicle number.
- **Destination:** the destination's two-digit code (`01`–`99`), given in
  the order destinations are added.
- **Departure:** `m` (morning), `d` (day) or `n` (night).

For example, `25f03p01m.dat` holds the passengers for the morning bus to
the first destination added on 3 June 2025, and `25f03v01m.txt` the number
of the vehicle on that trip.

## Known limitations

- Windows only.
- The password file is scrambled, not encrypted: it only stops the password
  being read in a text editor.
- Years are entered as two digits, so dates are assumed to be in 2000–2099.
- Up to 99 destinations can be added, and they can't be renamed or removed
  from within the program.

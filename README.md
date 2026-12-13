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

- **Password-protected login**: three attempts, then the program locks out.
- **Staff records**: add, view, modify and delete drivers, conductors and other staff.
- **Staff assignment**: assign a driver, a conductor and a vehicle number to a trip.
- **Ticket booking**: book a seat on a graphical seat map and cancel bookings.
- **Seat availability**: see free and reserved seats for any trip.
- **Passenger records**: list everyone booked on a trip.
- **Ticket prices**: add or update the price for each location.
- **Date checks**: past trips can't be booked or assigned staff.

A trip is a destination (Damak, Haibung, Melamchi, Itahari or Tibeni), a
date and a departure time (morning, day or night). The bus has 40 seats:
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
gcc -Wall -Wextra -Icompat main.c src\ui.c src\dates.c src\trip.c src\password.c src\staff.c src\assign.c src\seatmap.c src\booking.c src\tickets.c compat\turboc.c -o build\travellers.exe -lgdi32 -luser32
```

Then start the program:

```bat
build\travellers.exe
```

In VS Code, the **C/C++ Compile Run** extension is already configured in
`.vscode/settings.json` to link all modules.

## Usage

1. **Log in.** The default password is `pass`. You can change it from the
   main menu.
2. **Enter today's date** as a two-digit year, month and day (for example
   `25`, `6`, `1`). This date is used to refuse bookings and assignments
   for past trips.
3. **Choose an option from the main menu** by pressing its key:

   | Key | Option                       |
   | --- | ---------------------------- |
   | `1` | Staff details                |
   | `2` | Assign staff to a trip       |
   | `3` | View passenger record        |
   | `4` | Book a ticket                |
   | `5` | Cancel a ticket              |
   | `6` | Seat availability            |
   | `7` | Ticket prices                |
   | `8` | Add or update a ticket price |
   | `9` | Change password              |
   | `q` | Quit                         |

Typed input is confirmed with **Enter**. Menu choices respond to a single
key press.

## Project structure

```text
travellers-c/
├── main.c            Start-up and main menu
├── build.bat         Build script
├── src/
│   ├── common.h      Screen size, data file names and record layouts
│   ├── ui.c/.h       Screen layouts and input helpers
│   ├── dates.c/.h    Date validation and today's date
│   ├── trip.c/.h     Destination, date and departure prompt; data filenames
│   ├── password.c/.h Login and password change
│   ├── staff.c/.h    Add, view, modify and delete staff
│   ├── assign.c/.h   Assign a driver, conductor and vehicle to a trip
│   ├── seatmap.c/.h  Bus seat map
│   ├── booking.c/.h  Book, cancel and list tickets; seat availability
│   └── tickets.c/.h  Ticket prices
└── compat/           Turbo C graphics.h, conio.h and dos.h for Windows
```

## Data files

All data is stored in the folder the program is started from.

| File        | Contents                          |
| ----------- | --------------------------------- |
| `pw.dt`     | Login password (plain text)       |
| `staff.det` | Staff records                     |
| `ticket`    | Ticket prices per location        |
| Trip files  | Bookings, assigned staff, vehicle |

Each trip has its own files, named
`<yy><month letter><dd><kind><destination><departure>`:

- **Month letter:** `A` for January through `L` for December.
- **Kind:** `P` for passengers, `S` for assigned staff, `V` for the vehicle number.
- **Destination:** `D`, `H`, `M`, `I` or `T`.
- **Departure:** `M` (morning), `D` (day) or `N` (night).

For example, `25F01PDM` holds the passengers for the morning bus to Damak
on 1 June 2025.

## Known limitations

- Windows only.
- The password is stored as plain text.
- Years are entered as two digits.
- Destinations are fixed in `src/trip.c`.

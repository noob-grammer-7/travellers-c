# Traveller's

A bus ticket booking and staff management system for **Turbo C / Turbo C++
3.0** on DOS. It uses Turbo C's BGI graphics (`graphics.h`) and console
functions (`conio.h`), and the whole program is in a single file,
`main.c`.

## Table of contents

- [Features](#features)
- [Requirements](#requirements)
- [Getting started](#getting-started)
- [Usage](#usage)
- [Code layout](#code-layout)
- [Data files](#data-files)
- [Known limitations](#known-limitations)

## Features

- **Password-protected login**: you set the password on the first run; three
  wrong attempts lock the program out. The password is hidden as you type
  (each character shows as `*`). A moving-bus loading screen plays after a
  successful login.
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
night). The program has no predefined destinations: the user adds every
destination, up to 99, from the main menu. The bus has 40 seats: 19 on side A and 21 on side B.

## Requirements

- Turbo C++ 3.0 (or Turbo C 2.0), for example the DOSBox-based Turbo C++
  package for Windows
- A VGA display (the program uses 640×480 graphics)
- The BGI driver `EGAVGA.BGI` and the font `TRIP.CHR`, both in Turbo C's
  `BGI` folder

## Getting started

### In the Turbo C++ IDE

1. Open `main.c`.
2. Turn on **Options → Linker → Libraries → Graphics library**.
3. Press **Ctrl+F9** to compile and run.

### From the command line

```bat
tcc main.c graphics.lib
main.exe
```

The program looks for the BGI files in `C:\TURBOC3\BGI`, then in its own
folder. If Turbo C is installed somewhere else, change `BGI_PATH` at the
top of `main.c`, or copy `EGAVGA.BGI` and `TRIP.CHR` next to `main.exe`.

## Usage

1. **Set a password or log in.** On the first run you are asked to choose a
   password. After that, enter it to log in. You can change it from the main
   menu. Password fields show `*` for each character; use **Backspace** to
   correct a mistake. Passwords are case-sensitive and can't contain spaces.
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
key press. Text can be typed in any letter case: it is saved in lowercase
and shown in a readable case (see [Data files](#data-files)). When a task is finished,
the status bar at the bottom of the screen shows **Press any key to
continue.**

## Code layout

All the code is in `main.c`, in sections that follow each other in this
order:

| Section            | Contents                                                |
| ------------------ | ------------------------------------------------------- |
| Common definitions | Screen size, data file names and record layouts         |
| Screen and input   | Layouts, status bar, letter case, keyboard input        |
| Dates              | Date validation; today's date from the system clock     |
| Destinations       | Destination list and picker                             |
| Trips              | Destination, date and departure prompt; data file names |
| Seat map           | Bus seat map                                            |
| Password           | Password setup, login, loading screen, password change  |
| Staff              | Add, view, modify and delete staff                      |
| Staff assignment   | Assign a driver, conductor and vehicle to a trip        |
| Bookings           | Book, cancel and list tickets; seat availability        |
| Ticket prices      | Destinations and ticket prices screens                  |
| Main menu          | Start-up and main menu                                  |

Each function is defined before it is used, so no separate prototypes are
needed.

## Data files

All data is stored in the folder the program is started from. File names
follow the DOS 8.3 rule (at most 8 characters, a dot and a 3-character
extension). Plain text files end in `.txt`; the others hold binary
records.

Everything typed by the user is saved in lowercase, in every file except
`password.dat` (the password is kept exactly as typed, because it is
case-sensitive). The program changes the case only when showing the data:

| Data                                         | Saved as       | Shown as       |
| -------------------------------------------- | -------------- | -------------- | ---------- |
| Names, addresses, professions, destinations  | `pokhara lake` | `Pokhara Lake` |
| Blood groups, vehicle numbers and seat sides | `ab-`          | `AB-`          | DOS itself |

shows file names in capitals.

| File           | Contents                                   |
| -------------- | ------------------------------------------ |
| `password.dat` | Login password (binary record, scrambled)  |
| `staff.dat`    | Staff records                              |
| `dest.txt`     | Destinations, one `<code> <name>` per line |
| `prices.dat`   | Ticket prices per destination              |
| Trip files     | One set per trip, described below          |

Each trip has its own files, named
`<yy><month letter><dd><destination><departure>.<kind>`:

- **Month letter:** `a` for January through `l` for December.
- **Destination:** the destination's two-digit code (`01`–`99`), given in
  the order destinations are added.
- **Departure:** `m` (morning), `d` (day) or `n` (night).
- **Kind (extension):** `.pas` for bookings and `.stf` for the assigned
  driver and conductor (both binary), `.txt` for the vehicle number.

For example, `25f0301m.pas` holds the bookings for the morning bus to the
first destination added on 3 June 2025, and `25f0301m.txt` the number of
the vehicle on that trip.

## Known limitations

- Runs on DOS (or DOSBox) with a VGA display only.
- The password file is scrambled, not encrypted: it only stops the password
  being read in a text editor.
- Years are entered as two digits, so dates are assumed to be in 2000–2099.
- Up to 99 destinations can be added, and they can't be renamed or removed
  from within the program.
- Data files written by a 16-bit Turbo C build and by a 32-bit compiler
  aren't interchangeable, because `int` has a different size.

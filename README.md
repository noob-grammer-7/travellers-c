# Traveller's

A bus ticket booking and staff management system for **Turbo C / Turbo C++
3.0** on DOS. It has a graphical interface built with Turbo C's BGI
graphics (`graphics.h`) and console functions (`conio.h`), and the whole
program is in a single file, `main.c`.

## Table of contents

- [Features](#features)
- [Requirements](#requirements)
- [Getting started](#getting-started)
- [Usage](#usage)
- [How the code is organised](#how-the-code-is-organised)
- [Data files](#data-files)
- [Limitations](#limitations)

## Features

- **Password-protected login**: three attempts are allowed. After the third
  wrong password the screen flashes, an alarm sounds and the program exits.
- **Today's date** is entered at start-up and used to refuse bookings and
  staff assignments for past dates.
- **Staff records**: add, view, modify and delete staff (ID, name, age,
  profession, blood group, phone number and address).
- **Staff assignment**: assign a driver, a conductor and a vehicle number to
  a trip, and view who is assigned.
- **Ticket booking**: book a seat on a graphical seat map that shows free
  seats in green and reserved seats in red.
- **Ticket cancellation** by seat number and side.
- **Passenger records**: list everyone booked on a trip.
- **Seat availability**: see the seat map of any trip.
- **Ticket prices**: add a price for a location and list all prices.
- **Change password** from the main menu.

A trip is a destination, a date and a departure time (morning, day or
night). There are five destinations: **Damak, Haibung, Melamchi, Itahari
and Tibeni**. The bus has 40 seats: 19 on side A and 21 on side B.

## Requirements

- Turbo C++ 3.0 (or Turbo C), for example the DOSBox-based Turbo C++ package
  for Windows
- Turbo C installed in `C:\TURBOC3`, with the BGI files (`EGAVGA.BGI`,
  `TRIP.CHR`) in `C:\TURBOC3\BGI`
- A VGA display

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

If Turbo C is installed somewhere other than `C:\TURBOC3`, change the path
in the `initgraph()` call at the start of `main()`.

## Usage

1. **Log in.** The default password is `pass`.
2. **Enter today's date** as a two-digit year, month and day (for example
   `25`, `6`, `1`).
3. **Choose an option from the main menu** by pressing its key:

   | Key | Option                |
   | --- | --------------------- |
   | `1` | Staff details         |
   | `2` | Assigning staff       |
   | `3` | View passenger record |
   | `4` | Book ticket           |
   | `5` | Cancel ticket         |
   | `6` | Seat availability     |
   | `7` | Ticket detail         |
   | `8` | Add ticket detail     |
   | `9` | Change password       |
   | `q` | Quit                  |

Options that work on a trip ask for the destination, the date (year, month,
day) and then the departure time: `M` (morning), `D` (day) or `N` (night).

When adding staff, enter the profession as `driver` or `conductor` so the
person can be assigned to trips. Names are typed as a first and a last name
on one line.

## How the code is organised

All the code is in `main.c`:

| Function(s)                                                                                 | Purpose                                             |
| ------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| `main`                                                                                      | Start-up and main menu                              |
| `initial`                                                                                   | Login screen and password check                     |
| `compare`, `compare_date`                                                                   | Today's date and the past-date check                |
| `menu_staff`, `add_new_staff_det`, `view_staff_det`, `modify_staff_det`, `delete_staff_det` | Staff records                                       |
| `menu_assign`, `assign_staff`, `view_assigned_staff`                                        | Staff assignment                                    |
| `booking`, `avail_book`, `cancel`, `view_passenger_detail`, `avail`                         | Bookings, seat maps and passenger lists             |
| `ticket_detail`, `add_ticket_detail`                                                        | Ticket prices                                       |
| `changepw`                                                                                  | Password change                                     |
| `filenaming_staff`, `filenaming_passenger`, `final_filename`                                | Building the file names of a trip's data files      |
| `layout1`, `layout2`                                                                        | Screen layouts                                      |
| `loading`                                                                                   | Moving-bus loading animation (currently not called) |

## Data files

The program stores its data in the folder it is run from.

| File         | Format | Contents                                       |
| ------------ | ------ | ---------------------------------------------- |
| `pw.dt`      | Text   | Login password                                 |
| `staff.det`  | Binary | Staff records                                  |
| `ticket`     | Binary | Ticket price per location                      |
| Trip files   | Binary | Bookings and assigned staff for each trip      |
| Vehicle file | Text   | Vehicle number for each trip                   |
| `staff_dup`  | Binary | Temporary copy used when modifying or deleting |
| `cancel.txt` | Binary | Temporary copy used when cancelling a ticket   |

Each trip's file name is built from the trip:
`<yy><month letter><dd><kind><destination><departure>`.

- **Month letter:** `A` for January through `L` for December.
- **Kind:** `P` for passengers, `S` for assigned staff, `V` for the vehicle
  number.
- **Destination:** `D` (Damak), `H` (Haibung), `M` (Melamchi), `I` (Itahari)
  or `T` (Tibeni).
- **Departure:** `M`, `D` or `N`.

For example, `25F01PDM` holds the passengers for the morning bus to Damak on
1 June 2025.

Names, professions, addresses, blood groups, locations and destinations are
saved in capitals.

## Limitations

### Platform

- Works only with Turbo C on DOS (or DOSBox): `graphics.h`, `conio.h` and
  `dos.h` are Turbo C libraries, and modern compilers such as GCC can't
  build it.
- The Turbo C folder `C:\TURBOC3\BGI` is fixed in the code.
- At start-up the program runs `mkdir` to create `TRAVEL`, `Vehicle` and
  `Mand` folders, but they are never used: `system("cd ...")` runs in a
  separate shell and doesn't change the program's folder, so every file is
  saved in the current folder.

### Destinations and prices

- Only five destinations are supported, and they are fixed in the code. Any
  other destination name is silently treated as **Tibeni**.
- Ticket prices are stored per location, separately from the destination
  list. Adding the same location again creates a duplicate entry, and
  prices can't be edited or deleted.

### Dates

- Today's date is typed in by hand at every start; the computer's clock
  isn't used.
- Years have two digits, so dates are assumed to be in 2000–2099.
- Only days 1–30 are accepted, so the 31st of a month can't be entered, and
  impossible dates such as 30 February are accepted.
- The past-date check compares the year, month and day separately instead
  of as one date. For example, if today is 20 January, a trip on 5 February
  is treated as a past date (because 20 is greater than 5), and can't be
  booked.

### Security

- The password is stored as plain text in `pw.dt`, and the default
  password is `pass`.
- The password is shown on screen while it is typed.

### Input

- Text is read one word at a time: addresses, locations and destinations
  can't contain spaces, and names must be exactly a first and a last name.
- Input length isn't checked. Typing more characters than a field holds
  (for example more than 9 characters for a vehicle number) overflows its
  buffer and can corrupt data or crash the program.
- Numbers (ID, age, price, seat) aren't validated; typing letters gives
  unpredictable values.
- Professions must be typed exactly as `driver` or `conductor` to appear in
  the staff assignment lists.

### Behaviour

- In the staff menu, an invalid number is ignored because the `default`
  case is misspelt (`deafult:`), and an invalid key in the assignment menu
  opens the staff menu.
- Several functions call `fclose()` on a file that failed to open, which
  can crash the program, for example when there are no staff records yet.
- Modifying a staff record moves it to the end of the list.
- Invalid menu choices are handled by calling the menu function again
  instead of looping, so many invalid choices in a row use up stack memory.
- The moving-bus loading animation (`loading()`) exists but is commented
  out, so it is never shown.
- Records can only be listed, not searched.

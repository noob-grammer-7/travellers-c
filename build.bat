@echo off
rem Builds build\travellers.exe with MinGW gcc.
cd /d "%~dp0"
if not exist build mkdir build
gcc -Wall -Wextra -Icompat main.c src\ui.c src\dates.c src\trip.c src\destinations.c src\password.c src\staff.c src\assign.c src\seatmap.c src\booking.c src\tickets.c compat\turboc.c -o build\travellers.exe -lgdi32 -luser32

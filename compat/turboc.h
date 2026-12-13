/*
 * turboc.h - Turbo C compatibility layer for MinGW-w64 (Windows).
 *
 * Provides the Turbo C console functions (clrscr, gotoxy, getch, getche)
 * and dos.h functions (delay, sound, nosound). All text output from
 * printf() and all keyboard input for scanf()/getch() go through the
 * graphics window created by initgraph(), so text and drawings share
 * one screen just like in Turbo C.
 */
#ifndef TURBOC_COMPAT_H
#define TURBOC_COMPAT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__GNUC__)
#define TC_PRINTF_ATTR __attribute__((format(printf, 1, 2)))
#define TC_SCANF_ATTR  __attribute__((format(scanf, 1, 2)))
#else
#define TC_PRINTF_ATTR
#define TC_SCANF_ATTR
#endif

/* conio.h */
void clrscr(void);
void gotoxy(int x, int y);
int  wherex(void);
int  wherey(void);
int  tc_getch(void);
int  tc_getche(void);
int  tc_kbhit(void);

/* stdio.h replacements that use the graphics window */
int tc_printf(const char *fmt, ...) TC_PRINTF_ATTR;
int tc_scanf(const char *fmt, ...) TC_SCANF_ATTR;
int tc_fflush(FILE *stream);

/* dos.h */
void delay(unsigned milliseconds);
void sound(unsigned frequency);
void nosound(void);

#ifdef __cplusplus
}
#endif

/* Route the program's console I/O to the graphics window. */
#ifndef TURBOC_IMPLEMENTATION
#undef getch
#undef getche
#undef kbhit
#undef printf
#undef scanf
#undef fflush
#define getch  tc_getch
#define getche tc_getche
#define kbhit  tc_kbhit
#define printf tc_printf
#define scanf  tc_scanf
#define fflush tc_fflush
#endif

#endif /* TURBOC_COMPAT_H */

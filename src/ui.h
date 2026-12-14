/*
 * Screen layouts and keyboard input.
 *
 * Text positions (col, row) are console cells, the same ones gotoxy()
 * uses. Graphics calls use pixel positions.
 */
#ifndef UI_H
#define UI_H

#include <conio.h>
#include <ctype.h>
#include <dos.h>
#include <graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

/* layouts */
void blank_screen(void);
void layout_main(void);
void layout_plain(void);
void draw_logo_small(void);
void draw_dots(void);
void draw_error_box(void);
void show_error(const char *text);

/* output; every wait shows its prompt in the status bar */
void text_at(int col, int row, const char *text);
void wait_status(const char *prompt);
void press_any_key(void);
void wait_for_more(void);
void message_wait(int col, int row, const char *text);

/*
 * Strings are saved in lowercase and formatted only when shown.
 * title_case(), upper_case() and fit() hand back one of 8 rotating
 * buffers, so several of them can go into the same printf().
 */
void to_lower(char *s);
void squeeze_spaces(char *s);
const char *title_case(const char *s);
const char *upper_case(const char *s);
const char *fit(const char *s, int width);

/*
 * Input: each one prints its label at (col, row) and reads one line.
 * Pressing Esc in any of them cancels the task; see read_line() in ui.c.
 * After that input_cancelled() is true and every read comes back empty
 * until clear_cancelled() is called.
 */
#define NO_INPUT (-2)   /* read_number() when only Enter was pressed */

int  input_cancelled(void);
void clear_cancelled(void);
int  read_number(int col, int row, const char *label);
void read_word(int col, int row, const char *label, char *buf, int size);
void read_name(int col, int row, const char *label, char *first, char *last, int size, int width);
void read_text(int col, int row, const char *label, char *buf, int size);
void read_password(int col, int row, char *buf, int size, int can_cancel);
int  ask_yes_no(int col, int row, const char *question);

#endif

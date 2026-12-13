/*
 * ui.h - screen layouts and keyboard input helpers.
 *
 * Text positions (col, row) are console cells as used by gotoxy();
 * pixel positions are used for graphics.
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

/* text output; every wait shows its prompt in the status bar */
void text_at(int col, int row, const char *text);
void wait_status(const char *prompt);
void press_any_key(void);
void wait_for_more(void);
void message_wait(int col, int row, const char *text);

/*
 * Letter case. Data files keep every string in lowercase; these format
 * them for the screen. The two formatters return one of a few rotating
 * buffers, so up to 8 results can be used in a single printf().
 */
void to_lower(char *s);
const char *title_case(const char *s);
const char *upper_case(const char *s);

/* input: each prints the label at (col, row) and reads one line */
int  read_number(int col, int row, const char *label);
void read_word(int col, int row, const char *label, char *buf, int size);
void read_name(int col, int row, const char *label, char *first, char *last, int size);
void read_text(int col, int row, const char *label, char *buf, int size);
int  ask_yes_no(int col, int row, const char *question);

#endif

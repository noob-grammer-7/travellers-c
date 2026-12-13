/*
 * graphics.h - Turbo C BGI compatibility for MinGW-w64 (Windows).
 * Implemented in turboc.c on top of a 640x480 GDI window.
 */
#ifndef TURBOC_COMPAT_GRAPHICS_H
#define TURBOC_COMPAT_GRAPHICS_H

#include "turboc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* drivers / modes */
#define DETECT 0
#define VGA    9
#define VGAHI  2
#define grOk   0

/* colors */
enum COLORS {
	BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHTGRAY,
	DARKGRAY, LIGHTBLUE, LIGHTGREEN, LIGHTCYAN, LIGHTRED, LIGHTMAGENTA, YELLOW, WHITE
};

/* fonts and text direction */
#define DEFAULT_FONT    0
#define TRIPLEX_FONT    1
#define SMALL_FONT      2
#define SANS_SERIF_FONT 3
#define GOTHIC_FONT     4
#define HORIZ_DIR       0
#define VERT_DIR        1

/* line styles and widths */
#define SOLID_LINE   0
#define DOTTED_LINE  1
#define CENTER_LINE  2
#define DASHED_LINE  3
#define USERBIT_LINE 4
#define NORM_WIDTH   1
#define THICK_WIDTH  3

/* fill patterns */
#define EMPTY_FILL      0
#define SOLID_FILL      1
#define LINE_FILL       2
#define LTSLASH_FILL    3
#define SLASH_FILL      4
#define BKSLASH_FILL    5
#define LTBKSLASH_FILL  6
#define HATCH_FILL      7
#define XHATCH_FILL     8
#define INTERLEAVE_FILL 9
#define WIDE_DOT_FILL   10
#define CLOSE_DOT_FILL  11
#define USER_FILL       12

void initgraph(int *graphdriver, int *graphmode, const char *pathtodriver);
void closegraph(void);
int  graphresult(void);
const char *grapherrormsg(int errorcode);
void cleardevice(void);
int  getmaxx(void);
int  getmaxy(void);

void setcolor(int color);
int  getcolor(void);
void setbkcolor(int color);
void setfillstyle(int pattern, int color);
void setlinestyle(int linestyle, unsigned upattern, int thickness);
void settextstyle(int font, int direction, int charsize);

void putpixel(int x, int y, int color);
unsigned getpixel(int x, int y);
void line(int x1, int y1, int x2, int y2);
void rectangle(int left, int top, int right, int bottom);
void bar(int left, int top, int right, int bottom);
void circle(int x, int y, int radius);
void arc(int x, int y, int stangle, int endangle, int radius);
void ellipse(int x, int y, int stangle, int endangle, int xradius, int yradius);
void floodfill(int x, int y, int border);
void outtextxy(int x, int y, const char *textstring);

#ifdef __cplusplus
}
#endif

#endif /* TURBOC_COMPAT_GRAPHICS_H */

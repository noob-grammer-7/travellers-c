/*
 * turboc.c - Turbo C (graphics.h / conio.h / dos.h) compatibility layer
 * for MinGW-w64 on Windows.
 *
 * A 640x480 window is drawn from an off-screen bitmap. The program's
 * main thread draws into the bitmap; a separate GUI thread runs the
 * window's message loop, paints the bitmap and queues key presses.
 *
 * Text written with printf() is drawn on an 80x30 grid of 8x16 cells
 * (gotoxy() moves the cursor on that grid), and scanf()/getch() read the
 * keys typed into the window.
 */
#define TURBOC_IMPLEMENTATION
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdarg.h>

#include "graphics.h"

#define SCREEN_W  640
#define SCREEN_H  480

/*
 * Part of the screen shown in the window, and how much it is enlarged.
 * The whole 640x480 screen is shown, enlarged by SCALE (7/4 gives
 * 1120x840); the width is then stretched by WIDEN, so 9/8 makes the
 * window 1260x840. Use WIDEN 1/1 to keep the 4:3 shape.
 */
#define VISIBLE_H SCREEN_H
#define SCALE_NUM 7
#define SCALE_DEN 4
#define WIDEN_NUM 9
#define WIDEN_DEN 8
#define WINDOW_W  (SCREEN_W * SCALE_NUM * WIDEN_NUM / (SCALE_DEN * WIDEN_DEN))
#define WINDOW_H  (VISIBLE_H * SCALE_NUM / SCALE_DEN)
#define CELL_W    8
#define CELL_H    16
#define TEXT_COLS (SCREEN_W / CELL_W)
#define TEXT_ROWS (SCREEN_H / CELL_H)
#define KEYQ_SIZE 256

static const COLORREF palette[16] = {
	RGB(0x00,0x00,0x00), RGB(0x00,0x00,0xAA), RGB(0x00,0xAA,0x00), RGB(0x00,0xAA,0xAA),
	RGB(0xAA,0x00,0x00), RGB(0xAA,0x00,0xAA), RGB(0xAA,0x55,0x00), RGB(0xAA,0xAA,0xAA),
	RGB(0x55,0x55,0x55), RGB(0x55,0x55,0xFF), RGB(0x55,0xFF,0x55), RGB(0x55,0xFF,0xFF),
	RGB(0xFF,0x55,0x55), RGB(0xFF,0x55,0xFF), RGB(0xFF,0xFF,0x55), RGB(0xFF,0xFF,0xFF)
};

static int initialised = 0;
static HWND window = NULL;
static HDC memdc = NULL;
static HBITMAP membmp = NULL;
static HFONT console_font = NULL;
static CRITICAL_SECTION lock;
static HANDLE ready_event = NULL;
static HANDLE key_event = NULL;

static int keyq[KEYQ_SIZE];
static int keyq_head = 0, keyq_tail = 0;

/* BGI state */
static int draw_color = WHITE;
static int bk_color = BLACK;
static int fill_pattern = SOLID_FILL;
static int fill_color = WHITE;
static int line_style = SOLID_LINE;
static int line_thickness = NORM_WIDTH;
static int text_font = DEFAULT_FONT;
static int text_dir = HORIZ_DIR;
static int text_size = 1;

/* conio state */
static int cur_x = 1, cur_y = 1;
static int text_color = LIGHTGRAY;

/* dos.h state */
static unsigned sound_freq = 0;

static COLORREF col(int c) { return palette[c & 15]; }

static void refresh(void)
{
	if (window) InvalidateRect(window, NULL, FALSE);
}

/* ------------------------------------------------------------------ */
/* window                                                             */
/* ------------------------------------------------------------------ */

static void push_key(int k)
{
	EnterCriticalSection(&lock);
	if ((keyq_tail + 1) % KEYQ_SIZE != keyq_head) {
		keyq[keyq_tail] = k;
		keyq_tail = (keyq_tail + 1) % KEYQ_SIZE;
	}
	LeaveCriticalSection(&lock);
	SetEvent(key_event);
}

static LRESULT CALLBACK wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);
		EnterCriticalSection(&lock);
		SetStretchBltMode(hdc, HALFTONE);
		SetBrushOrgEx(hdc, 0, 0, NULL);
		StretchBlt(hdc, 0, 0, WINDOW_W, WINDOW_H, memdc, 0, 0, SCREEN_W, VISIBLE_H, SRCCOPY);
		LeaveCriticalSection(&lock);
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	case WM_CHAR:
		push_key((int)(unsigned char)wp);
		return 0;
	case WM_KEYDOWN:
		/* extended keys (arrows, F-keys...) come as 0 followed by the scan code */
		if (wp == VK_LEFT || wp == VK_RIGHT || wp == VK_UP || wp == VK_DOWN ||
		    wp == VK_HOME || wp == VK_END || wp == VK_DELETE ||
		    (wp >= VK_F1 && wp <= VK_F10)) {
			push_key(0);
			push_key((int)((lp >> 16) & 0xFF));
		}
		return 0;
	case WM_CLOSE:
		ExitProcess(0);
		return 0;
	}
	return DefWindowProcA(hwnd, msg, wp, lp);
}

static DWORD WINAPI gui_thread(LPVOID unused)
{
	WNDCLASSA wc;
	RECT r = { 0, 0, WINDOW_W, WINDOW_H };
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	MSG msg;
	(void)unused;

	ZeroMemory(&wc, sizeof wc);
	wc.lpfnWndProc = wndproc;
	wc.hInstance = GetModuleHandleA(NULL);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = "TurboCBGIWindow";
	RegisterClassA(&wc);

	AdjustWindowRect(&r, style, FALSE);
	window = CreateWindowA("TurboCBGIWindow", "Traveller's", style,
	                       CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
	                       NULL, NULL, wc.hInstance, NULL);
	if (window) {
		ShowWindow(window, SW_SHOW);
		SetForegroundWindow(window);
	}
	SetEvent(ready_event);
	if (!window) return 1;

	while (GetMessageA(&msg, NULL, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
	return 0;
}

static void ensure_init(void)
{
	HDC screen;
	HANDLE thread;
	DWORD procs[2];

	if (initialised) return;
	initialised = 1;

	InitializeCriticalSection(&lock);
	ready_event = CreateEventA(NULL, FALSE, FALSE, NULL);
	key_event = CreateEventA(NULL, FALSE, FALSE, NULL);

	screen = GetDC(NULL);
	memdc = CreateCompatibleDC(screen);
	membmp = CreateCompatibleBitmap(screen, SCREEN_W, SCREEN_H);
	ReleaseDC(NULL, screen);
	SelectObject(memdc, membmp);
	PatBlt(memdc, 0, 0, SCREEN_W, SCREEN_H, BLACKNESS);

	console_font = CreateFontA(-14, CELL_W, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
	                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
	                           NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

	thread = CreateThread(NULL, 0, gui_thread, NULL, 0, NULL);
	if (!thread) {
		MessageBoxA(NULL, "Could not start the graphics window.", "Graphics error", MB_ICONERROR);
		exit(1);
	}
	CloseHandle(thread);
	WaitForSingleObject(ready_event, INFINITE);
	if (!window) {
		MessageBoxA(NULL, "Could not create the graphics window.", "Graphics error", MB_ICONERROR);
		exit(1);
	}

	/* Hide the console only if it was opened just for this program
	   (e.g. started by double-clicking the .exe). */
	if (GetConsoleProcessList(procs, 2) == 1)
		ShowWindow(GetConsoleWindow(), SW_HIDE);
}

/* ------------------------------------------------------------------ */
/* graphics.h                                                         */
/* ------------------------------------------------------------------ */

void initgraph(int *graphdriver, int *graphmode, const char *pathtodriver)
{
	(void)pathtodriver;
	ensure_init();
	if (graphdriver) *graphdriver = VGA;
	if (graphmode) *graphmode = VGAHI;
}

void closegraph(void)
{
	if (window) ShowWindow(window, SW_HIDE);
}

int graphresult(void) { return grOk; }

const char *grapherrormsg(int errorcode)
{
	return errorcode == grOk ? "No error" : "Graphics error";
}

void cleardevice(void)
{
	ensure_init();
	EnterCriticalSection(&lock);
	{
		HBRUSH b = CreateSolidBrush(col(bk_color));
		RECT r = { 0, 0, SCREEN_W, SCREEN_H };
		FillRect(memdc, &r, b);
		DeleteObject(b);
	}
	LeaveCriticalSection(&lock);
	refresh();
}

int getmaxx(void) { return SCREEN_W - 1; }
int getmaxy(void) { return SCREEN_H - 1; }

void setcolor(int color) { draw_color = color & 15; }
int getcolor(void) { return draw_color; }
void setbkcolor(int color) { bk_color = color & 15; }

void setfillstyle(int pattern, int color)
{
	fill_pattern = pattern;
	fill_color = color & 15;
}

void setlinestyle(int linestyle, unsigned upattern, int thickness)
{
	(void)upattern;
	line_style = linestyle;
	line_thickness = thickness < 1 ? 1 : thickness;
}

void settextstyle(int font, int direction, int charsize)
{
	text_font = font;
	text_dir = direction;
	text_size = charsize < 1 ? 1 : charsize;
}

static HPEN make_pen(void)
{
	int style;
	switch (line_style) {
	case DOTTED_LINE: style = PS_DOT; break;
	case CENTER_LINE: style = PS_DASHDOT; break;
	case DASHED_LINE: style = PS_DASH; break;
	default:          style = PS_SOLID; break;
	}
	/* GDI only draws patterned lines one pixel wide */
	return CreatePen(style, style == PS_SOLID ? line_thickness : 1, col(draw_color));
}

static HBRUSH make_fill_brush(void)
{
	int hatch = -1;
	switch (fill_pattern) {
	case EMPTY_FILL:
		return CreateSolidBrush(col(bk_color));
	case LINE_FILL:      hatch = HS_HORIZONTAL; break;
	case LTSLASH_FILL:
	case SLASH_FILL:     hatch = HS_BDIAGONAL; break;
	case BKSLASH_FILL:
	case LTBKSLASH_FILL: hatch = HS_FDIAGONAL; break;
	case HATCH_FILL:     hatch = HS_CROSS; break;
	case XHATCH_FILL:
	case INTERLEAVE_FILL:hatch = HS_DIAGCROSS; break;
	default: break;
	}
	if (hatch >= 0)
		return CreateHatchBrush(hatch, col(fill_color));
	return CreateSolidBrush(col(fill_color));
}

void putpixel(int x, int y, int color)
{
	ensure_init();
	EnterCriticalSection(&lock);
	SetPixel(memdc, x, y, col(color));
	LeaveCriticalSection(&lock);
	refresh();
}

unsigned getpixel(int x, int y)
{
	COLORREF c;
	unsigned i;
	ensure_init();
	EnterCriticalSection(&lock);
	c = GetPixel(memdc, x, y);
	LeaveCriticalSection(&lock);
	for (i = 0; i < 16; i++)
		if (palette[i] == c) return i;
	return 0;
}

void line(int x1, int y1, int x2, int y2)
{
	HPEN pen, old;
	ensure_init();
	EnterCriticalSection(&lock);
	pen = make_pen();
	old = (HPEN)SelectObject(memdc, pen);
	MoveToEx(memdc, x1, y1, NULL);
	LineTo(memdc, x2, y2);
	if (line_style == SOLID_LINE && line_thickness == 1)
		SetPixel(memdc, x2, y2, col(draw_color));   /* LineTo skips the last pixel */
	SelectObject(memdc, old);
	DeleteObject(pen);
	LeaveCriticalSection(&lock);
	refresh();
}

void rectangle(int left, int top, int right, int bottom)
{
	POINT p[5];
	HPEN pen, old;
	ensure_init();
	p[0].x = left;  p[0].y = top;
	p[1].x = right; p[1].y = top;
	p[2].x = right; p[2].y = bottom;
	p[3].x = left;  p[3].y = bottom;
	p[4].x = left;  p[4].y = top;
	EnterCriticalSection(&lock);
	pen = make_pen();
	old = (HPEN)SelectObject(memdc, pen);
	Polyline(memdc, p, 5);
	SelectObject(memdc, old);
	DeleteObject(pen);
	LeaveCriticalSection(&lock);
	refresh();
}

void bar(int left, int top, int right, int bottom)
{
	RECT r;
	HBRUSH b;
	ensure_init();
	r.left = left < right ? left : right;
	r.right = (left < right ? right : left) + 1;
	r.top = top < bottom ? top : bottom;
	r.bottom = (top < bottom ? bottom : top) + 1;
	EnterCriticalSection(&lock);
	b = make_fill_brush();
	SetBkColor(memdc, col(bk_color));
	FillRect(memdc, &r, b);
	DeleteObject(b);
	LeaveCriticalSection(&lock);
	refresh();
}

/* plots one outline pixel, thickened for THICK_WIDTH; caller holds the lock */
static void plot(int x, int y)
{
	int dx, dy, half = line_thickness > 1 ? 1 : 0;
	for (dx = -half; dx <= half; dx++)
		for (dy = -half; dy <= half; dy++)
			SetPixel(memdc, x + dx, y + dy, col(draw_color));
}

/*
 * Draws the arc pixel by pixel (counter-clockwise from stangle to
 * endangle, in degrees) so that it starts and ends exactly on the
 * rounded end points, as BGI does. GDI's Arc() can stop a pixel short,
 * which leaves gaps that floodfill() leaks through.
 */
void ellipse(int x, int y, int stangle, int endangle, int xradius, int yradius)
{
	double a, a0, a1, step;
	int px, py, last_x = 0, last_y = 0, first = 1;

	ensure_init();
	if (endangle < stangle)
		endangle += 360;
	a0 = stangle * 3.14159265358979323846 / 180.0;
	a1 = endangle * 3.14159265358979323846 / 180.0;
	step = 0.25 / (double)(xradius > yradius ? (xradius > 0 ? xradius : 1) : (yradius > 0 ? yradius : 1));

	EnterCriticalSection(&lock);
	for (a = a0; ; a += step) {
		if (a > a1)
			a = a1;
		px = x + (int)floor(xradius * cos(a) + 0.5);
		py = y - (int)floor(yradius * sin(a) + 0.5);
		if (first || px != last_x || py != last_y)
			plot(px, py);
		first = 0;
		last_x = px;
		last_y = py;
		if (a >= a1)
			break;
	}
	LeaveCriticalSection(&lock);
	refresh();
}

void arc(int x, int y, int stangle, int endangle, int radius)
{
	ellipse(x, y, stangle, endangle, radius, radius);
}

void circle(int x, int y, int radius)
{
	ellipse(x, y, 0, 360, radius, radius);
}

void floodfill(int x, int y, int border)
{
	HBRUSH b, old;
	ensure_init();
	EnterCriticalSection(&lock);
	b = make_fill_brush();
	old = (HBRUSH)SelectObject(memdc, b);
	SetBkMode(memdc, OPAQUE);
	SetBkColor(memdc, col(bk_color));
	ExtFloodFill(memdc, x, y, col(border), FLOODFILLBORDER);
	SelectObject(memdc, old);
	DeleteObject(b);
	LeaveCriticalSection(&lock);
	refresh();
}

static HFONT make_text_font(void)
{
	const char *face;
	int height, width, weight = FW_NORMAL;
	int pitch = VARIABLE_PITCH;
	int escapement = text_dir == VERT_DIR ? 900 : 0;

	switch (text_font) {
	case TRIPLEX_FONT:    face = "Times New Roman"; height = 9 * text_size; width = 4 * text_size; weight = FW_BOLD; break;
	case SMALL_FONT:      face = "Arial";           height = 5 * text_size; width = 0; break;
	case SANS_SERIF_FONT: face = "Arial";           height = 9 * text_size; width = 4 * text_size; break;
	case GOTHIC_FONT:     face = "Old English Text MT"; height = 9 * text_size; width = 4 * text_size; break;
	default:
		/* the BGI default font is an 8x8 bitmap font: keep 8 pixels per character */
		face = "Consolas"; height = 14 * text_size; width = 8 * text_size; pitch = FIXED_PITCH; break;
	}
	return CreateFontA(-height, width, escapement, escapement, weight, FALSE, FALSE, FALSE,
	                   ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
	                   ANTIALIASED_QUALITY, pitch | FF_DONTCARE, face);
}

void outtextxy(int x, int y, const char *textstring)
{
	HFONT f, old;
	ensure_init();
	if (!textstring) return;
	EnterCriticalSection(&lock);
	f = make_text_font();
	old = (HFONT)SelectObject(memdc, f);
	SetBkMode(memdc, TRANSPARENT);
	SetTextColor(memdc, col(draw_color));
	SetTextAlign(memdc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
	TextOutA(memdc, x, y, textstring, (int)strlen(textstring));
	SelectObject(memdc, old);
	DeleteObject(f);
	LeaveCriticalSection(&lock);
	refresh();
}

/* ------------------------------------------------------------------ */
/* conio.h                                                            */
/* ------------------------------------------------------------------ */

/* draws one character cell; caller holds the lock */
static void draw_cell(int cx, int cy, char ch)
{
	RECT r;
	HFONT old;
	r.left = (cx - 1) * CELL_W;
	r.top = (cy - 1) * CELL_H;
	r.right = r.left + CELL_W;
	r.bottom = r.top + CELL_H;
	old = (HFONT)SelectObject(memdc, console_font);
	SetBkMode(memdc, OPAQUE);
	SetBkColor(memdc, col(BLACK));
	SetTextColor(memdc, col(text_color));
	SetTextAlign(memdc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
	ExtTextOutA(memdc, r.left, r.top + 1, ETO_OPAQUE | ETO_CLIPPED, &r, &ch, 1, NULL);
	SelectObject(memdc, old);
}

/* scrolls the whole screen up one text row; caller holds the lock */
static void scroll_up(void)
{
	BitBlt(memdc, 0, 0, SCREEN_W, SCREEN_H - CELL_H, memdc, 0, CELL_H, SRCCOPY);
	PatBlt(memdc, 0, SCREEN_H - CELL_H, SCREEN_W, CELL_H, BLACKNESS);
}

/* writes one character at the text cursor; caller holds the lock */
static void put_text_char(char ch)
{
	switch (ch) {
	case '\n': cur_x = 1; cur_y++; break;
	case '\r': cur_x = 1; break;
	case '\t': cur_x = ((cur_x - 1) / 8 + 1) * 8 + 1; break;
	case '\b': if (cur_x > 1) cur_x--; break;
	case '\a': MessageBeep(MB_OK); break;
	default:
		draw_cell(cur_x, cur_y, ch);
		cur_x++;
		break;
	}
	if (cur_x > TEXT_COLS) { cur_x = 1; cur_y++; }
	while (cur_y > TEXT_ROWS) { scroll_up(); cur_y--; }
}

void clrscr(void)
{
	ensure_init();
	EnterCriticalSection(&lock);
	PatBlt(memdc, 0, 0, SCREEN_W, SCREEN_H, BLACKNESS);
	cur_x = 1;
	cur_y = 1;
	LeaveCriticalSection(&lock);
	refresh();
}

void gotoxy(int x, int y)
{
	if (x < 1 || x > TEXT_COLS || y < 1 || y > TEXT_ROWS) return;
	cur_x = x;
	cur_y = y;
}

int wherex(void) { return cur_x; }
int wherey(void) { return cur_y; }

static int pop_key(void)
{
	ensure_init();
	for (;;) {
		int k = -1;
		EnterCriticalSection(&lock);
		if (keyq_head != keyq_tail) {
			k = keyq[keyq_head];
			keyq_head = (keyq_head + 1) % KEYQ_SIZE;
		}
		LeaveCriticalSection(&lock);
		if (k >= 0) return k;
		WaitForSingleObject(key_event, INFINITE);
	}
}

int tc_kbhit(void)
{
	int has;
	ensure_init();
	EnterCriticalSection(&lock);
	has = keyq_head != keyq_tail;
	LeaveCriticalSection(&lock);
	return has;
}

int tc_getch(void)
{
	return pop_key();
}

int tc_getche(void)
{
	int c = pop_key();
	if (c != 0) {
		EnterCriticalSection(&lock);
		put_text_char(c == '\r' ? '\r' : (char)c);
		LeaveCriticalSection(&lock);
		refresh();
	}
	return c;
}

/* ------------------------------------------------------------------ */
/* stdio replacements                                                 */
/* ------------------------------------------------------------------ */

int tc_printf(const char *fmt, ...)
{
	char stackbuf[1024];
	char *buf = stackbuf;
	int n, i;
	va_list ap;

	ensure_init();
	va_start(ap, fmt);
	n = vsnprintf(stackbuf, sizeof stackbuf, fmt, ap);
	va_end(ap);
	if (n < 0) return n;
	if ((size_t)n >= sizeof stackbuf) {
		buf = (char *)malloc((size_t)n + 1);
		if (!buf) return -1;
		va_start(ap, fmt);
		vsnprintf(buf, (size_t)n + 1, fmt, ap);
		va_end(ap);
	}

	EnterCriticalSection(&lock);
	for (i = 0; i < n; i++)
		put_text_char(buf[i]);
	LeaveCriticalSection(&lock);
	refresh();

	if (buf != stackbuf) free(buf);
	return n;
}

/* reads one line from the window with echo and backspace editing */
static void read_line(char *buf, int size)
{
	int len = 0;
	for (;;) {
		int c;
		EnterCriticalSection(&lock);
		draw_cell(cur_x, cur_y, '_');            /* input cursor */
		LeaveCriticalSection(&lock);
		refresh();

		c = pop_key();

		EnterCriticalSection(&lock);
		draw_cell(cur_x, cur_y, ' ');
		if (c == '\r' || c == '\n') {
			put_text_char('\n');
			LeaveCriticalSection(&lock);
			break;
		} else if (c == '\b') {
			if (len > 0) {
				len--;
				if (cur_x > 1) cur_x--;
				else if (cur_y > 1) { cur_y--; cur_x = TEXT_COLS; }
				draw_cell(cur_x, cur_y, ' ');
			}
		} else if (c == 0) {
			LeaveCriticalSection(&lock);
			pop_key();                           /* drop extended key code */
			continue;
		} else if (c >= 32 && c < 256 && len < size - 1) {
			buf[len++] = (char)c;
			put_text_char((char)c);
		}
		LeaveCriticalSection(&lock);
		refresh();
	}
	refresh();
	buf[len] = '\0';
}

/* number of values a scanf format stores (ignores %% , %* and %n) */
static int count_conversions(const char *fmt)
{
	int n = 0;
	while (*fmt) {
		if (*fmt++ != '%') continue;
		if (*fmt == '%') { fmt++; continue; }
		if (*fmt == '*') {
			while (*fmt && !strchr("diouxXeEfgGaAcspn[", *fmt)) fmt++;
			if (*fmt) fmt++;
			continue;
		}
		while (*fmt && !strchr("diouxXeEfgGaAcspn[", *fmt)) fmt++;
		if (!*fmt) break;
		if (*fmt != 'n') n++;
		if (*fmt == '[') {
			fmt++;
			if (*fmt == ']') fmt++;
			while (*fmt && *fmt != ']') fmt++;
		}
		if (*fmt) fmt++;
	}
	return n;
}

int tc_scanf(const char *fmt, ...)
{
	char input[1024];
	char line_buf[512];
	int expected = count_conversions(fmt);
	int attempts = expected > 0 ? expected : 1;
	int result = EOF;
	va_list ap;

	ensure_init();
	input[0] = '\0';
	/* like scanf, keep reading lines until every value has been read;
	   each extra line can supply at least one more value */
	while (attempts-- > 0) {
		read_line(line_buf, (int)sizeof line_buf);
		if (strlen(input) + strlen(line_buf) + 2 < sizeof input) {
			if (input[0]) strcat(input, " ");
			strcat(input, line_buf);
		}
		va_start(ap, fmt);
		result = vsscanf(input, fmt, ap);
		va_end(ap);
		if (result == EOF) { attempts++; continue; }   /* blank line: keep waiting */
		if (result >= expected || result == 0) break;  /* done, or input does not match */
	}
	return result;
}

int tc_fflush(FILE *stream)
{
	/* input typed into the window is consumed one line at a time, so
	   there is nothing to discard for stdin */
	if (stream == stdin) return 0;
	return fflush(stream);
}

/* ------------------------------------------------------------------ */
/* dos.h                                                              */
/* ------------------------------------------------------------------ */

void delay(unsigned milliseconds)
{
	if (sound_freq >= 37 && sound_freq <= 32767)
		Beep(sound_freq, milliseconds);
	else
		Sleep(milliseconds);
}

void sound(unsigned frequency) { sound_freq = frequency; }
void nosound(void) { sound_freq = 0; }

/*
 * seatmap.h - drawing the bus seat map.
 */
#ifndef SEATMAP_H
#define SEATMAP_H

/* size of one seat on the map, in pixels */
#define SEAT_SIZE 30

int  seat_is_valid(char side, int seat);
int  draw_seat_map(int left, int rear_top, const char *booking_file);
void draw_legend_box(int x, int y, int size, int colour, const char *label);

#endif

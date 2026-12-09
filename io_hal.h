#ifndef IO_HAL_H
#define IO_HAL_H

// Definitions for the common-anode LEDs.
#define BLED 6
#define GLED 5
#define RLED 4

#define ROWS 4
#define COLS 4

static const gpio_num_t scanRowPins[ROWS] = {15, 16, 17, 18};
static const gpio_num_t colPins[COLS] = {10, 11, 12, 13};
static const char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};


void setup_gpio(void);
char scan_keypad(void);

#endif

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

// required to avoid linker errors because of "name mangling" in c++
extern "C" {
#include "ds3231.h"
}

#include <math.h>
#include <string.h>
#include <time.h>


#include "pico_explorer.hpp"
#include "drivers/st7789/st7789.hpp"
#include "libraries/pico_graphics/pico_graphics.hpp"

#include "drivers/button/button.hpp"

using namespace pimoroni;

ST7789 st7789(PicoExplorer::WIDTH, PicoExplorer::HEIGHT, ROTATE_0, false, get_spi_pins(BG_SPI_FRONT));

// 8-bit colour
PicoGraphics_PenRGB332 graphics(st7789.width, st7789.height, nullptr);

// 16-bit colour
// PicoGraphics_PenRGB565 graphics(st7789.width, st7789.height, nullptr);

Pen WHITE = graphics.create_pen(255, 255, 255);
Pen BLACK = graphics.create_pen(0, 0, 0);
Pen RED = graphics.create_pen(255, 0, 0);

const int CX = round(st7789.width / 2);
const int CY = round(st7789.height / 2);

const int OUTER_RADIUS = std::min(CX, CY) - 10;
const int OUTER_LINEWIDTH = 5;
const int TICKMARK_LINELENGTH = 30;
const int TICKMARK_LINEWIDTH = 5;

const Point CENTER = Point(CY, CY);

const int SECONDS_IN_HOUR = (60 * 60);
const int SECONDS_IN_DAY = (24 * SECONDS_IN_HOUR);

const int HOUR_HAND_LENGTH = round(OUTER_RADIUS / 2);
const int MINUTE_HAND_LENGTH = OUTER_RADIUS - OUTER_LINEWIDTH;
const int SECOND_HAND_LENGTH = OUTER_RADIUS - OUTER_LINEWIDTH;

const double PI = std::acos(-1);

Button button_a(PicoExplorer::A);
Button button_b(PicoExplorer::B);
Button button_x(PicoExplorer::X);
Button button_y(PicoExplorer::Y);

bool twelve_hour_time = false;

struct ds3231_rtc rtc;
ds3231_datetime_t dt;

void drawFromCentre(int angle, int length) {
    float radians = angle * PI / 180;
    int x = CX - round(std::cos(radians) * length);
    int y = CY - round(std::sin(radians) * length);
    Point dest = Point(x, y);
    graphics.line(CENTER, dest);
}

bool drawClock(struct repeating_timer *t) {
    graphics.set_pen(BLACK);
    graphics.clear();

    // Draw outer ring
    graphics.set_pen(WHITE);
    graphics.circle(CENTER, OUTER_RADIUS);
    graphics.set_pen(BLACK);
    graphics.circle(CENTER, OUTER_RADIUS - OUTER_LINEWIDTH);

    // Draw tick marks
    graphics.set_pen(WHITE);
    for (int angle = 0; angle < 360; angle +=30) {
        drawFromCentre(angle, OUTER_RADIUS);
    }

    // Erase inner circle
    graphics.set_pen(BLACK);
    graphics.circle(CENTER, OUTER_RADIUS - TICKMARK_LINELENGTH);

    // Draw the hands
    graphics.set_pen(WHITE);

    int hour = twelve_hour_time ? dt.hour % 12 : dt.hour;
    int hourAngle = (90 + ((hour % 12) * 30)) % 360;
    drawFromCentre(hourAngle, HOUR_HAND_LENGTH);

    int minute = dt.minutes;
    int minuteAngle = (90 + (minute * 6)) % 360;
    drawFromCentre(minuteAngle, MINUTE_HAND_LENGTH);

    graphics.set_pen(RED);

    int seconds = dt.seconds;
    int secondAngle = (90 + (seconds * 6));
    drawFromCentre(secondAngle, SECOND_HAND_LENGTH);

    // Draw time (two digits per)
    graphics.set_font("bitmap8");
    char time_string [8];
    sprintf(time_string, "%02d:%02d:%02d", hour, minute, seconds);
    int text_width = graphics.measure_text(time_string, 4, 1, true);

    int text_x = CX - round(text_width / 2);
    int text_y = st7789.height - 32;
    Point textLocation = Point(text_x, text_y);
    Rect text_box(text_x, text_y, text_width, 32);

    graphics.set_pen(BLACK);
    graphics.rectangle(text_box);

    graphics.set_pen(WHITE);
    graphics.text(time_string, textLocation, text_box.w, 4.0, 0.0, 1.0, true);

    st7789.update(&graphics);

    return true;
}

bool keep_running = true;
bool left_combo_held = false;
bool right_combo_held = false;

bool checkButtons(struct repeating_timer *t) {
    // Repeatable Buttons
    bool button_x_state = button_x.read();
    bool button_y_state = button_y.read();
    bool button_a_state = button_a.read();
    bool button_b_state = button_b.read();

    bool time_needs_updating = false;

    // Add a minute
    if(button_x_state && !button_y_state) {
        dt.minutes = (dt.minutes + 1) % 60;
        time_needs_updating = true;
    }

    // Subtract a minute
    if(button_y_state && !button_x_state) {
        dt.minutes = (60 + dt.minutes - 1) % 60;
        time_needs_updating = true;
    }

    // Add an hour
    if(button_a_state && !button_b_state) {
        dt.hour = (dt.hour + 1) % 24;
        time_needs_updating = true;
    }

    // Subtract an hour
    if(button_b_state && !button_a_state) {
        dt.hour = (24 + dt.hour - 1) % 24;
        time_needs_updating = true;
    }

    // Raw, non-repeatable "combos"
    bool left_combo_pressed = button_a.raw() && button_b.raw();
    bool right_combo_pressed = button_x.raw() && button_y.raw();

    // Don't need to track repeats here as we stop running the first time we see both combos at once.
    if(left_combo_pressed && right_combo_pressed) {
        keep_running = false;
    }

    if (right_combo_pressed) {
        // Set the seconds to zero
        if (!right_combo_held) {
            dt.seconds = 0;
            time_needs_updating = true;

            right_combo_held = true;
        }
    }
    else {
        right_combo_held = false;
    }
 
    if (left_combo_pressed) {
        if (!left_combo_held) {
            twelve_hour_time = !twelve_hour_time;
            left_combo_held = true;
        }
    }
    else {
        left_combo_held = false;
    }

    if (time_needs_updating) {
        ds3231_set_datetime(&dt, &rtc);
    }

    return true;
}

struct repeating_timer draw_timer;
struct repeating_timer button_timer;

#define DS3231_I2C_PORT i2c0
#define DS3231_I2C_SDA_PIN 20
#define DS3231_I2C_SCL_PIN 21

void setup() {
	stdio_init_all();

    ds3231_init(DS3231_I2C_PORT, DS3231_I2C_SDA_PIN,
                DS3231_I2C_SCL_PIN, &rtc);

    // Get the time on startup
    ds3231_get_datetime(&dt, &rtc);

    st7789.set_backlight(75);
    graphics.set_pen(BLACK);
    graphics.clear();
    st7789.update(&graphics);

    add_repeating_timer_ms(100, drawClock, NULL, &draw_timer);
    add_repeating_timer_ms(50, checkButtons, NULL, &button_timer);

}

void teardown() {
    cancel_repeating_timer(&draw_timer);
    cancel_repeating_timer(&button_timer);
}

int main() {
    setup();


    while (keep_running) {
        ds3231_get_datetime(&dt, &rtc);

        sleep_ms(1000);
    }

    teardown();
}
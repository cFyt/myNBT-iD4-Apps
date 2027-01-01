// SPDX-License-Identifier: GPL-3.0-only
// formats the top-left wall-clock time, localized weekday and exterior temperature
#ifndef APPS_CAR_PICTURE_CAR_STATUS_BAR_HPP
#define APPS_CAR_PICTURE_CAR_STATUS_BAR_HPP
#include "apps/car-picture/car/state.hpp"
#include "platform/idrive/words.hpp"
#include "platform/sport-page/units.hpp"
#include <stdio.h>
#include <time.h>

namespace car_picture {
inline void formatTemp(int tenths_c, bool fahrenheit, char* out, unsigned cap) {
    int tenths = tenths_c;
    if (fahrenheit) {
        const int scaled = tenths_c * 9 + (tenths_c >= 0 ? 2 : -2);
        tenths = scaled / 5 + 320;
    }
    const int whole = (tenths + (tenths >= 0 ? 5 : -5)) / 10;
    snprintf(out, cap, "%d\xC2\xB0%c", whole, fahrenheit ? 'F' : 'C');
}

inline void formatStatusBar(time_t wall_sec, const Ambient& exterior, bool fahrenheit, char* out, unsigned cap) {
    static const char* const weekdays[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    char clock_part[32] = "";
    char temp_part[16] = "";
    struct tm local = tm();
    if (wall_sec > 0 && localtime_r(&wall_sec, &local) && local.tm_wday >= 0 && local.tm_wday < 7) {
        char day[16] = "";
        page_runtime::words().say(weekdays[local.tm_wday], day, sizeof day);
        snprintf(clock_part, sizeof clock_part, "%02d:%02d  \xC2\xB7  %s", local.tm_hour, local.tm_min, day);
    }
    if (exterior.stamp_ms) formatTemp(exterior.tenths_c, fahrenheit, temp_part, sizeof temp_part);
    if (clock_part[0] && temp_part[0]) snprintf(out, cap, "%s  \xC2\xB7  %s", clock_part, temp_part);
    else snprintf(out, cap, "%s", clock_part[0] ? clock_part : temp_part);
}
}
#endif

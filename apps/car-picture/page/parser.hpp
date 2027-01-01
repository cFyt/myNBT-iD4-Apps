// SPDX-License-Identifier: GPL-3.0-only
// parses the eleven CDS payloads into the vehicle body, window, lighting, speed and ambient state
#ifndef APPS_CAR_PICTURE_PAGE_PARSER_HPP
#define APPS_CAR_PICTURE_PAGE_PARSER_HPP
#include "apps/car-picture/car/car.hpp"
#include "platform/sport-page/value.hpp"
#include <limits.h>

namespace car_picture {
namespace parser {
inline bool whole(const char* text, const char* outer, const char* inner, int& out) {
    int64_t raw = 0;
    if (!sport_page::cds::thousandths(text, outer, inner, raw)) return false;
    if (raw % 1000 || raw / 1000 < INT_MIN || raw / 1000 > INT_MAX) return false;
    out = int(raw / 1000);
    return true;
}

inline bool doorFlag(const char* text, const char* field, bool& open, bool& any) {
    int v = 0;
    if (!whole(text, "doors", field, v)) return true;
    if (v < 0 || v > 2) return false;
    open = v == 1;
    any = true;
    return true;
}

inline bool doors(const char* text, uint64_t ms, Doors& out) {
    Doors next;
    bool any = false;
    if (!doorFlag(text, "driver", next.driver, any) || !doorFlag(text, "passenger", next.passenger, any) ||
        !doorFlag(text, "driverRear", next.driver_rear, any) ||
        !doorFlag(text, "passengerRear", next.passenger_rear, any) || !any) {
        out = Doors();
        return false;
    }
    next.stamp_ms = ms;
    out = next;
    return true;
}

inline bool flag(const char* text, const char* name, int max_val, uint64_t ms, Flag& out) {
    int v = 0;
    if (!whole(text, name, 0, v) || v < 0 || v > max_val) {
        out.clear();
        return false;
    }
    out.set(v == 1, ms);
    return true;
}

inline bool sunroof(const char* text, uint64_t ms, Roof& out) {
    int open_pos = -1, tilt_pos = -1, status = -1;
    const bool has_open = whole(text, "sunroof", "openPosition", open_pos);
    const bool has_tilt = whole(text, "sunroof", "tiltPosition", tilt_pos);
    const bool has_status = whole(text, "sunroof", "status", status);
    if (!has_open && !has_tilt && !has_status) {
        out.clear();
        return false;
    }
    if ((has_open && (open_pos < 0 || open_pos > 100)) || (has_tilt && (tilt_pos < 0 || tilt_pos > 100)) ||
        (has_status && (status < 0 || status > 2))) {
        out.clear();
        return false;
    }
    Sunroof pos = roof_closed;
    if ((has_open && open_pos > 0) || (!has_open && has_status && status == 2)) pos = roof_open;
    else if ((has_tilt && tilt_pos > 0) || (!has_tilt && has_status && status == 1)) pos = roof_tilted;
    out.set(pos, ms);
    return true;
}

inline bool window(const char* text, const char* outer, uint64_t ms, Pane& out) {
    int pos = -1, status = -1;
    const bool has_pos = whole(text, outer, "position", pos);
    const bool has_status = whole(text, outer, "status", status);
    if (!has_pos && !has_status) {
        out.clear();
        return false;
    }
    if ((has_pos && (pos < 0 || pos > 100)) || (has_status && (status < 0 || status > 2))) {
        out.clear();
        return false;
    }
    Window level = win_closed;
    if ((has_pos && pos >= 65) || (!has_pos && has_status && status == 2)) level = win_open;
    else if ((has_pos && pos > 0) || (has_status && status > 0)) level = win_half;
    out.set(level, ms);
    return true;
}

inline bool lampBit(const char* text, const char* field, bool& on, bool& any) {
    int v = 0;
    if (!whole(text, "lights", field, v)) return true;
    if (v < 0 || v > 2) return false;
    on = v == 1;
    any = true;
    return true;
}

inline bool lamps(const char* text, uint64_t ms, Lamps& out) {
    Lamps next;
    bool any = false;
    if (!lampBit(text, "parking", next.parking, any) || !lampBit(text, "brights", next.high_beam, any) ||
        !lampBit(text, "frontFog", next.front_fog, any) || !lampBit(text, "rearFog", next.rear_fog, any) || !any) {
        out.clear();
        return false;
    }
    next.stamp_ms = ms;
    out = next;
    return true;
}

inline bool brake(const char* text, uint64_t ms, Flag& out) {
    int v = 0;
    if (!whole(text, "brakeContact", 0, v)) {
        out.clear();
        return false;
    }
    out.set(v != 0, ms);
    return true;
}

inline bool speed(const char* text, uint64_t ms, Speed& out) {
    int v = 0;
    if (!whole(text, "speedActual", 0, v) || v < 0 || v > 400) {
        out.clear();
        return false;
    }
    out.set(v, ms);
    return true;
}

inline bool exteriorTemp(const char* text, uint64_t ms, Ambient& out) {
    int64_t raw = 0;
    if (!sport_page::cds::thousandths(text, "temperatureExterior", 0, raw)) {
        out.clear();
        return false;
    }
    const int64_t tenths = raw >= 0 ? (raw + 50) / 100 : (raw - 50) / 100;
    if (tenths < -500 || tenths > 800) {
        out.clear();
        return false;
    }
    out.set(int(tenths), ms);
    return true;
}
}
}
#endif

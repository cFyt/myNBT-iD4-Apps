// SPDX-License-Identifier: GPL-3.0-only
// body openings, side windows, exterior lights, speed and exterior temperature with monotonic expiry
#ifndef APPS_CAR_PICTURE_CAR_STATE_HPP
#define APPS_CAR_PICTURE_CAR_STATE_HPP
#include "apps/car-picture/car/prefs.hpp"
#include <stdint.h>

namespace car_picture {
enum Sunroof { roof_closed = 0, roof_tilted = 1, roof_open = 2 };
enum Window { win_closed = 0, win_half = 1, win_open = 2 };

struct Doors {
    bool driver, passenger, driver_rear, passenger_rear;
    uint64_t stamp_ms;
    Doors() : driver(false), passenger(false), driver_rear(false), passenger_rear(false), stamp_ms(0) {}
    unsigned count() const {
        return unsigned(driver) + unsigned(passenger) + unsigned(driver_rear) + unsigned(passenger_rear);
    }
};

struct Flag {
    bool on;
    uint64_t stamp_ms;
    Flag() : on(false), stamp_ms(0) {}
    void set(bool active, uint64_t ms) { on = active, stamp_ms = ms; }
    void clear() { on = false, stamp_ms = 0; }
};

struct Roof {
    Sunroof position;
    uint64_t stamp_ms;
    Roof() : position(roof_closed), stamp_ms(0) {}
    void set(Sunroof pos, uint64_t ms) { position = pos, stamp_ms = ms; }
    void clear() { position = roof_closed, stamp_ms = 0; }
};

struct Pane {
    Window position;
    uint64_t stamp_ms;
    Pane() : position(win_closed), stamp_ms(0) {}
    void set(Window pos, uint64_t ms) { position = pos, stamp_ms = ms; }
    void clear() { position = win_closed, stamp_ms = 0; }
};

struct Lamps {
    bool parking, high_beam, front_fog, rear_fog;
    uint64_t stamp_ms;
    Lamps() : parking(false), high_beam(false), front_fog(false), rear_fog(false), stamp_ms(0) {}
    void clear() { parking = high_beam = front_fog = rear_fog = false, stamp_ms = 0; }
};

struct Speed {
    int kmh;
    uint64_t stamp_ms;
    Speed() : kmh(0), stamp_ms(0) {}
    void set(int value, uint64_t ms) { kmh = value, stamp_ms = ms; }
    void clear() { kmh = 0, stamp_ms = 0; }
};

struct Ambient {
    int tenths_c;
    uint64_t stamp_ms;
    Ambient() : tenths_c(0), stamp_ms(0) {}
    void set(int value, uint64_t ms) { tenths_c = value, stamp_ms = ms; }
    void clear() { tenths_c = 0, stamp_ms = 0; }
};

struct State {
    enum { body_expire_ms = 5000, brake_expire_ms = 1500, speed_expire_ms = 2000, ambient_expire_ms = 15000 };
    Doors doors;
    Flag hood, trunk, low_beam, brake;
    Roof sunroof;
    Pane front_win, rear_win;
    Lamps lamps;
    Speed speed;
    Ambient exterior;
    unsigned wheel_phase, snow_phase;
    uint64_t wheel_tick_ms, snow_tick_ms;

    State()
        : doors(), hood(), trunk(), low_beam(), brake(), sunroof(), front_win(), rear_win(), lamps(), speed(),
          exterior(), wheel_phase(0), snow_phase(0), wheel_tick_ms(0), snow_tick_ms(0) {}

    static bool stale(uint64_t stamp_ms, uint64_t now_ms, uint64_t limit_ms) {
        return !stamp_ms || stamp_ms > now_ms || now_ms - stamp_ms > limit_ms;
    }

    void expire(uint64_t now_ms, Theme theme = theme_dark) {
        if (stale(doors.stamp_ms, now_ms, body_expire_ms)) doors = Doors();
        if (stale(hood.stamp_ms, now_ms, body_expire_ms)) hood.clear();
        if (stale(trunk.stamp_ms, now_ms, body_expire_ms)) trunk.clear();
        if (stale(sunroof.stamp_ms, now_ms, body_expire_ms)) sunroof.clear();
        if (stale(front_win.stamp_ms, now_ms, body_expire_ms)) front_win.clear();
        if (stale(rear_win.stamp_ms, now_ms, body_expire_ms)) rear_win.clear();
        if (stale(low_beam.stamp_ms, now_ms, body_expire_ms)) low_beam.clear();
        if (stale(lamps.stamp_ms, now_ms, body_expire_ms)) lamps.clear();
        if (stale(brake.stamp_ms, now_ms, brake_expire_ms)) brake.clear();
        if (stale(speed.stamp_ms, now_ms, speed_expire_ms)) speed.clear();
        if (stale(exterior.stamp_ms, now_ms, ambient_expire_ms)) exterior.clear();
        advanceWheels(now_ms);
        advanceSnow(now_ms, theme);
    }

    void advanceWheels(uint64_t now_ms) {
        if (!speed.stamp_ms || speed.kmh < 2) { wheel_tick_ms = 0; return; }
        const uint64_t step_ms = speed.kmh < 15 ? 280u : 130u;
        if (!wheel_tick_ms || now_ms < wheel_tick_ms) wheel_tick_ms = now_ms;
        else if (now_ms - wheel_tick_ms >= step_ms) wheel_phase = (wheel_phase + 1u) & 3u, wheel_tick_ms = now_ms;
    }

    void advanceSnow(uint64_t now_ms, Theme theme) {
        if (theme != theme_winter) { snow_tick_ms = 0; return; }
        if (!snow_tick_ms || now_ms < snow_tick_ms) snow_tick_ms = now_ms;
        else if (now_ms - snow_tick_ms >= 220u) snow_phase = (snow_phase + 1u) & 3u, snow_tick_ms = now_ms;
    }

    bool anyData() const {
        return doors.stamp_ms || hood.stamp_ms || trunk.stamp_ms || sunroof.stamp_ms || front_win.stamp_ms ||
               rear_win.stamp_ms || low_beam.stamp_ms || lamps.stamp_ms || brake.stamp_ms || speed.stamp_ms ||
               exterior.stamp_ms;
    }

    // low beam and high beam keep the parking rings lit together
    bool parkingLit() const { return lamps.parking || low_beam.on || lamps.high_beam; }
    bool lowBeamLit() const { return low_beam.on || lamps.high_beam; }
    bool floorLightLit() const { return lowBeamLit() || lamps.front_fog; }

    unsigned wheelFrame() const {
        if (!speed.stamp_ms || speed.kmh < 2) return 0;
        return (speed.kmh >= 45 ? 5u : 1u) + wheel_phase;
    }

    // 0 off (dark studio), 1..4 winter falling snow, 5 summer golden sky sheen
    unsigned atmosphereFrame(Theme theme) const {
        if (theme == theme_winter) return 1u + snow_phase;
        return theme == theme_summer ? 5u : 0u;
    }
};
}
#endif

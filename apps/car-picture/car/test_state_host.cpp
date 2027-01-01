// SPDX-License-Identifier: GPL-3.0-only
// host checks for F10 body/window/lighting state expiry and layered image IDs
#include "apps/car-picture/car/models.hpp"
#include <assert.h>

using namespace car_picture;

static void checkDefaults() {
    Models m;
    m.blank();
    assert(m.ids[0] == Models::base_image);
    assert(m.ids[1] == Models::brake_base);
    assert(m.ids[6] == Models::sunroof_base);
    assert(m.ids[12] == Models::front_fog_base);
    assert(m.ids[13] == Models::front_win_base);
    assert(m.ids[14] == Models::rear_win_base);
    assert(m.ids[15] == Models::floor_light_base);
    assert(m.ids[16] == Models::front_wheel_base);
    assert(m.ids[17] == Models::rear_wheel_base);
    assert(m.ids[18] == Models::media_card_base);
    assert(m.ids[19] == Models::media_eq_base);
    assert(m.ids[20] == Models::media_head_base);
    assert(m.ids[22] == Models::media_toggle_base);
    assert(m.ids[24] == Models::floor_base);
    assert(m.ids[25] == Models::atmosphere_base);
}

static void checkWindowsAndDoors() {
    State s;
    s.front_win.set(win_half, 1000);
    s.rear_win.set(win_open, 1000);
    Models m;
    m.select(s);
    assert(m.ids[13] == Models::front_win_base + 1);
    assert(m.ids[14] == Models::rear_win_base + 2);

    // open door hides its closed-door window overlay
    s.doors.driver = true;
    s.doors.stamp_ms = 1000;
    m.select(s);
    assert(m.ids[7] == Models::driver_front_base + 1);
    assert(m.ids[13] == Models::front_win_base);
    assert(m.ids[14] == Models::rear_win_base + 2);
}

static void checkExpiryAndLights() {
    State s;
    s.doors.passenger = true;
    s.doors.stamp_ms = 2000;
    s.sunroof.set(roof_open, 2000);
    s.front_win.set(win_open, 2000);
    s.lamps.high_beam = true;
    s.lamps.stamp_ms = 2000;
    s.brake.set(true, 2000);

    s.expire(3600);
    assert(!s.brake.on && s.front_win.position == win_open && s.lamps.high_beam);
    Models m;
    m.select(s);
    assert(m.ids[1] == Models::brake_base);
    assert(m.ids[2] == Models::pass_front_base + 1);
    assert(m.ids[9] == Models::parking_base + 1);
    assert(m.ids[10] == Models::low_beam_base + 1);
    assert(m.ids[11] == Models::high_beam_base + 1);
    assert(m.ids[13] == Models::front_win_base + 2);
    assert(m.ids[15] == Models::floor_light_base + 1);

    s.expire(7001);
    assert(!s.anyData());
}

static void checkWheelAnimation() {
    State s;
    Models m;
    s.speed.set(10, 1000);
    s.expire(1000);
    m.select(s);
    assert(m.ids[16] == Models::front_wheel_base + 1 && m.ids[17] == Models::rear_wheel_base + 1);

    // slow crawl waits 280 ms between phase steps
    s.expire(1150);
    assert(s.wheelFrame() == 1);
    s.expire(1300);
    assert(s.wheelFrame() == 2);

    // highway speed switches to the fast blur band and steps every tick
    s.speed.set(80, 1450);
    s.expire(1450);
    assert(s.wheelFrame() == 7);
    s.expire(1600);
    assert(s.wheelFrame() == 8);
    s.expire(1750);
    assert(s.wheelFrame() == 5);

    // stopping or signal expiry returns to stationary rims
    s.expire(3500);
    assert(s.wheelFrame() == 0);
}

static void checkAacpMedia() {
    Media media;
    const char* sample = "G\xC3\xBClpembe \xF0\x9F\x8E\xB5\nBar\xC4\xB1\xC5\x9F Man\xC3\xA7o\n4 25\n";
    assert(media.parseNowPlaying(sample, media_carplay));
    assert(!strcmp(media.title, "G\xC3\xBClpembe") && !strcmp(media.artist, "Bar\xC4\xB1\xC5\x9F Man\xC3\xA7o"));
    assert(!strcmp(media.queue, "5 / 25"));

    media.playing = true;
    media.advanceEq(1000);
    assert(media.eqFrame() == 2 && media.headerFrame() == 1 && media.toggleFrame() == 1);
    media.advanceEq(1300);
    assert(media.eqFrame() == 3);

    // pausing switches status, switches button to play and freezes equalizer on the static frame
    media.playing = false;
    media.advanceEq(1600);
    assert(media.eqFrame() == 1 && media.headerFrame() == 2 && media.toggleFrame() == 2);
    media.advanceEq(2200);
    assert(media.eqFrame() == 1);

    Models m;
    Prefs summer;
    summer.theme = theme_summer;
    m.select(State(), media, summer);
    assert(m.ids[18] == Models::media_card_base + 3 && m.ids[19] == Models::media_eq_base + 6);
    assert(m.ids[20] == Models::media_head_base + 6 && m.ids[22] == Models::media_toggle_base + 4);
    assert(m.ids[24] == Models::floor_base + 2 && m.ids[25] == Models::atmosphere_base + 5);

    // disabling media hides all media layers even when AACP is active
    summer.show_media = false;
    m.select(State(), media, summer);
    assert(m.ids[18] == Models::media_card_base && m.ids[19] == Models::media_eq_base);

    // winter theme animates falling snow frames
    State winter_state;
    winter_state.expire(1000, theme_winter);
    assert(winter_state.atmosphereFrame(theme_winter) == 1);
    winter_state.expire(1250, theme_winter);
    assert(winter_state.atmosphereFrame(theme_winter) == 2);
}

int main() {
    checkDefaults();
    checkWindowsAndDoors();
    checkExpiryAndLights();
    checkWheelAnimation();
    checkAacpMedia();
    return 0;
}

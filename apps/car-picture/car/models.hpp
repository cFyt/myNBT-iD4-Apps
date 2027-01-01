// SPDX-License-Identifier: GPL-3.0-only
// maps the live vehicle, theme and AACP media state to the layered image IDs
#ifndef APPS_CAR_PICTURE_CAR_MODELS_HPP
#define APPS_CAR_PICTURE_CAR_MODELS_HPP
#include "apps/car-picture/car/aacp.hpp"
#include "apps/car-picture/car/prefs.hpp"
#include "apps/car-picture/car/state.hpp"

namespace car_picture {
struct Models {
    enum {
        first_model = 200,
        image_count = 26,
        base_image = 55000,
        brake_base = 55001,
        pass_front_base = 55003,
        pass_rear_base = 55005,
        trunk_base = 55007,
        hood_base = 55009,
        sunroof_base = 55011,
        driver_front_base = 55014,
        driver_rear_base = 55016,
        parking_base = 55018,
        low_beam_base = 55020,
        high_beam_base = 55022,
        front_fog_base = 55024,
        front_win_base = 55026,
        rear_win_base = 55029,
        floor_light_base = 55032,
        front_wheel_base = 55034,
        rear_wheel_base = 55043,
        floor_base = 55053,
        atmosphere_base = 55056,
        media_card_base = 55059,
        media_eq_base = 55063,
        media_head_base = 55074,
        media_prev_base = 55083,
        media_toggle_base = 55085,
        media_next_base = 55088
    };

    unsigned ids[image_count];

    void select(const State& s, const Media& media = Media(), const Prefs& prefs = Prefs()) {
        const unsigned wheel = s.wheelFrame();
        const bool card_on = prefs.show_media && media.active();
        const unsigned toolbar_on = unsigned(media.active());
        ids[0] = base_image;
        ids[1] = brake_base + unsigned(s.brake.on);
        ids[2] = pass_front_base + unsigned(s.doors.passenger);
        ids[3] = pass_rear_base + unsigned(s.doors.passenger_rear);
        ids[4] = trunk_base + unsigned(s.trunk.on);
        ids[5] = hood_base + unsigned(s.hood.on);
        ids[6] = sunroof_base + unsigned(s.sunroof.position);
        ids[7] = driver_front_base + unsigned(s.doors.driver);
        ids[8] = driver_rear_base + unsigned(s.doors.driver_rear);
        ids[9] = parking_base + unsigned(s.parkingLit());
        ids[10] = low_beam_base + unsigned(s.lowBeamLit());
        ids[11] = high_beam_base + unsigned(s.lamps.high_beam);
        ids[12] = front_fog_base + unsigned(s.lamps.front_fog);
        // closed-door glass overlays stay hidden while that door itself is open
        ids[13] = front_win_base + (s.doors.driver ? 0u : unsigned(s.front_win.position));
        ids[14] = rear_win_base + (s.doors.driver_rear ? 0u : unsigned(s.rear_win.position));
        ids[15] = floor_light_base + unsigned(s.floorLightLit());
        ids[16] = front_wheel_base + wheel;
        ids[17] = rear_wheel_base + wheel;
        ids[18] = media_card_base + media.cardFrame(prefs.theme, card_on);
        ids[19] = media_eq_base + media.eqFrame(prefs.theme, card_on);
        ids[20] = media_head_base + media.headerFrame(prefs.theme, card_on);
        ids[21] = media_prev_base + toolbar_on;
        ids[22] = media_toggle_base + media.toggleFrame();
        ids[23] = media_next_base + toolbar_on;
        ids[24] = floor_base + unsigned(prefs.theme);
        ids[25] = atmosphere_base + State::atmosphereFrame(prefs.theme);
    }

    void blank() { select(State(), Media(), Prefs()); }
};
}
#endif

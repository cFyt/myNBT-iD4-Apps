// SPDX-License-Identifier: GPL-3.0-only
// live car view driven by eleven CDS feeds, nbt-aacp media card/controls and OPTION Display menu
#ifndef APPS_CAR_PICTURE_PAGE_SCREEN_HPP
#define APPS_CAR_PICTURE_PAGE_SCREEN_HPP
#include "apps/car-picture/car/car.hpp"
#include "apps/car-picture/home.h"
#include "apps/car-picture/page/parser.hpp"
#include "apps/car-picture/ram_files.h"
#include "platform/sport-page/sport-page.hpp"
#include <stdio.h>
#include <time.h>

namespace sport_page {
class CarPicture : public Screen {
public:
    enum {
        feed_count = 11, rejected_lines = 10,
        first_text = 240, text_count = 4,
        first_tick = 230, tick_count = 4,
        first_press = 40, press_count = 7,
        first_part = 400, part_count = 3,
        option_state_id = 853
    };

    CarPicture()
        : state_(), media_(), prefs_(), models_(), units_(units::metric_units()), rejects_(),
          cp_path_(RAM3_AACP_CP_NOWPLAYING), aa_path_(RAM3_AACP_AA_NOWPLAYING), state_path_(RAM3_AACP_MEDIA_STATE),
          fifo_path_(RAM3_AACP_INPUT_FIFO), prefs_dir_(CAR_PICTURE_HOME), prefs_path_(CAR_PICTURE_HOME "/options"),
          prefs_tmp_(CAR_PICTURE_HOME "/options.tmp"), clock_fn_(0) {
        status_line_[0] = 0;
        prefs_ = car_picture::Prefs::load(prefs_path_);
        models_.blank();
    }

    unsigned first() const { return car_picture::Models::first_model; }
    unsigned count() const { return car_picture::Models::image_count; }
    unsigned readings() const { return 0; }
    void units(const units::Choice& choice) { units_ = choice; }
    unsigned firstText() const { return first_text; }
    unsigned texts() const { return text_count; }
    const char* text(unsigned i) const {
        if (i == 3) return status_line_;
        if (!mediaShown()) return "";
        return i == 0 ? media_.title : i == 1 ? media_.artist : i == 2 ? media_.queue : "";
    }
    unsigned firstTick() const { return first_tick; }
    unsigned ticks() const { return tick_count; }
    bool tick(unsigned i) const { return i < 3 ? unsigned(prefs_.theme) == i : i == 3 && prefs_.show_media; }
    unsigned optionState() const { return option_state_id; }
    unsigned firstPress() const { return first_press; }
    unsigned presses() const { return press_count; }
    unsigned firstPart() const { return first_part; }
    unsigned parts() const { return part_count; }
    bool part(unsigned i) const { return i < part_count && mediaShown(); }

    void press(unsigned i, uint64_t) {
        if (i < 3) {
            static const unsigned keys[3] = {car_picture::Media::key_prev, car_picture::Media::key_play_pause,
                                             car_picture::Media::key_next};
            if (mediaShown()) car_picture::Media::sendKey(fifo_path_, keys[i]);
            return;
        }
        if (i < 6) prefs_.theme = car_picture::Theme(i - 3);
        else if (i == 6) prefs_.show_media = !prefs_.show_media;
        else return;
        prefs_.save(prefs_dir_, prefs_path_, prefs_tmp_);
    }

    const Feed* feed(unsigned i) const {
        static const Feed specs[feed_count] = {
            {"sensors.doors", 200, 1000, true},
            {"sensors.lid", 300, 1500, true},
            {"sensors.trunk", 300, 1500, true},
            {"controls.sunroof", 300, 1500, true},
            {"controls.headlights", 200, 1000, true},
            {"controls.lights", 200, 1000, true},
            {"driving.brakeContact", 100, 500, true},
            {"controls.windowDriverFront", 200, 1000, true},
            {"controls.windowDriverRear", 200, 1000, true},
            {"driving.speedActual", 200, 1000, false},
            {"sensors.temperatureExterior", 1000, 3000, false}
        };
        return i < feed_count ? specs + i : 0;
    }

    void enter() { state_ = car_picture::State(), media_.clear(), status_line_[0] = 0; }

    void expire(uint64_t now_ms) {
        state_.expire(now_ms, prefs_.theme);
        if (prefs_.show_media) media_.poll(cp_path_, aa_path_, state_path_, now_ms);
        else media_.clear();
        const time_t wall = clock_fn_ ? clock_fn_() : time(0);
        car_picture::formatStatusBar(wall, state_.exterior, units_.fahrenheit, status_line_, sizeof status_line_);
    }

    void deliver(unsigned i, const char* text, uint64_t ms) {
        if (i >= feed_count) return;
        if (!ms) text = 0;
        bool ok = false;
        switch (i) {
        case 0: ok = car_picture::parser::doors(text, ms, state_.doors); break;
        case 1: ok = car_picture::parser::flag(text, "lid", 2, ms, state_.hood); break;
        case 2: ok = car_picture::parser::flag(text, "trunk", 2, ms, state_.trunk); break;
        case 3: ok = car_picture::parser::sunroof(text, ms, state_.sunroof); break;
        case 4: ok = car_picture::parser::flag(text, "headlights", 2, ms, state_.low_beam); break;
        case 5: ok = car_picture::parser::lamps(text, ms, state_.lamps); break;
        case 6: ok = car_picture::parser::brake(text, ms, state_.brake); break;
        case 7: ok = car_picture::parser::window(text, "windowDriverFront", ms, state_.front_win); break;
        case 8: ok = car_picture::parser::window(text, "windowDriverRear", ms, state_.rear_win); break;
        case 9: ok = car_picture::parser::speed(text, ms, state_.speed); break;
        case 10: ok = car_picture::parser::exteriorTemp(text, ms, state_.exterior); break;
        }
        if (!ok && text && rejects_[i] < rejected_lines) ++rejects_[i], logRejected(i, text, ms);
    }

    void select(const SportData&, unsigned* ids) { models_.select(state_, media_, prefs_), copy(models_, ids); }
    void blank(unsigned* ids) { models_.blank(), copy(models_, ids); }
    void setAacpPaths(const char* cp, const char* aa, const char* st, const char* fifo) {
        cp_path_ = cp, aa_path_ = aa, state_path_ = st, fifo_path_ = fifo;
    }
    void setPrefsPaths(const char* dir, const char* path, const char* tmp) {
        prefs_dir_ = dir, prefs_path_ = path, prefs_tmp_ = tmp;
        prefs_ = car_picture::Prefs::load(prefs_path_);
    }
    void setClock(time_t (*fn)()) { clock_fn_ = fn; }
    const car_picture::State& state() const { return state_; }
    const car_picture::Media& media() const { return media_; }
    const car_picture::Prefs& prefs() const { return prefs_; }

private:
    bool mediaShown() const { return prefs_.show_media && media_.active(); }
    static void logRejected(unsigned i, const char* text, uint64_t ms) {
        char line[156];
        snprintf(line, sizeof line, "rejected feed %u at %llu ms: %.100s", i, (unsigned long long)ms, text);
        note(line);
    }

    car_picture::State state_;
    car_picture::Media media_;
    car_picture::Prefs prefs_;
    car_picture::Models models_;
    units::Choice units_;
    unsigned rejects_[feed_count];
    char status_line_[text_size];
    const char *cp_path_, *aa_path_, *state_path_, *fifo_path_;
    const char *prefs_dir_, *prefs_path_, *prefs_tmp_;
    time_t (*clock_fn_)();
};
}
#endif

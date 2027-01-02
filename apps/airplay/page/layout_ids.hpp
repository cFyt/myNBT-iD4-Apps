// SPDX-License-Identifier: GPL-3.0-only
// iDrive state, action and model ids shared with page_layout.py
#ifndef APPS_AIRPLAY_PAGE_LAYOUT_IDS_HPP
#define APPS_AIRPLAY_PAGE_LAYOUT_IDS_HPP

namespace airplay {
enum {
    home_screen = 100,
    settings_screen = 110,
    act_toggle = 410,
    act_transport = 420,
    act_audio = 421,
    act_video = 422,
    act_fit = 423,
    act_pin = 424,
    act_restore = 425,
    act_reset = 426,
    home_status_row = 0,
    home_hint_row = 1,
    home_toggle_row = 2,
    home_summary_row = 4,
    set_transport_row = 0,
    set_audio_row = 1,
    set_video_row = 2,
    set_fit_row = 3,
    set_pin_row = 4,
    set_restore_row = 5,
    set_reset_row = 6,
    set_note_row = 7,
    max_rows = 8
};

inline unsigned componentId(unsigned state, unsigned slot) { return 1000u + state * 24u + slot; }
inline unsigned modelId(unsigned state, unsigned slot) { return componentId(state, slot) + 10000u; }
}
#endif

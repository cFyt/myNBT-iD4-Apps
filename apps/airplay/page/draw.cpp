// SPDX-License-Identifier: GPL-3.0-only
// dynamic labels and button values for the AirPlay Home and Settings screens
#include "apps/airplay/page/page.hpp"
#include "platform/idrive/wide_text.hpp"
#include <stdio.h>
#include <string.h>

namespace airplay {
using page_runtime::Said;
using page_runtime::Wide;
using page_runtime::said_size;

void Page::sendRow(unsigned state, unsigned slot, const char* text) {
    const unsigned idx = state == settings_screen ? 1u : 0u;
    if (slot >= max_rows || strcmp(shown_[idx][slot], text) == 0) return;
    snprintf(shown_[idx][slot], sizeof shown_[idx][slot], "%s", text);
    const Wide<said_size> wide(text);
    const bmw::BasicString<unsigned short> value(wide.text);
    updateModel(modelId(state, slot), value);
}

static const char* stateLabel(RunState st) {
    static const char* const labels[] = {"Stopped", "Starting", "Ready", "Connected", "CarPlay active"};
    return labels[st >= state_stopped && st <= state_busy ? st : 0];
}

void Page::drawHome() {
    char line[said_size];
    if (service_.pin()[0]) snprintf(line, sizeof line, "PIN: %s", service_.pin());
    else snprintf(line, sizeof line, "%s", Said(stateLabel(service_.state())).text);
    sendRow(home_screen, home_status_row, line);

    if (settings_.transport == transport_wifi)
        snprintf(line, sizeof line, "Wi-Fi: %s / %s", settings_.ssid, settings_.pass);
    else
        snprintf(line, sizeof line, "%s: %s", Said("Network").text, Said(transportName(settings_.transport)).text);
    sendRow(home_screen, home_hint_row, line);

    const char* action = service_.running() ? "Stop AirPlay" : "Start AirPlay";
    sendRow(home_screen, home_toggle_row, Said(action).text);

    snprintf(line, sizeof line, "%s | %s", Said(audioName(settings_.audio)).text, videoName(settings_.video));
    sendRow(home_screen, home_summary_row, line);
}

void Page::drawSettings() {
    char line[said_size];
    snprintf(line, sizeof line, "%s: %s", Said("Network").text, Said(transportName(settings_.transport)).text);
    sendRow(settings_screen, set_transport_row, line);

    snprintf(line, sizeof line, "%s: %s", Said("Audio").text, Said(audioName(settings_.audio)).text);
    sendRow(settings_screen, set_audio_row, line);

    snprintf(line, sizeof line, "%s: %s", Said("Video").text, videoName(settings_.video));
    sendRow(settings_screen, set_video_row, line);

    snprintf(line, sizeof line, "%s: %s", Said("Picture").text, Said(fitName(settings_.fit)).text);
    sendRow(settings_screen, set_fit_row, line);

    snprintf(line, sizeof line, "PIN: %s", Said(settings_.pin ? "On" : "Off").text);
    sendRow(settings_screen, set_pin_row, line);

    snprintf(line, sizeof line, "%s: %s", Said("Restore audio").text,
             Said(settings_.restore_audio ? "On" : "Off").text);
    sendRow(settings_screen, set_restore_row, line);

    sendRow(settings_screen, set_reset_row, Said("Reset defaults").text);
    sendRow(settings_screen, set_note_row, note_[0] ? Said(note_).text : "");
}

void Page::draw() {
    if (focused_ == home_screen) drawHome();
    else if (focused_ == settings_screen) drawSettings();
}
}

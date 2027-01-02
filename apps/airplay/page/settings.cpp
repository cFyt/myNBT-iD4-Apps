// SPDX-License-Identifier: GPL-3.0-only
// load, save and cycle persistent AirPlay settings
#include "apps/airplay/page/settings.hpp"
#include "apps/airplay/page/layout_ids.hpp"
#include "platform/idrive/startup_guard.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace airplay {
void defaults(Settings& s) {
    memset(&s, 0, sizeof s);
    s.transport = transport_wifi;
    s.audio = audio_most_f3;
    s.video = video_720p30;
    s.fit = fit_aspect;
    s.pin = 0;
    s.restore_audio = 1;
    snprintf(s.ssid, sizeof s.ssid, "%s", "BMW-NBT-AirPlay");
    snprintf(s.pass, sizeof s.pass, "%s", "bmwairplay1234");
    s.channel = 36;
}

static int clampRange(int value, int limit, int fallback) {
    return (value >= 0 && value < limit) ? value : fallback;
}

static void parseLine(const char* line, Settings& s) {
    char key[32], val[80];
    if (sscanf(line, "%31[^=]=%79[^\r\n]", key, val) != 2) return;
    if (!strcmp(key, "transport")) s.transport = clampRange(atoi(val), transport_count, s.transport);
    else if (!strcmp(key, "audio")) s.audio = clampRange(atoi(val), audio_count, s.audio);
    else if (!strcmp(key, "video")) s.video = clampRange(atoi(val), video_count, s.video);
    else if (!strcmp(key, "fit")) s.fit = clampRange(atoi(val), fit_count, s.fit);
    else if (!strcmp(key, "pin")) s.pin = atoi(val) ? 1 : 0;
    else if (!strcmp(key, "restore")) s.restore_audio = atoi(val) ? 1 : 0;
    else if (!strcmp(key, "channel")) s.channel = atoi(val) > 0 ? atoi(val) : 36;
    else if (!strcmp(key, "ssid") && val[0]) snprintf(s.ssid, sizeof s.ssid, "%s", val);
    else if (!strcmp(key, "pass") && strlen(val) >= 8) snprintf(s.pass, sizeof s.pass, "%s", val);
}

void loadSettings(const char* path, Settings& s) {
    defaults(s);
    FILE* file = fopen(path, "r");
    if (!file) return;
    char line[128];
    while (fgets(line, sizeof line, file)) parseLine(line, s);
    fclose(file);
}

bool saveSettings(const char* directory, const char* path, const char* tmp, const Settings& s) {
    char buf[320];
    const int n = snprintf(buf, sizeof buf,
        "transport=%d\naudio=%d\nvideo=%d\nfit=%d\npin=%d\nrestore=%d\nchannel=%d\nssid=%s\npass=%s\n",
        s.transport, s.audio, s.video, s.fit, s.pin, s.restore_audio, s.channel, s.ssid, s.pass);
    if (n <= 0 || static_cast<size_t>(n) >= sizeof buf) return false;
    unlink(tmp);
    const int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool ok = write(fd, buf, static_cast<size_t>(n)) == n && fsync(fd) == 0;
    if (close(fd) != 0 || !ok || rename(tmp, path) != 0) {
        unlink(tmp);
        return false;
    }
    page_guard::sync_directory(directory);
    return true;
}

void cycleSetting(Settings& s, unsigned action) {
    if (action == act_transport) s.transport = (s.transport + 1) % transport_count;
    else if (action == act_audio) s.audio = (s.audio + 1) % audio_count;
    else if (action == act_video) s.video = (s.video + 1) % video_count;
    else if (action == act_fit) s.fit = (s.fit + 1) % fit_count;
    else if (action == act_pin) s.pin = s.pin ? 0 : 1;
    else if (action == act_restore) s.restore_audio = s.restore_audio ? 0 : 1;
    else if (action == act_reset) defaults(s);
}

const char* transportName(int mode) { return mode == transport_wifi ? "TP-Link USB" : "Head unit"; }

const char* audioName(int mode) {
    static const char* const names[audio_count] = {"MOST F3", "MOST B8", "Manual", "Off"};
    return names[clampRange(mode, audio_count, 0)];
}

const char* videoName(int mode) {
    static const char* const names[video_count] = {"720p 30 fps", "720p 60 fps", "540p 30 fps"};
    return names[clampRange(mode, video_count, 0)];
}

const char* fitName(int mode) { return mode == fit_stretch ? "Full width" : "Aspect"; }
}

// SPDX-License-Identifier: GPL-3.0-only
// persistent AirPlay settings edited from Multimedia > AirPlay > Settings
#ifndef APPS_AIRPLAY_PAGE_SETTINGS_HPP
#define APPS_AIRPLAY_PAGE_SETTINGS_HPP

namespace airplay {
enum TransportMode { transport_wifi = 0, transport_posix = 1, transport_count = 2 };
enum AudioMode { audio_most_f3 = 0, audio_most_b8 = 1, audio_manual = 2, audio_off = 3, audio_count = 4 };
enum VideoMode { video_720p30 = 0, video_720p60 = 1, video_540p30 = 2, video_count = 3 };
enum FitMode { fit_aspect = 0, fit_stretch = 1, fit_count = 2 };

struct Settings {
    int transport;
    int audio;
    int video;
    int fit;
    int pin;
    int restore_audio;
    char ssid[33];
    char pass[64];
    int channel;
};

void defaults(Settings& s);
void loadSettings(const char* path, Settings& s);
bool saveSettings(const char* directory, const char* path, const char* tmp, const Settings& s);
void cycleSetting(Settings& s, unsigned action);
const char* transportName(int mode);
const char* audioName(int mode);
const char* videoName(int mode);
const char* fitName(int mode);
}
#endif

// SPDX-License-Identifier: GPL-3.0-only
// spawn, monitor and stop nbt_airplay and optional isolated nbt_wifi
#include "apps/airplay/page/service.hpp"
#include "apps/airplay/page/runtime_paths.hpp"
#include "platform/idrive/program.hpp"
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace airplay {
Service::Service() : receiver_(-1), wifi_(-1), state_(state_stopped), pin_() {}

static bool alive(pid_t pid) { return pid > 0 && kill(pid, 0) == 0; }

static bool writeWifiConf(const Settings& s) {
    char buf[256];
    const int n = snprintf(buf, sizeof buf, "ssid=%s\npassphrase=%s\ncountry=DE\nchannel=%d\n",
                           s.ssid, s.pass, s.channel > 0 ? s.channel : 36);
    if (n <= 0 || static_cast<size_t>(n) >= sizeof buf) return false;
    const int fd = open(RAM3_AIRPLAY_WIFI_CONF, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    const bool ok = write(fd, buf, static_cast<size_t>(n)) == n;
    close(fd);
    return ok;
}

bool Service::startWifi(const Settings& s) {
    if (s.transport != transport_wifi) return true;
    if (access(AIRPLAY_WIFI_BIN, X_OK) != 0) {
        log("wifi helper missing; using existing socket if present");
        return true;
    }
    if (!writeWifiConf(s)) return false;
    unlink(RAM3_AIRPLAY_WIFI_SOCK);
    const int fd = open(RAM3_AIRPLAY_WIFI_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    const char* const args[] = {
        AIRPLAY_WIFI_BIN, "--conf", RAM3_AIRPLAY_WIFI_CONF, "--socket", RAM3_AIRPLAY_WIFI_SOCK, 0
    };
    wifi_ = page_runtime::run_program(args, fd >= 0 ? fd : -1);
    if (fd >= 0) close(fd);
    log(wifi_ > 0 ? "started isolated nbt_wifi" : "failed to start nbt_wifi");
    return wifi_ > 0;
}

static unsigned buildArgs(const Settings& s, const char** argv) {
    unsigned n = 0;
    argv[n++] = receiver_bin;
    argv[n++] = "--name";
    argv[n++] = "BMW NBT AirPlay";
    argv[n++] = "--port";
    argv[n++] = "7000";
    argv[n++] = "--adv";
    argv[n++] = s.video == video_540p30 ? "960x540" : "1280x720";
    argv[n++] = "--fps";
    argv[n++] = s.video == video_720p60 ? "60" : "30";
    if (s.fit == fit_stretch) argv[n++] = "--stretch";
    if (s.pin) argv[n++] = "--pin";
    if (!s.restore_audio) argv[n++] = "--no-most-restore";
    if (s.transport == transport_wifi) {
        argv[n++] = "--wifi-sock";
        argv[n++] = RAM3_AIRPLAY_WIFI_SOCK;
    }
    if (s.audio == audio_off) {
        argv[n++] = "--no-audio";
    } else {
        argv[n++] = "--endpoint";
        argv[n++] = s.audio == audio_most_b8 ? "input_stereo_3" : "input_multich_0";
        argv[n++] = "--most-audio";
        argv[n++] = s.audio == audio_manual ? "off" : "auto";
    }
    argv[n++] = "--log";
    argv[n++] = RAM3_AIRPLAY_SERVICE_LOG;
    argv[n] = 0;
    return n;
}

bool Service::start(const Settings& settings) {
    if (alive(receiver_)) return true;
    pin_[0] = 0;
    if (access(RAM3_CARPLAY_WINDOW, F_OK) == 0) {
        state_ = state_busy;
        log("window 1024 held by CarPlay");
        return false;
    }
    if (access(receiver_bin, X_OK) != 0) {
        state_ = state_stopped;
        log("nbt_airplay binary missing");
        return false;
    }
    (void)startWifi(settings);
    const char* argv[28];
    buildArgs(settings, argv);
    const int fd = open(RAM3_AIRPLAY_SERVICE_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    receiver_ = page_runtime::run_program(argv, fd >= 0 ? fd : -1);
    if (fd >= 0) close(fd);
    if (receiver_ <= 0) {
        stopPid(wifi_);
        state_ = state_stopped;
        log("failed to spawn nbt_airplay");
        return false;
    }
    state_ = state_starting;
    log("started nbt_airplay");
    return true;
}

void Service::stopPid(pid_t& pid) {
    if (pid > 0) {
        kill(pid, SIGTERM);
        pid = -1;
    }
}

void Service::stop() {
    stopPid(receiver_);
    stopPid(wifi_);
    pin_[0] = 0;
    state_ = state_stopped;
    log("stopped nbt_airplay");
}

void Service::scanLog() {
    FILE* file = fopen(RAM3_AIRPLAY_SERVICE_LOG, "r");
    if (!file) return;
    if (fseek(file, -4096, SEEK_END) != 0) rewind(file);
    char line[256];
    while (fgets(line, sizeof line, file)) {
        if (strstr(line, "ACTIVE on TCP port")) state_ = state_ready;
        else if (strstr(line, "AirPlay client connected")) state_ = state_connected;
        else if (strstr(line, "AirPlay client disconnected")) state_ = state_ready;
        const char* p = strstr(line, "AIRPLAY PAIRING PIN: ");
        if (p) sscanf(p + 21, "%15s", pin_);
    }
    fclose(file);
}

void Service::poll() {
    if (receiver_ > 0 && !alive(receiver_)) {
        receiver_ = -1;
        stopPid(wifi_);
        pin_[0] = 0;
        state_ = state_stopped;
        log("nbt_airplay exited");
        return;
    }
    if (receiver_ > 0) scanLog();
}
}

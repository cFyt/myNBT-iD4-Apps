// SPDX-License-Identifier: GPL-3.0-only
// child process supervision for nbt_airplay and isolated nbt_wifi
#ifndef APPS_AIRPLAY_PAGE_SERVICE_HPP
#define APPS_AIRPLAY_PAGE_SERVICE_HPP

#include "apps/airplay/page/settings.hpp"
#include <sys/types.h>

namespace airplay {
enum RunState { state_stopped = 0, state_starting = 1, state_ready = 2, state_connected = 3, state_busy = 4 };

class Service {
public:
    Service();
    bool start(const Settings& settings);
    void stop();
    void poll();
    bool running() const { return receiver_ > 0; }
    RunState state() const { return state_; }
    const char* pin() const { return pin_; }

private:
    bool startWifi(const Settings& settings);
    void scanLog();
    void stopPid(pid_t& pid);

    pid_t receiver_;
    pid_t wifi_;
    RunState state_;
    char pin_[16];
};
}
#endif

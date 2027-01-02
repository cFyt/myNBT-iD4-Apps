// SPDX-License-Identifier: GPL-3.0-only
// flash, RAM and session log paths for the AirPlay plugin
#ifndef APPS_AIRPLAY_PAGE_RUNTIME_PATHS_HPP
#define APPS_AIRPLAY_PAGE_RUNTIME_PATHS_HPP

#include "apps/airplay/home.h"
#include "apps/airplay/ram_files.h"
#include "platform/idrive/startup_guard.hpp"
#include "platform/session-log/session-log.hpp"

namespace airplay {
static const char* const proven_flag = AIRPLAY_HOME "/proven";
static const char* const proven_tmp = AIRPLAY_HOME "/proven.tmp";
static const char* const settings_path = AIRPLAY_HOME "/settings.conf";
static const char* const settings_tmp = AIRPLAY_HOME "/settings.conf.tmp";
static const char* const receiver_bin = AIRPLAY_HOME "/nbt_airplay";

static const page_guard::Paths guard_paths = {
    AIRPLAY_HOME, AIRPLAY_HOME "/armed", AIRPLAY_HOME "/attempt", AIRPLAY_HOME "/attempt.tmp",
    AIRPLAY_HOME "/disabled", AIRPLAY_HOME "/disabled.tmp", RAM3_AIRPLAY_LOADED,
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};

static const session_log::Paths log_paths = {
    AIRPLAY_HOME "/nbt_log", "/nbt-log-airplay", AIRPLAY_HOME, RAM3_AIRPLAY_PAGE_LOG,
    RAM3_AIRPLAY_SERVICE_LOG, SESSION_LOG_FOLDER "airplay"
};

inline void log(const char* text) { session_log::say(log_paths.page_log, text); }

inline bool allow() {
    const char* decision = "";
    const bool proven = !page_guard::absent(proven_flag);
    const bool ok = proven ? page_guard::allow_proven(guard_paths, decision)
                           : page_guard::allow(guard_paths, decision);
    log(decision);
    return ok;
}

inline bool proveStart() {
    if (!page_guard::absent(proven_flag)) return true;
    const bool ok = page_guard::mark(guard_paths.directory, proven_flag, proven_tmp) &&
                    page_guard::prove(guard_paths);
    log(ok ? "proof: attempt removed" : "proof: write failed");
    return ok;
}
}
#endif

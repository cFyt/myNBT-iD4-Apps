// SPDX-License-Identifier: GPL-3.0-only
// exported iDrive plugin lifecycle for AirPlay
#include "apps/airplay/page/page.hpp"
#include "apps/airplay/page/runtime_paths.hpp"
#include "platform/while-driving/while-driving.hpp"
#include <new>
#include <stdlib.h>

namespace airplay {
static bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name,
                              const bmw::Bundle& params, const bmw::Bundle& config) {
    if (!allow()) return 0;
    session_log::open(log_paths);
    while_driving::allow(name, log);
    void* memory = malloc(sizeof(Page));
    Page* page = memory ? new (memory) Page(dispatcher, name, params, config) : 0;
    if (!page || !page->start()) {
        log("start failed");
        session_log::keep(log_paths);
        return 0;
    }
    page->schedule();
    log("ready");
    return page;
}

static void destroy(bmw::PluginApp* app) {
    // the dispatcher may retain posted tasks past stop
    static_cast<Page*>(app)->close();
}

struct Descriptor {
    unsigned short major, minor;
    const char* name;
    const char* vendor;
    bmw::PluginApp* (*create)(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void (*destroy)(bmw::PluginApp*);
};
}

extern "C" {
__attribute__((visibility("default"))) airplay::Descriptor pluginAppInfo =
    {1, 1, "AirPlay", "NBT-Project", airplay::create, airplay::destroy};
}

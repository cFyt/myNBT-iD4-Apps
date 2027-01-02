// SPDX-License-Identifier: GPL-3.0-only
// iDrive Multimedia plugin state and callbacks for AirPlay
#ifndef APPS_AIRPLAY_PAGE_PAGE_HPP
#define APPS_AIRPLAY_PAGE_PAGE_HPP

#include "apps/airplay/page/layout_ids.hpp"
#include "apps/airplay/page/service.hpp"
#include "apps/airplay/page/settings.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/notice.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "platform/idrive/wakeup.hpp"
#include <pthread.h>

namespace airplay {
class Page : public bmw::PluginApp {
public:
    Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& config);
    void schedule();
    void close();

private:
    class Task : public bmw::Runnable {
    public:
        Task(Page& page, void (Page::*run)()) : page_(page), run_(run) {}
        void run() { (page_.*run_)(); }
    private:
        Page& page_;
        void (Page::*run_)();
    };

    struct Route { Page* page; unsigned id; };
    static bool focus(void* object, const bmw::Parcel& parcel);
    static bool pressToggle(void* object, const bmw::Parcel& parcel);
    static bool pressSetting(void* object, const bmw::Parcel& parcel);
    static void wake(void* context, unsigned ticket);
    static void proofDue(void* context, unsigned ticket);

    void registerHandlers();
    void tick();
    void prove();
    void draw();
    void drawHome();
    void drawSettings();
    void sendRow(unsigned state, unsigned slot, const char* text);

    enum { proof_delay_ms = 120000, poll_ms = 1000, proof_asks = 24 };
    Task tick_, proof_;
    page_runtime::Wakeup wakeup_, proof_clock_;
    page_runtime::Notice notice_;
    const uint64_t created_;
    pthread_mutex_t lock_;
    Route focus_routes_[2];
    Route setting_routes_[7];
    Settings settings_;
    Service service_;
    unsigned focused_, timer_, proof_posts_;
    bool closing_, proof_done_, pending_;
    char note_[64];
    char shown_[2][max_rows][page_runtime::said_size];
};
}
#endif

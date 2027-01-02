// SPDX-License-Identifier: GPL-3.0-only
// focus lifecycle, button actions, timers and startup proof for AirPlay
#include "apps/airplay/page/page.hpp"
#include "apps/airplay/page/runtime_paths.hpp"
#include <string.h>

namespace airplay {
Page::Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& config)
    : PluginApp(dispatcher, bmw::BasicString<char>(name), params, config),
      tick_(*this, &Page::tick), proof_(*this, &Page::prove),
      wakeup_(wake, this), proof_clock_(proofDue, this), notice_(*this, log),
      created_(page_runtime::now_ms()), focus_routes_(), setting_routes_(),
      settings_(), service_(), focused_(0), timer_(0), proof_posts_(0),
      closing_(false), proof_done_(!page_guard::absent(proven_flag)), pending_(false),
      note_(), shown_() {
    pthread_mutex_init(&lock_, 0);
    page_runtime::words().load(guard_paths.directory);
    loadSettings(settings_path, settings_);
    registerHandlers();
}

void Page::registerHandlers() {
    static const unsigned screens[2] = {home_screen, settings_screen};
    for (unsigned i = 0; i < 2; ++i) {
        focus_routes_[i].page = this;
        focus_routes_[i].id = screens[i];
        const bmw::FocusHandler h = {&focus_routes_[i], focus};
        addHandler(screens[i], 1, h);
    }
    const bmw::FocusHandler toggle = {this, pressToggle};
    addHandler(act_toggle, toggle);
    static const unsigned actions[7] = {act_transport, act_audio, act_video, act_fit, act_pin, act_restore, act_reset};
    for (unsigned i = 0; i < 7; ++i) {
        setting_routes_[i].page = this;
        setting_routes_[i].id = actions[i];
        const bmw::FocusHandler h = {&setting_routes_[i], pressSetting};
        addHandler(actions[i], h);
    }
}
void Page::schedule() {
    if (proof_done_) return;
    if (!proof_clock_.arm(proof_delay_ms, 0)) post(&proof_, proof_delay_ms);
    notice_.start();
}
void Page::wake(void* context, unsigned ticket) {
    Page& p = *static_cast<Page*>(context);
    pthread_mutex_lock(&p.lock_);
    const bool run = !p.closing_ && p.pending_ && ticket == p.timer_;
    pthread_mutex_unlock(&p.lock_);
    if (run) p.post(&p.tick_, 0);
}

void Page::proofDue(void* context, unsigned) {
    Page& p = *static_cast<Page*>(context);
    pthread_mutex_lock(&p.lock_);
    const bool ask = !p.closing_ && !p.proof_done_ && p.proof_posts_++ < proof_asks;
    pthread_mutex_unlock(&p.lock_);
    if (!ask) return;
    p.post(&p.proof_, 0);
    p.proof_clock_.arm(5000, 0);
}

void Page::prove() {
    pthread_mutex_lock(&lock_);
    const uint64_t age = page_runtime::now_ms() - created_;
    const bool open = !closing_ && !proof_done_;
    if (open && age >= proof_delay_ms) proof_done_ = proveStart();
    pthread_mutex_unlock(&lock_);
    if (open && age < proof_delay_ms) post(&proof_, proof_delay_ms - static_cast<unsigned>(age));
}

bool Page::focus(void* object, const bmw::Parcel& parcel) {
    const Route& route = *static_cast<Route*>(object);
    Page& p = *route.page;
    bool active = false;
    if (!parcel.readBool(active)) return false;
    pthread_mutex_lock(&p.lock_);
    bool arm = false;
    if (!p.closing_ && active) {
        session_log::keep(log_paths);
        p.focused_ = route.id;
        memset(p.shown_, 0, sizeof p.shown_);
        p.service_.poll();
        p.draw();
        arm = !p.pending_;
        p.pending_ = true;
    } else if (p.focused_ == route.id) {
        p.focused_ = 0;
        p.pending_ = false;
    }
    const unsigned ticket = arm ? ++p.timer_ : 0;
    pthread_mutex_unlock(&p.lock_);
    if (arm) p.wakeup_.arm(poll_ms, ticket);
    return true;
}

bool Page::pressToggle(void* object, const bmw::Parcel&) {
    Page& p = *static_cast<Page*>(object);
    pthread_mutex_lock(&p.lock_);
    if (!p.closing_) {
        if (p.service_.running()) p.service_.stop();
        else (void)p.service_.start(p.settings_);
        p.draw();
    }
    pthread_mutex_unlock(&p.lock_);
    return true;
}

bool Page::pressSetting(void* object, const bmw::Parcel&) {
    const Route& route = *static_cast<Route*>(object);
    Page& p = *route.page;
    pthread_mutex_lock(&p.lock_);
    if (!p.closing_) {
        cycleSetting(p.settings_, route.id);
        const bool saved = saveSettings(guard_paths.directory, settings_path, settings_tmp, p.settings_);
        const char* msg = !saved ? "Save failed" : route.id == act_reset ? "Defaults restored" : "Saved";
        snprintf(p.note_, sizeof p.note_, "%s", msg);
        p.draw();
    }
    pthread_mutex_unlock(&p.lock_);
    return true;
}

void Page::tick() {
    pthread_mutex_lock(&lock_);
    const bool keep = !closing_ && pending_ && focused_ != 0;
    unsigned ticket = 0;
    if (keep) {
        service_.poll();
        draw();
        ticket = ++timer_;
    }
    pthread_mutex_unlock(&lock_);
    if (keep) wakeup_.arm(poll_ms, ticket);
}

void Page::close() {
    pthread_mutex_lock(&lock_);
    closing_ = true;
    focused_ = 0;
    pending_ = false;
    service_.stop();
    pthread_mutex_unlock(&lock_);
    proof_clock_.close();
    notice_.close();
    wakeup_.close();
    stop();
}
}

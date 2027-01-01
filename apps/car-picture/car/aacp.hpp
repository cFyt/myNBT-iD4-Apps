// SPDX-License-Identifier: GPL-3.0-only
// reads live CarPlay / Android Auto now-playing files from nbt-aacp and sends media keys via its FIFO
#ifndef APPS_CAR_PICTURE_CAR_AACP_HPP
#define APPS_CAR_PICTURE_CAR_AACP_HPP
#include "apps/car-picture/car/prefs.hpp"
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace car_picture {
enum MediaSource { media_none = 0, media_carplay = 1, media_android = 2 };

struct Media {
    enum { key_play_pause = 85, key_next = 87, key_prev = 88, eq_step_ms = 260 };

    MediaSource source;
    bool playing;
    unsigned eq_phase;
    uint64_t eq_tick_ms;
    char title[48], artist[48], queue[16];

    Media() : source(media_none), playing(false), eq_phase(0), eq_tick_ms(0) { title[0] = artist[0] = queue[0] = 0; }
    bool active() const { return source != media_none && title[0] != 0; }
    // 0 hidden, 1 dark studio, 2 winter frost, 3 summer amber
    unsigned cardFrame(Theme theme, bool visible = true) const {
        return (!visible || !active()) ? 0u : 1u + unsigned(theme);
    }
    // 0 hidden, 1..5 cool blue (1 paused, 2..5 playing), 6..10 warm amber (6 paused, 7..10 playing)
    unsigned eqFrame(Theme theme = theme_dark, bool visible = true) const {
        if (!visible || !active()) return 0;
        const unsigned base = theme == theme_summer ? 6u : 1u;
        return playing ? base + 1u + eq_phase : base;
    }
    // 0 hidden, 1..4 cool blue (CP play/pause, AA play/pause), 5..8 warm amber
    unsigned headerFrame(Theme theme = theme_dark, bool visible = true) const {
        if (!visible || !active()) return 0;
        const unsigned palette = theme == theme_summer ? 4u : 0u;
        const unsigned base = palette + (source == media_carplay ? 1u : 3u);
        return playing ? base : base + 1u;
    }
    // 0 hidden, 1..2 cool blue pause/play, 3..4 warm amber pause/play
    unsigned toggleFrame(Theme theme = theme_dark, bool visible = true) const {
        if (!visible || !active()) return 0;
        const unsigned base = theme == theme_summer ? 3u : 1u;
        return playing ? base : base + 1u;
    }

    void clear() { source = media_none, playing = false, eq_tick_ms = 0, title[0] = artist[0] = queue[0] = 0; }

    // freezes equalizer phase when paused and steps smoothly while playing
    void advanceEq(uint64_t now_ms) {
        if (!active() || !playing) { eq_tick_ms = 0; return; }
        if (!eq_tick_ms || now_ms < eq_tick_ms) eq_tick_ms = now_ms;
        else if (now_ms - eq_tick_ms >= eq_step_ms) eq_phase = (eq_phase + 1u) & 3u, eq_tick_ms = now_ms;
    }

    // keeps valid 1..3 byte UTF-8 (BMP) and skips 4-byte emoji sequences iDrive cannot render
    static void cleanLine(const char* start, const char* end, char* out, unsigned cap) {
        unsigned n = 0;
        const unsigned char* p = reinterpret_cast<const unsigned char*>(start);
        const unsigned char* const stop = reinterpret_cast<const unsigned char*>(end);
        while (p < stop && (*p == ' ' || *p == '\t')) ++p;
        while (p < stop && n + 1 < cap) {
            if (*p < 0x80) {
                const char c = (*p == '\t' || *p == '\r') ? ' ' : char(*p);
                if (c >= 0x20) out[n++] = c;
                ++p;
            } else if (*p >= 0xC2 && *p < 0xE0 && p + 1 < stop && (p[1] & 0xC0) == 0x80) {
                if (n + 2 >= cap) break;
                out[n++] = char(p[0]), out[n++] = char(p[1]), p += 2;
            } else if (*p >= 0xE0 && *p < 0xF0 && p + 2 < stop && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
                if (n + 3 >= cap) break;
                out[n++] = char(p[0]), out[n++] = char(p[1]), out[n++] = char(p[2]), p += 3;
            } else if (*p >= 0xF0 && p + 3 < stop) p += 4;
            else ++p;
        }
        while (n && out[n - 1] == ' ') --n;
        out[n] = 0;
    }

    bool parseNowPlaying(const char* raw, MediaSource src) {
        if (!raw || !*raw) return false;
        const char* nl1 = strchr(raw, '\n');
        char next_title[48], next_artist[48], next_queue[16];
        cleanLine(raw, nl1 ? nl1 : raw + strlen(raw), next_title, sizeof next_title);
        if (!next_title[0]) return false;
        next_artist[0] = next_queue[0] = 0;
        if (nl1) {
            const char* line2 = nl1 + 1;
            const char* nl2 = strchr(line2, '\n');
            cleanLine(line2, nl2 ? nl2 : line2 + strlen(line2), next_artist, sizeof next_artist);
            int idx = -1, count = 0;
            if (nl2 && sscanf(nl2 + 1, "%d %d", &idx, &count) == 2 && idx >= 0 && count > 0 && idx < count)
                snprintf(next_queue, sizeof next_queue, "%d / %d", idx + 1, count);
        }
        source = src;
        memcpy(title, next_title, sizeof title);
        memcpy(artist, next_artist, sizeof artist);
        memcpy(queue, next_queue, sizeof queue);
        return true;
    }

    static bool readSmall(const char* path, char* out, unsigned cap) {
        if (!path || !*path || cap < 2) return false;
        const int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return false;
        const ssize_t got = read(fd, out, cap - 1);
        close(fd);
        if (got <= 0) return false;
        out[got] = 0;
        return true;
    }

    void poll(const char* cp_path, const char* aa_path, const char* state_path, uint64_t now_ms) {
        char buf[256], st[16];
        const bool ok = (readSmall(cp_path, buf, sizeof buf) && parseNowPlaying(buf, media_carplay)) ||
                        (readSmall(aa_path, buf, sizeof buf) && parseNowPlaying(buf, media_android));
        if (!ok) {
            clear();
            return;
        }
        playing = !(readSmall(state_path, st, sizeof st) && atoi(st) == 3);
        advanceEq(now_ms);
    }

    static bool sendKey(const char* fifo_path, unsigned code) {
        if (!fifo_path || !*fifo_path) return false;
        const int fd = open(fifo_path, O_WRONLY | O_NONBLOCK);
        if (fd < 0) return false;
        char cmd[32];
        const int len = snprintf(cmd, sizeof cmd, "K %u 1\nK %u 0\n", code, code);
        const bool ok = len > 0 && write(fd, cmd, size_t(len)) == len;
        close(fd);
        return ok;
    }
};
}
#endif

// SPDX-License-Identifier: GPL-3.0-only
// manual theme (Dark Studio / Winter / Summer) and AACP media card visibility saved in the app folder
#ifndef APPS_CAR_PICTURE_CAR_PREFS_HPP
#define APPS_CAR_PICTURE_CAR_PREFS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace car_picture {
enum Theme { theme_dark = 0, theme_winter = 1, theme_summer = 2, theme_count = 3 };

struct Prefs {
    Theme theme;
    bool show_media;

    Prefs() : theme(theme_dark), show_media(true) {}

    static const char* themeName(Theme value) {
        return value == theme_winter ? "winter" : value == theme_summer ? "summer" : "dark";
    }

    static Prefs load(const char* path) {
        Prefs out;
        if (!path || !*path) return out;
        char text[64] = {};
        const int fd = open(path, O_RDONLY);
        if (fd < 0) return out;
        const ssize_t got = read(fd, text, sizeof text - 1);
        close(fd);
        if (got <= 0) return out;
        char name[16] = {};
        int media = 1;
        if (sscanf(text, "%15s %d", name, &media) >= 1) {
            if (!strcmp(name, "winter")) out.theme = theme_winter;
            else if (!strcmp(name, "summer")) out.theme = theme_summer;
            else out.theme = theme_dark;
            out.show_media = media != 0;
        }
        return out;
    }

    bool save(const char* directory, const char* path, const char* temporary) const {
        if (!path || !*path || !temporary || !*temporary) return false;
        char text[32];
        const int length = snprintf(text, sizeof text, "%s %d\n", themeName(theme), show_media ? 1 : 0);
        unlink(temporary);
        const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) return false;
        const bool written = length > 0 && write(fd, text, size_t(length)) == length && fsync(fd) == 0;
        if (close(fd) != 0 || !written || rename(temporary, path) != 0) {
            unlink(temporary);
            return false;
        }
        if (directory && *directory) {
            const int dir_fd = open(directory, O_RDONLY);
            if (dir_fd >= 0) {
                fsync(dir_fd);
                close(dir_fd);
            }
        }
        return true;
    }
};
}
#endif

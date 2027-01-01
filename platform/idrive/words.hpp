// SPDX-License-Identifier: GPL-3.0-only
// the page's words in the language the app was installed in
#ifndef PLATFORM_IDRIVE_WORDS_HPP
#define PLATFORM_IDRIVE_WORDS_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/wide_text.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace page_runtime {
enum { said_size = 256, longest_phrase = 200 };  // the rest is for the numbers
// The file language in the app's folder: the language, then lines of an English phrase, a tab and its translation in
// UTF-8. It is read once, before the page shows anything. Without it, or with a damaged one, the page stays English.
class Words {
public:
    void load(const char* folder) {
        char path[200];
        used_ = 0;
        snprintf(path, sizeof path, "%s/language", folder);
        struct stat file;
        const int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return;
        unsigned size = 0;
        const bool regular = !fstat(fd, &file) && S_ISREG(file.st_mode) && file.st_size < off_t(sizeof text_);
        for (ssize_t part = 1; regular && part > 0 && size < sizeof text_; size += part > 0 ? part : 0)
            part = read(fd, text_ + size, sizeof text_ - size);
        close(fd);
        if (regular && size && size == unsigned(file.st_size) && split(size)) used_ = size;
    }

    // Copies the phrase in the language, or as it is when there is no translation. A phrase with numbers is looked up
    // with # in their places, and they return in the same order.
    bool say(const char* english, char* said, unsigned size) const {
        char key[said_size];
        const char* found = used_ ? find(english) : 0;
        if (!found && used_ && pattern(english, key)) found = find(key);
        const char* number = english;
        unsigned length = 0;
        for (const char* at = found ? found : english; *at && length + 1 < size; ++at) {
            const bool place = found && *at == '#';
            if (!place) said[length++] = *at;
            if (!place) continue;
            while (*number && !digit(*number)) ++number;
            while (digit(*number) && length + 1 < size) said[length++] = *number++;
        }
        said[length] = 0;
        return found != 0;
    }

private:
    static bool digit(char c) { return c >= '0' && c <= '9'; }

    // false without a number, and then there is no other key to look for
    static bool pattern(const char* english, char* key) {
        unsigned length = 0, numbers = 0;
        for (const char* at = english; *at; ++at) {
            const bool number = digit(*at);
            if (number && at != english && digit(at[-1])) continue;
            if (length + 1 >= said_size) return false;
            key[length++] = number ? '#' : *at;
            numbers += number;
        }
        key[length] = 0;
        return numbers != 0;
    }

    static unsigned places(const char* text) {
        unsigned count = 0;
        while (*text) count += *text++ == '#';
        return count;
    }

    // ends every phrase with a zero; false when a line has not exactly two that belong together
    bool split(unsigned size) {
        if (text_[size - 1] != '\n' || memchr(text_, 0, size)) return false;
        unsigned start = 0, tabs = 0, said = 0;
        for (unsigned i = 0; i < size; ++i) {
            const char end = text_[i];
            if (end != '\t' && end != '\n') continue;
            text_[i] = 0;
            if (end == '\t') ++tabs, said = i + 1;
            else if (tabs != (start ? 1u : 0u) || !text_[start]) return false;
            else if (start && (!text_[said] || i - said > longest_phrase || !valid(text_ + said))) return false;
            else if (start && places(text_ + start) != places(text_ + said)) return false;
            else start = i + 1, tabs = 0;
        }
        return true;
    }

    const char* find(const char* key) const {
        const char* at = text_ + strlen(text_) + 1;
        while (at < text_ + used_) {
            const char* const said = at + strlen(at) + 1;
            if (!strcmp(at, key)) return said;
            at = said + strlen(said) + 1;
        }
        return 0;
    }

    char text_[32768];
    unsigned used_;
};

// zero from the start, so it needs no constructor
inline Words& words() {
    static Words all;
    return all;
}

struct Said {
    char text[said_size];
    explicit Said(const char* english) { words().say(english, text, sizeof text); }
};

// text in UTF-8, already in the page's language
inline bool showSaid(bmw::PluginApp& page, unsigned model, const char* utf8) {
    if (ascii(utf8)) return page.updateModel(model, utf8);
    return page.updateModel(model, bmw::BasicString<unsigned short>(Wide<said_size>(utf8).text));
}

template<class Value> bool show(bmw::PluginApp& page, unsigned model, const Value& value) {
    return page.updateModel(model, value);
}

// translates known phrases; valid UTF-8 labels render via UTF-16 while raw Latin-1 stays intact
inline bool show(bmw::PluginApp& page, unsigned model, const char* english) {
    char said[said_size];
    if (words().say(english, said, sizeof said)) return showSaid(page, model, said);
    return valid(english) ? showSaid(page, model, english) : page.updateModel(model, english);
}
}
#endif

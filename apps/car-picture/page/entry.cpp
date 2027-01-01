// SPDX-License-Identifier: GPL-3.0-only
// the Car View plugin: the Sport page with the F10 M-Sport screen and its files
#include "apps/car-picture/home.h"
#include "apps/car-picture/page/screen.hpp"
#include "apps/car-picture/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(CAR_PICTURE_HOME, "libCarPicture.so",
    RAM3_CAR_PICTURE_WANT, RAM3_CAR_PICTURE_DID, RAM3_CAR_PICTURE_LOADED, RAM3_CAR_PICTURE_PAGE_LOG,
    RAM3_CAR_PICTURE_READER_LOG, "car-picture");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "CarPicture", "NBT-Project", sport_page::create<sport_page::CarPicture>, sport_page::destroy};
}

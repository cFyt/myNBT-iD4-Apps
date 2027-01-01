// SPDX-License-Identifier: GPL-3.0-only
// simulated CDS callbacks, payload validation and reader isolation for Car View
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/car-picture/page/screen.hpp"
namespace page_runtime {
static uint64_t simulated_ms = 1000;
static uint64_t testTime() { return simulated_ms; }
}
#define now_ms testTime
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/reports.cpp"
#include "platform/sport-page/tick.cpp"
#include "platform/sport-page/task.cpp"
#include "platform/sport-page/popup.cpp"
#include "platform/sport-page/settings.cpp"
#undef now_ms

TEST_SPORT_FILES("car-picture.so", "test-car-picture");
using namespace sport_page;
using page_runtime::simulated_ms;

static void parseFeeds() {
    CarPicture screen;
    screen.deliver(0, "{\"doors\":{\"driver\":1,\"passenger\":0,\"driverRear\":0,\"passengerRear\":2}}", 500);
    screen.deliver(1, "{\"lid\":1}", 500);
    screen.deliver(2, "{\"trunk\":2}", 500);
    screen.deliver(3, "{\"sunroof\":{\"openPosition\":0,\"tiltPosition\":50,\"status\":0}}", 500);
    screen.deliver(4, "{\"headlights\":1}", 500);
    screen.deliver(5, "{\"lights\":{\"brights\":0,\"parking\":1,\"frontFog\":1,\"rearFog\":0}}", 500);
    screen.deliver(6, "{\"brakeContact\":16}", 500);
    screen.deliver(7, "{\"windowDriverFront\":{\"position\":40,\"status\":1,\"drive\":0}}", 500);
    screen.deliver(8, "{\"windowDriverRear\":{\"position\":90,\"status\":1,\"drive\":0}}", 500);
    screen.deliver(9, "{\"speedActual\":62}", 500);
    screen.deliver(10, "{\"temperatureExterior\":24.5}", 500);
    const car_picture::State& s = screen.state();
    assert(s.doors.driver && !s.doors.passenger && !s.doors.driver_rear && !s.doors.passenger_rear);
    assert(s.hood.on && !s.trunk.on && s.sunroof.position == car_picture::roof_tilted);
    assert(s.low_beam.on && s.lamps.parking && s.lamps.front_fog && !s.lamps.high_beam && s.brake.on);
    assert(s.front_win.position == car_picture::win_half && s.rear_win.position == car_picture::win_open);
    assert(s.speed.kmh == 62 && s.wheelFrame() == 5 && s.exterior.tenths_c == 245);

    screen.deliver(7, "{\"windowDriverFront\":{\"position\":0,\"status\":0,\"drive\":0}}", 600);
    assert(screen.state().front_win.position == car_picture::win_closed);
    screen.deliver(8, "{\"windowDriverRear\":{\"position\":120,\"status\":1}}", 700);
    assert(!screen.state().rear_win.stamp_ms);
    screen.deliver(9, "{\"speedActual\":-5}", 800);
    assert(!screen.state().speed.stamp_ms);
}

static void lifecycle() {
    CarPicture screen;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    bmw::expected = 12;
    library("car-picture");
    Page page(dispatcher, "test", bundle, bundle, screen);
    simulated_ms += 3100;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!screen.readings() && !screen.feed(11) && bmw::subscriptions == 12);
    for (unsigned i = 0; i < 11; ++i) {
        assert(screen.feed(i)->log_text == (i < 9));
        assert(!strcmp(bmw::properties[i].name, screen.feed(i)->property));
    }
    simulated_ms += 2500;
    bmw::dispatch();
    assert(!readers && !bmw::calls && !present(files.want));
    page.close();
}

static void aacpControls() {
    FILE* np = fopen("cp-np", "w");
    assert(np && fputs("Blinding Lights\nThe Weeknd\n4 25\n", np) >= 0 && !fclose(np));
    FILE* st = fopen("aa-st", "w");
    assert(st && fputs("2\n", st) >= 0 && !fclose(st));
    FILE* fifo = fopen("input.fifo", "w");
    assert(fifo && !fclose(fifo));

    CarPicture screen;
    screen.setAacpPaths("cp-np", "aa-np", "aa-st", "input.fifo");
    screen.setPrefsPaths(".", "options", "options.tmp");
    screen.deliver(10, "{\"temperatureExterior\":-2}", 1000);
    screen.expire(1000);
    assert(screen.part(0) && screen.part(1) && screen.part(2));
    assert(!strcmp(screen.text(0), "Blinding Lights") && !strcmp(screen.text(1), "The Weeknd"));
    assert(!strcmp(screen.text(2), "5 / 25") && strstr(screen.text(3), "-2\xC2\xB0" "C"));
    assert(screen.media().playing && screen.media().eqFrame() == 2);

    screen.press(1, 1100);
    char sent[32] = "";
    fifo = fopen("input.fifo", "r");
    assert(fifo && fread(sent, 1, sizeof sent - 1, fifo) > 0 && !fclose(fifo));
    assert(!strcmp(sent, "K 85 1\nK 85 0\n"));

    st = fopen("aa-st", "w");
    assert(st && fputs("3\n", st) >= 0 && !fclose(st));
    screen.expire(1500);
    assert(!screen.media().playing && screen.media().eqFrame() == 1 && screen.media().toggleFrame() == 2);

    // OPTION > Display: choose Winter theme and hide media card, persisted across reload
    screen.press(4, 1600);
    screen.press(6, 1700);
    screen.expire(1700);
    assert(screen.tick(1) && !screen.tick(3) && !screen.part(0) && !screen.text(0)[0]);
    CarPicture reloaded;
    reloaded.setPrefsPaths(".", "options", "options.tmp");
    assert(reloaded.prefs().theme == car_picture::theme_winter && !reloaded.prefs().show_media);
}

int main() {
    char dir[] = "car-picture-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    parseFeeds();
    lifecycle();
    aacpControls();
    puts("Car View feeds, windows, AACP controls and reader isolation passed");
}

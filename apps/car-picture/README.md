<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- live photorealistic BMW F10 M-Sport openings and exterior light display from iDrive CDS -->

# Car View for NBT Classic

Open **Vehicle information → Car View** (in Turkish: **Araba Görünümü**). The page shows a centered photorealistic Alpine White BMW F10 M-Sport on a flat seamless showroom floor with subtle reflection, M accents, and no side text, updating live as doors, windows, hood, trunk, sunroof, headlights, fog lamps, brake lights and wheel motion change. Press the flag to request fresh readings or Back to return.

![Car View showing the photorealistic Alpine White F10 M-Sport with open driver door, tilted sunroof, low beam, fog lamps and rear brake glow](../../docs/images/car-picture.png)

## What the page shows

The base render (`art/f10-msport.png`) sits over a flat transparent-edged showroom floor with subtle mirror reflection, tire contact shadows, a centered 2 px BMW M stripe and a full-screen `F10 M SPORT` corner mark while seventeen dynamic layers update independently with no UI outlines:

| Element | CDS property | Visual layer |
| --- | --- | --- |
| Four doors | `sensors.doors` | Photorealistic open door crops (`driver-front-open.png`, `driver-rear-open.png`, `pass-front-open.png`, `pass-rear-open.png`) |
| Side windows | `controls.windowDriverFront`, `controls.windowDriverRear` | Closed, half lowered (dark upper aperture with glass rim) or fully lowered dark cabin opening |
| Hood | `sensors.lid` | Photorealistic open hood revealing the BMW engine bay (`hood-open.png`) |
| Trunk | `sensors.trunk` | Photorealistic raised trunk lid behind the rear glass (`trunk-open.png`) |
| Sunroof | `controls.sunroof` | Closed, tilted (`sunroof-tilted.png`) or slid open (`sunroof-open.png`) |
| Parking / Angel Eyes | `controls.lights` (`parking`) | Pixel-aligned F10 LCI flat-bottomed twin corona rings and eyebrow LEDs (also lit whenever low or high beam is on) |
| Low beam | `controls.headlights` | Illuminated round outer xenon projector lens inside the outer angel eye ring |
| High beam | `controls.lights` (`brights`) | Illuminated round inner and outer projector lenses inside both angel eye rings |
| Front fog lamps | `controls.lights` (`frontFog`) | Illuminated M-Sport lower bumper round fog lamp lenses and soft front floor light wash |
| Rear brake lights | `driving.brakeContact` | Crimson red taillight bloom behind the rear quarter and red floor reflection behind the rear tire |
| Wheel spin | `driving.speedActual` | Speed-driven four-phase perspective-corrected spinning 351M wheel animation (city and highway blur bands) |
| AACP Now Playing & controls | `/fs/ram3/nbt-cp-nowplaying`, `/fs/ram3/nbt-aa-nowplaying`, `/fs/ram3/nbt-aa-media`, `/fs/ram3/nbt-aa-native/input.fifo` | Rounded full-screen right-side media card showing CarPlay / Android Auto title, artist, queue, playing/paused status, animated/static equalizer and iDrive-selectable Prev / Play-Pause / Next buttons (can be toggled in `OPTION → Display`) |
| Clock, day & exterior temp | Local NBT clock & `sensors.temperatureExterior` | Top-left status bar showing `HH:MM · Day · Temp` (`°C` or `°F` from `OPTION → Settings`) |
| Seasonal themes | `OPTION → Display` (saved to `options`) | Manual choice of **Dark Studio**, **Winter** (ice floor, animated snowfall, cool accent) or **Summer** (warm golden-hour glow, BMW classic amber accent) |

The 680 × 374 car render is centered in full screen (`x = 172`) and shifts smoothly to `x = 5` in split screen so the entire vehicle stays visible in both layouts.

## Data and verification

All eleven signals come directly from iDrive CDS, so the app needs no diagnostic reader (`nbt_sport`) and never touches the MOST diagnostic tunnel. Body, window and lighting readings expire after five seconds without an update, exterior temperature after fifteen seconds, speed after two seconds, and brake contact after 1.5 seconds.

Every feed opts into first-text logging (`log_text = true`), and up to ten rejected payloads per feed are logged to `/fs/ram3/car-picture-page.log`. Use **Download logs** in Apps Manager after the first vehicle test to verify the exact CDS JSON format reported by your head unit firmware.

## Build and check

Use QNX SDP 6.5 for x86, Python 3 with Pillow, Node.js and the two Classic framework libraries in `local/hmi-libs`.

```sh
python -B apps/car-picture/build.py
python -B apps/car-picture/panel/test_panel.py
node apps/car-picture/installer/stage.js
node tools/test/sport_package.js car-picture
npm test
sh tools/test/run_host_tests.sh
```

The plugin uses Etch `235`, menu weight `216`, and installs six files into `/var/opt/hmi/data/rw/Plugins/CarPicture` with the shared startup and first-display guards.

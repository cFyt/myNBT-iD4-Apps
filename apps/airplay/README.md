# AirPlay

Standalone Apple AirPlay screen mirroring and AAC audio receiver inside BMW NBT **Multimedia**.

## Where to find it

Open **Multimedia > AirPlay** with the iDrive controller.

## Controls and settings

- **Start AirPlay / Stop AirPlay**: launches or stops the standalone `nbt_airplay` receiver (and an isolated `nbt_wifi` 5 GHz access point when **TP-Link USB** transport is selected).
- **Settings**:
  - **Network**: `TP-Link USB` (uses a compatible TP-Link Archer T2U/T3U USB Wi-Fi adapter via `lwIP` without touching QNX `io-pkt`) or `Head unit` (standard QNX POSIX network / ENET LAN).
  - **Audio**: `MOST F3` (automatic `input_multich_0` 44.1 kHz stereo), `MOST B8` (interrupting `input_stereo_3`), `Manual` (no automatic MOST switching), or `Off` (video only).
  - **Video**: `720p 30 fps`, `720p 60 fps`, or `540p 30 fps`.
  - **Picture**: `Aspect` (aspect-preserving centered on 1280x480) or `Full width`.
  - **PIN**: `Off` or `On` (4-digit pairing PIN shown directly on the AirPlay screen).
  - **Restore audio**: `On` or `Off` (restores your previous radio/BT source when disconnecting).
  - **Reset defaults**: restores default settings.

## Safety and CarPlay coexistence

- Preserves existing wireless CarPlay / Android Auto files completely; uses its own Etch connector (`236`) and isolated `/fs/ram3/airplay-*` runtime paths.
- Checks `/fs/ram3/nbt-aa-window` before starting so it never fights CarPlay over BMW NBT video layer `1024`.
- Hides video layer `1024` within 20 ms whenever reverse gear or PDC engages.

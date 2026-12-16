# Grand Studio C5

**Developer Preview — v0.1.0**

> Not just a sample library. An instrument.

[繁體中文](README.zh-TW.md)

Grand Studio C5 is a performance-oriented virtual grand piano based on the Salamander Grand Piano V3 recordings of a Yamaha C5 grand piano.

Developed in Taiwan with AI-assisted software engineering and pianist-led voicing.

**Factory Voicing is currently under active development.** Long sessions and compatibility across systems remain under test.

## Play on Windows

[Download Windows x64 Setup.exe · 1.44 GB](https://github.com/qwqowoy/Grand-Studio-C5/releases/download/v0.1.0-icon.1/GrandStudioC5-v0.1.0-Windows-x64-Setup.exe) · [Checksums and release notes](https://github.com/qwqowoy/Grand-Studio-C5/releases/tag/v0.1.0-icon.1) · [User guide](docs/USER_GUIDE.en.md) · [繁體中文手冊](docs/USER_GUIDE.zh-TW.md)

Choose GrandStudioC5-v0.1.0-Windows-x64-Setup.exe. This preview is unsigned. SmartScreen may warn. Verify SHA-256 before running Setup. It includes the shared samples for offline play. Open Audio, choose your stereo output and MIDI input, then Apply. Try ASIO at 44.1 kHz and 128 samples if available.

![Perform](docs/preview.png)

## At the keyboard

- Play 88 keys with 16 velocity layers, 24-bit / 48 kHz stereo samples, key releases and pedal recordings. Resonance controls recorded tails. This is a sample-based instrument.
- Match a controller with a velocity curve. Shape hammer attacks, sustain and dampers, edit individual notes, then set EQ and one of seven spaces with modulated reverb.
- Recall 32 user slots with a click or MIDI Program Change. Map CCs with MIDI Learn. Use Stage mode live. Standalone remembers edits between sessions. VST3 saves each instance in the host. English and Traditional Chinese are available.

## System

Tested on Windows 10 22H2 x64, i7-9700, 24 GB RAM, IXO22 and REAPER. Estimated starting point of 8 GB RAM, about 2.5 GiB per instance and 3 GB free system disk space in addition to the download. Use stereo ASIO or WASAPI output. MIDI keyboard optional. Heavy polyphony can cause processing spikes. No clean Windows VM validation yet.

## 介面 / Screens

| Voicing | User |
|---|---|
| ![Voice](docs/page0.png) | ![Slots](docs/p3-3zh.png) |
| ![Velocity](docs/page7.png) | ![Reverb](docs/page8.png) |
| ![Keys](docs/page6.png) | ![Audio](docs/audio.png) |

## 暫定方向 / Tentative roadmap

v0.1.0 Developer Preview → v0.2.0 Factory Voicing Update → v0.3.0 Public Beta → v0.9.0 Release Candidate → v1.0.0 Stable Release

## 授權與建置 / Licensing and build

[Build](CONTRIBUTING.md) · [Code AGPL-3.0-only](LICENSE) · [Third parties](THIRD_PARTY_NOTICES.md) · [Credits](CREDITS.md)

[Salamander Grand Piano V3](SAMPLE_LICENSE.md) © Alexander Holm, CC BY 3.0. Yamaha 僅指錄音樂器，無官方合作。Yamaha identifies the recorded instrument only. No affiliation or endorsement.

**Designed for Musicians. Designed in Taiwan.**

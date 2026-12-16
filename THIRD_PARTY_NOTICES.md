# Grand Studio C5 · Developer Preview

Original program code is AGPL-3.0-only. See LICENSE. Piano recordings and mapping are separate CC BY 3.0 works. See SAMPLE_LICENSE.md. The runtime uses the Windows system fonts, including Microsoft JhengHei UI when available. No font files are packaged.

# Third party inventory
JUCE framework 8.0.8, https://github.com/juce-framework/JUCE/tree/8.0.8
Zip SHA256 69CBE15FC43C258CFE5E1C7475D5F476DEC7565B22793B03E241BD4D5BA61C46
See JUCE-8.0.8/LICENSE.md and modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt. Keep all upstream notices. See the Windows scope below. Windows system fonts used at runtime only. Grand.png is an original AI-generated transparent piano illustration in a photorealistic 3D rendering style. No official product photography or logos were incorporated.
sfizz evaluated only, no code linked. https://github.com/sfztools/sfizz/blob/develop/LICENSE BSD 2-Clause, not MIT. Dependency closure not cleared. Using a dedicated reader for one SFZ dialect.

Bundled licence texts copied into notices/ for JUCE, FLAC and Ogg Vorbis (BSD), HarfBuzz (Old MIT), SheenBidi (Apache), libpng and zlib, Independent JPEG Group and the VST3 SDK. This software is based in part on the work of the Independent JPEG Group. JUCE.md lists further dependencies by module, including frameworks for platforms and formats not targeted here. Windows, Microsoft JhengHei UI, MSVC and CMake are not redistributed. No Yamaha logo or photography.
P1.1 Standalone only. Steinberg ASIO SDK interfaces © 2025 Steinberg Media Technologies GmbH, see notices/ASIO.txt and asio-headers.sha256. Source path in JUCE 8.0.14 is modules/juce_audio_devices/native/asio/.
## P2 · Signalsmith DSP

Copyright (c) 2021 Geraint Luff / Signalsmith Audio Ltd. MIT. Source https://github.com/Signalsmith-Audio/dsp/tree/main . Unmodified common.h and mix.h are in third_party/signalsmith. The full MIT notice is in third_party/signalsmith/LICENSE.txt and must accompany distributions. The FDN uses the orthogonal Hadamard matrix from mix.h. No third-party impulse responses or other instrument libraries included.

## Windows release scope

JUCE modules are used under GNU AGPL version 3. The JUCE 8.0.8 bundled VST 3.7.12 SDK (2024) and the ASIO interface headers from JUCE 8.0.14 (2025) are used under their GNU GPL version 3 options. See notices/VST3_SDK.txt, ASIO.txt and GPL-3.txt. The respective licenses continue to apply to the parts under their terms, with combination under section 13 of both licenses. No ASIO driver is distributed. ASIO and VST are trademarks of Steinberg Media Technologies GmbH.

Build inputs are pinned by JUCE release, asio-headers.sha256 and vendored Signalsmith headers. JUCE's bundled codec, graphics and typography revisions are those in the 8.0.8 source archive. The SDKs for AU, AAX and Android are not used. No external SFZ player. Microsoft Visual C++ 14.44 x64 static runtime is linked by MSVC. Windows system libraries are supplied by Windows. No SDK installer or compiler is part of Setup.

Installer built with Inno Setup 6.4.3 by Jordan Russell and Martijn Laan (notices/Inno.txt). Traditional Chinese messages from the upstream unofficial translation by Enfeng Tsao, based on Samuel Lee's translation, revision is-6_4_3. The Inno Setup license covers the distributed installer components subject to their own notices. GitHub CLI and Python are development tools only.

The 256 × 256 Windows icon in assets/Grand.ico is owner-supplied, licensed under AGPL-3.0-only with this preview. See CREDITS.md. Test tools Pedalboard 0.9.26, NumPy 2.5.5 and REAPER are separate local hosts or validation tools, not linked or shipped with the instrument.

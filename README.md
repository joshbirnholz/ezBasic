<!-- unleashedapi -->
<p align="center">
  <a href="https://unleashedapi.com/?utm_source=github&utm_medium=readme&utm_campaign=stonedmodder&utm_content=ezBasic">
    <img src="https://raw.githubusercontent.com/StonedModder/unleashedapi/main/assets/banner.png" alt="UnleashedAPI — uncensored OpenAI-compatible AI API. Free to start." width="100%">
  </a><br>
  <a href="https://unleashedapi.com/?utm_source=github&utm_medium=readme&utm_campaign=stonedmodder&utm_content=ezBasic"><strong>UnleashedAPI</strong></a> — uncensored OpenAI-compatible models. Free to start, no prompt logging.
</p>

# ezBasic

A Plutonium-based Nintendo Switch homebrew app that exposes the console as a USB HID keyboard and types a SmileBASIC bootstrap into a connected USB host. The bootstrap is read from `bootstrap.bas` on the SD card, in the same folder as the NRO. No bootstrap is bundled in the app.

## Features

- Loads `bootstrap.bas` from the folder containing the NRO. If it is missing, unreadable, empty, or contains characters that cannot be typed, ezBasic shows an error and types nothing.
- Strips leading BASIC comment and blank lines before typing.
- Types letters with standard keyboard shift (uppercase uses Shift). The target must not have Caps Lock enabled.
- Preflights the payload against the supported keyboard mapping before sending any keystrokes.
- Waits for USB host configuration and HID report-descriptor acknowledgement before enabling typing.
- Shows typing progress and completion; **B** cancels and **+** exits.

## Install and use

1. Download `ezBasic.nro` from the [latest release](https://github.com/joshbirnholz/ezBasic/releases/latest).
2. Copy it to `/switch/ezBasic/ezBasic.nro` on the Switch SD card.
3. Put your bootstrap next to it, as `/switch/ezBasic/bootstrap.bas`. The file is read once at launch, so relaunch ezBasic after changing it.
4. Connect the Switch to the target device with a USB data cable. The Switch acts as the USB device; the connected target must be the USB host.
5. Launch ezBasic from the Homebrew Menu. Close other apps that use `usb:ds` (for example, USB/MTP file-transfer apps) if the keyboard does not become ready.
6. Focus the appropriate text-entry field on the target. Wait for **USB ready**, then press **A** to type.

Test a short input and confirm the target's keyboard layout before using a full bootstrap. ezBasic does not verify that the target accepted the text.

## Build

Build with devkitPro, devkitA64, libnx, Plutonium's Switch dependencies, and `make` installed. From the project root in the devkitPro shell:

```sh
export DEVKITPRO=/opt/devkitpro
make -C Plutonium/Plutonium
make -j4
```

The output is `ezBasic.nro`. The NACP metadata uses title `ezBasic`, author `StonedModder`, version `1.1.1`.

### Host tests

```sh
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  tests/asset_smoke.cpp source/BootstrapFile.cpp source/Utils.cpp source/HidEncode.cpp \
  -o build/asset_smoke
./build/asset_smoke examples/bootstrap.bas

g++ -std=c++17 -Wall -Wextra -Werror -Itests/mock -Iinclude \
  tests/typing_engine_usb.cpp source/TypingEngine.cpp source/HidEncode.cpp \
  -o build/typing_engine_usb
./build/typing_engine_usb
```

The USB simulator covers descriptor/status acknowledgement, reset recovery, DMA alignment, speed-specific descriptors, and HID report completion. It mocks `usb:ds`; it is not a substitute for testing on a Switch and a connected USB host.

### Sample bootstrap

`examples/bootstrap.bas`, based on the `kurumuz/ns2jb` fork, is the payload earlier versions embedded. It is used by the host tests and is not included in the NRO.

## Credits and licensing

See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for upstream credits, included dependency notices, and the licensing status of the sample bootstrap. The original ezBasic source has no separate license grant in this repository; third-party licenses do not apply to the original ezBasic code.

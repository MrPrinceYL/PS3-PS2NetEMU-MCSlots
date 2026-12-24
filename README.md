# PS3 PS2NetEMU MC Slots: swap PS2 memory cards during the game

[![License: GPL v2](https://img.shields.io/badge/License-GPL_v2-blue.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.en.html)
[![Platform](https://img.shields.io/badge/Platform-PS3_CFW_(Cobra)-orange.svg)]()
[![Firmware](https://img.shields.io/badge/Firmware-4.84_CEX-informational.svg)]()
[![Status](https://img.shields.io/badge/Status-Working_on_hardware-brightgreen.svg)]()
[![Release](https://img.shields.io/github/v/release/MrPrinceYL/PS3-PS2NetEMU-MCSlots)](https://github.com/MrPrinceYL/PS3-PS2NetEMU-MCSlots/releases/latest)

Adds **Assign Slots** to the PS menu of PS2 games in the PS3's PS2 emulator
(`ps2_netemu`): pick slot 1 or 2, then one of your internal PS2 memory cards
or *Remove*, without leaving the game. As the PS1 emulator does.

The emulator already contains the menu texts and the card swap, but no menu
entry uses them. This project adds the entry. Works with any controller.

> [!CAUTION]
> Written for and tested on **one** setup: CECH-2004B, **4.84 Rebug REX (CEX),
> Cobra 8.1**, webMAN MOD. On any other emulator the installer stops and
> changes nothing. Use at your own risk.

---

## What works

| Feature | Status |
|---|---|
| "Assign Slots" in the PS menu of every PS2 game (internal memory cards) | Yes |
| Slot 1 / slot 2: shows the card in it | Yes ("Slot 1: NAME") |
| Choose any card of `/dev_hdd0/savedata/vmc/*.VM2`, or *Remove* | Yes, up to 16 cards |
| The card in one slot is never put into the other | Yes (two copies would overwrite each other's saves) |
| A card being written | The swap waits: press again a second later |
| Swap kept after the game | No: it lasts until the game ends, the XMB keeps its own assignment |
| PS2 Classics (`.VME` cards) | No entry (their cards are not internal ones) |
| Together with PS3-Dualsense and PS3-Headset-Output | Yes, in any order of installation; each one can be updated or removed on its own |

---

## Installation

You need:

- A PS3 with **4.84 Rebug REX** (CEX), **Cobra** and **webMAN MOD**
  installed. webMAN MOD runs an FTP server, which is used to copy the files.
- A Windows PC in the same network as the PS3, with internet access.
- The download: `mcslots_v<version>.zip` from the
  [Releases](https://github.com/MrPrinceYL/PS3-PS2NetEMU-MCSlots/releases)
  page, unpacked.

### Step 1: find the PS3's IP address

On the PS3: **Settings > Network Settings > Settings and Connection Status
List**. Note the **IP Address**, for example `192.168.178.121`.

### Step 2: connect to the PS3 from the PC

Leave the PS3 on, in the XMB. On the PC, open File Explorer, click into the
address bar, type `ftp://` followed by the IP address (for example
`ftp://192.168.178.121`) and press Enter. (Any FTP program such as FileZilla
works too; no user name or password.)

### Step 3: copy the plugin

The emulator cannot list a folder, so a small plugin writes the names of your
memory cards into `/dev_hdd0/tmp/mcslots.bin` while you are in the XMB.

Copy `ps3_ready/plugins/mcslots.sprx` from the download into
`dev_hdd0/plugins/` on the PS3. If there is no `plugins` folder, create it.

### Step 4: load the plugin at boot

1. Copy `dev_hdd0/boot_plugins.txt` from the PS3 to your desktop. Keep a
   second copy as a backup.
2. Open it with Notepad and add this line (other plugins stay in the file):
   ```text
   /dev_hdd0/plugins/mcslots.sprx
   ```
3. Save it and copy it back to `dev_hdd0`, replacing the old one.

If the PS3 has no `boot_plugins.txt` at all, create one with just that line.

### Step 5: patch the PS2 emulator

1. Install [Python 3](https://www.python.org/downloads/) on the PC (free).
   In the first installer window, tick **"Add python.exe to PATH"**.
2. PS3 on, in the XMB.
3. In the download, open `ps2_netemu` and double-click
   `install_mc_netemu.bat`. If Windows shows "Windows protected your PC",
   click **More info > Run anyway**.
4. Enter the PS3's IP address and wait for `done: emulator patched and
   verified on the PS3`.
5. Restart the PS3 (for the plugin), start a PS2 game, press the PS button.

**Together with the other PS2 emulator patches:** the three PS2 emulator
patches, [PS3-Dualsense](https://github.com/MrPrinceYL/PS3-Dualsense)
(DualSense), [PS3-PS2NetEMU-MCSlots](https://github.com/MrPrinceYL/PS3-PS2NetEMU-MCSlots)
("Assign Slots") and [PS3-Headset-Output](https://github.com/MrPrinceYL/PS3-Headset-Output)
(headset), work in any combination and in any order. Each installer keeps
the other patches, and each patch can be updated or removed on its own. The
PS menu always shows "Headset Volume", "Assign Slots", "Controller Settings".
This needs PS3-Dualsense v3.1.10 or newer (v3.2.0 recommended),
PS3-PS2NetEMU-MCSlots v1.1.0 and PS3-Headset-Output v1.1.0 or newer. With
older versions:

| Installed | What to do |
|---|---|
| PS3-Dualsense v3.1.10 | works together with the others; update to v3.2.0, which fixes the player number of a controller connected during a PS2 game |
| PS3-Dualsense v3.1.9 | its installer removes the other two patches: update it, or run their installers again after it |
| PS3-Dualsense v3.1.8 or older | contains its own "Assign Slots": the other installers refuse, update PS3-Dualsense first |
| PS3-PS2NetEMU-MCSlots or PS3-Headset-Output v1.0.0 | keeps working; just update it |

`remove_mc_netemu.bat` takes exactly this patch out again. Details:
[`ps2_netemu/README.txt`](ps2_netemu/README.txt).

> [!NOTE]
> scetool and the PS3 keys may not be redistributed, so they are not in the
> download. The installer fetches them once from aldostools' public
> repositories ([webMAN-MOD](https://github.com/aldostools/webMAN-MOD):
> `scetool.exe`, `zlib1.dll`; [Mamba](https://github.com/aldostools/Mamba):
> key files) and checks each file against a fixed hash. Sony's emulator itself
> is never downloaded or shipped: the one on your PS3 is patched.

### Removing

`ps2_netemu/remove_mc_netemu.bat` takes exactly this patch out of the
emulator again; delete the plugin line from `boot_plugins.txt`.

### If the PS3 no longer starts (recovery)

1. Format a USB stick as FAT32 and put an empty text file named
   `boot_plugins.txt` on it.
2. Plug it into the USB port closest to the right edge of the PS3 and switch
   the PS3 on: it starts without plugins.
3. Connect over FTP (step 2) and remove the line from `boot_plugins.txt`.

---

## How it works

PS2 games run in their own environment without the XMB, so the plugin only
prepares the card list (`/dev_hdd0/tmp/mcslots.bin`, 16 names, written when
it changes). The patch puts a small piece of code into an unused area of the
emulator and hooks the main page of its PS menu (enter, confirm, back) and
the call that draws an entry's text. It adds the entry before "Controller
Settings", shows the slots and the cards through the menu's own list, and
swaps with the emulator's own function (`FUN_12ABC4`: it saves both cards,
ejects, loads `/savedata/vmc/<name>.VM2`). Everything else goes on to what
was there before, so other patches of the same menu keep working. Code:
[`ps2_netemu/src/mcne.c`](ps2_netemu/src/mcne.c).

---

## Building

- Plugin: Sony Cell SDK (not included, proprietary), then PSL1GHT's
  `make_sprx` to sign it:
  ```
  $env:CELL_SDK = 'C:\path\to\cell'
  powershell -ExecutionPolicy Bypass -File build.ps1 -MakeSprx wsl
  ```
- PS2 part: PSL1GHT `ppu-gcc`, `make` in `ps2_netemu/src/` builds
  `ps2_netemu/mcne.bin` (the build refuses code that uses the TOC);
  `ps2_netemu/mc_netemu_patch.py` patches it into a decrypted emulator.

---

## Credits

- [aldostools](https://github.com/aldostools): webMAN MOD; Cobra and PS3 homebrew documentation.

## License

GPL-2.0, see [LICENSE](LICENSE).

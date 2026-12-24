Assign Slots in PS2 games - installer for the PS2 emulator (ps2_netemu)
=======================================================================

PS2 games run in the PS3's own PS2 emulator. This installer patches the
emulator on your PS3 so the PS menu of a PS2 game gets "Assign Slots":
pick slot 1 or 2, then one of your internal PS2 memory cards
(/dev_hdd0/savedata/vmc/*.VM2) or Remove. The swap lasts until the game
ends; the XMB keeps its own assignment.

The card names come from the mcslots plugin (main README, steps 3 and 4):
without it the list says there are no internal memory cards.

The installer takes the emulator from your PS3, patches it, signs it again,
checks the result, keeps the previous file on the PS3
(/dev_hdd0/plugins/ps2_netemu_before_mcslots.self) and puts the new one
back. Nothing else on the PS3 is changed. Supported: 4.84 Rebug REX (CEX)
with Cobra. On any other firmware it stops without changing anything.


REQUIREMENTS
------------
- webMAN MOD on the PS3 (its FTP server is on by default).
- A Windows PC in the same network as the PS3, with internet access.
- Python 3 (free): https://www.python.org/downloads/
  When installing, tick "Add python.exe to PATH".

Not included, downloaded automatically on the first run: scetool and the
PS3 keys, needed to sign the emulator but not redistributable. They come
from aldostools' public repositories (webMAN-MOD: scetool.exe, zlib1.dll;
Mamba: the key files), each checked against a fixed hash. Sony's emulator
itself is never downloaded or shipped: the one on your PS3 is patched.


INSTALL
-------
1. PS3 on, in the XMB.
2. Double-click install_mc_netemu.bat. If Windows shows "Windows protected
   your PC", click More info > Run anyway.
3. Enter the PS3's IP address and press Enter.
4. Wait for "done: emulator patched and verified on the PS3".
5. Start a PS2 game, press the PS button: "Assign Slots".


TOGETHER WITH OTHER PS2 EMULATOR PATCHES
----------------------------------------
Order: PS3-Dualsense first (its installer starts from its own copy of the
original emulator and so removes the other patches), then this one, then
PS3-Headset-Output. Each one adds itself on top of what is there and passes
on everything that is not its own.

To update this patch while the headset patch is installed: remove the
headset patch (its remove_hs_netemu.bat), run install_mc_netemu.bat, then
install_hs_netemu.bat again. The installer says so if needed and changes
nothing.


REMOVE
------
Double-click remove_mc_netemu.bat: takes exactly this patch out again, the
rest of the emulator (also other patches) stays as it is.


COMMAND LINE
------------
  python make_mc_netemu.py --ps3 <IP>            install / update
  python make_mc_netemu.py --ps3 <IP> --remove   remove
  python make_mc_netemu.py --in ps2_netemu.self --out ps2_netemu_mc.self
                                                 offline, from a copy
  --scetool <path>   your own scetool (keys in data/ next to it)

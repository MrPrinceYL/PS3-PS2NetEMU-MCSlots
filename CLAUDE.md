# CLAUDE.md

PS3-PS2NetEMU-MCSlots: "Assign Slots" in the PS menu of PS2 games (swap the
internal PS2 memory card in slot 1 or 2) for the PS3's PS2 emulator
`ps2_netemu` (4.84 CEX), plus a small VSH plugin that writes the card list.
Independent of PS3-Dualsense (controllers, `E:\PS3-Dualsense`) and
PS3-Headset-Output (`E:\PS3-Headset-Output`); all three patch the same
emulator side by side.

## Read first

**`PITFALLS.md` before every change.** Rules, regression checklist, the map
of what each project uses in the emulator, past findings.

## Working style

- Reply to the user in German, short. Code, commits and docs in English.
- No guessing and no trial and error: analyse, measure, prove, then change.
  The user wants results, not long or unnecessary tests.
- Test every change on the console before pushing. Push only to `origin`
  (`MrPrinceYL/PS3-PS2NetEMU-MCSlots`). No release until the user says so.
- Never commit the Sony SDK, `re/`, decrypted or patched emulator files,
  scetool keys or `*.7z`.
- Do not run the SDK's executables yourself: the user runs the plugin build.
  Signing with PSL1GHT's `make_sprx`, the WSL `make` of the PS2 part and
  deploying are fine.
- Test or debug code never goes into a commit.

## Console

- CECH-2004B, 4.84 Rebug REX (CEX kernel), Cobra 8.1, webMAN MOD 1.47.35.
- LAN `192.168.178.121`, FTP and webMAN HTTP.
- Plugin `/dev_hdd0/plugins/mcslots.sprx`, listed in
  `/dev_hdd0/boot_plugins.txt` before ds45pad (keep ds45pad last; edit only
  our line; back the file up first).
- Card list `/dev_hdd0/tmp/mcslots.bin` (16 x 64 bytes).
- Emulator `/dev_blind/ps2emu/ps2_netemu.self` (webMAN `/dev_blind?1`).
  Backup before the last run of our installer:
  `/dev_hdd0/plugins/ps2_netemu_before_mcslots.self`.
- The three PS2 emulator patches (PS3-Dualsense, PS3-PS2NetEMU-MCSlots,
  PS3-Headset-Output) share `ps2_netemu/netemu_chain.py`, byte-identical in
  all three repos: install, update and remove in any order. Change it only
  in all three together and keep every project working with the others'
  released versions (version table and rules: PITFALLS, "Shared PS2 emulator
  chain", the same section in all three; update it in all three).
- Deploy: back up, upload, read back, compare byte for byte; retries and a
  timeout per command (FTP is flaky).
- Recovery: FAT32 USB stick with an empty `boot_plugins.txt`, boot, fix over FTP.

## Build

```
# plugin, user runs (from the Claude prompt with "!"):
CELL_SDK='E:\PS3-Dualsense\sdk\cell\cell' powershell -NoProfile -ExecutionPolicy Bypass -File 'E:\PS3-PS2NetEMU-MCSlots\build.ps1'
# sign (WSL, PSL1GHT):
wsl.exe -d Ubuntu -u root -- bash -lc "cd /mnt/e/PS3-PS2NetEMU-MCSlots/obj && /usr/local/ps3dev/bin/make_sprx mcslots.prx mcslots.sprx --pad"
# PS2 part (WSL, run it yourself):
wsl.exe -d Ubuntu -u root -- bash -lc "export PS3DEV=/usr/local/ps3dev; cd /mnt/e/PS3-PS2NetEMU-MCSlots/ps2_netemu/src && make"
# install (scetool with keys: E:/PS3-Dualsense/ps2_netemu/scetool/scetool.exe):
python -I ps2_netemu/make_mc_netemu.py --ps3 192.168.178.121 --scetool <scetool>
```

Decrypted original emulator for offline tests:
`E:\PS3-Dualsense\re\netemu\ps2_netemu.elf` (SELF:
`re\netemu\backup\ps2_netemu_ORIGINAL.self`), never commit them.

## How it works (details in ps2_netemu/src/mcne.c)

- `mcne.bin` linked at `0x2E0000` (zero tail of the text segment). Entry
  table at `+0`: magic `MCNE`, text thunk, `text_next`, 0, our 3 OPDs,
  `+0x38` the 3 previous OPDs (filled by the patcher).
- Hooks (chained): main menu page vtable `0x949A78` +0x10 enter, +0x30
  confirm, +0x38 back; item text `bl` at `0x270CE4`. Our ids `0x40..0x5F`.
- Emulator functions used: `FUN_12ABC4` swap (OPD `0x724028`), menu
  cursor/text/string/malloc, ufs open/read/close; cards at
  `*(TOC-0x7020)`, 2 x `0x840140`, path `+0x840000`, flags `+0x84013C`.
- State: `struct vmc` from the menu's malloc, its address at `0x31753F0`.

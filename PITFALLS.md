# PITFALLS

Read completely before every change or console action. Every rule here comes
from this project's history or from the projects it shares the PS2 emulator
with (PS3-Dualsense, PS3-Headset-Output). Add every new pitfall.

## 1. Rules

- No guessing, no trial and error: analyse, measure, prove, then change.
  Before a change: proven cause, a list of everything it affects (section 3),
  the checklist (section 2), a full revert if the test fails.
- Test on the console before pushing. No release until the user says so.
- Never commit decrypted or patched Sony binaries (`ps2_netemu.elf/.self`),
  scetool keys, the Sony SDK, `re/`, `*.7z`.
- Text of the emulator is read only at run time: never write into it from
  `mcne.c`. Everything the patcher writes into the blob is a constant.
- `r2` is the emulator's TOC (0x751280) in every entry: no `.rodata`,
  `.data`, `.toc` of our own (the Makefile check refuses it; 64-bit constants
  as in `vmc_read` are built in registers).
- FTP/webMAN are flaky: retries, a timeout per command, back up before
  replacing, read back and compare byte for byte.

## 2. Regression checklist (console)

1. XMB: `/dev_hdd0/tmp/mcslots.bin` exists, 1024 bytes, the names of
   `/dev_hdd0/savedata/vmc/*.VM2` without `.VM2`, sorted.
2. PS2 game, PS button: "Assign Slots" before "Controller Settings".
3. Slot 1 / slot 2 show the inserted card ("Slot 1: NAME").
4. A card: swap works, the menu goes back to the slots; the card in the
   other slot is refused (nothing happens).
5. Remove: the slot is empty.
6. Circle: one level up; from the main list the menu closes.
7. With PS3-Headset-Output: "Headset Volume" above "Assign Slots", both work.
8. With PS3-Dualsense: DualSense in the PS2 game (BT, PS button, battery,
   rumble) unchanged.
9. Install and `--remove` offline give back the previous ELF byte for byte
   (original, DualSense-patched, with and without the headset patch above).

## 3. Shared state in the PS2 emulator (4.84 CEX ps2_netemu)

| What | Who |
|---|---|
| Text `0x4800..0x7E00` (cave, nex) | PS3-Dualsense |
| Zero tail of the text segment `0x2900AC..0x2FF940` (nothing refers to it) | `0x2E0000..0x2F0000` this project (`mcne.bin`), `0x2F0000..0x2FF940` PS3-Headset-Output; below `0x2E0000` free |
| `.bss` `0x3174478..` Cobra's payload_vars (code reaches +0x828) | Cobra |
| `0x31753F0` (u64) | this project: address of `struct vmc` (menu malloc) |
| `0x31753F8` (u64) | PS3-Headset-Output |
| `0x3175400..0x3175478` | PS3-Dualsense nex state |
| Main menu page vtable `0x949A78` +0x10 enter, +0x30 confirm, +0x38 back | chained: each patch saves the previous OPD in its blob (`+0x38`) |
| Item text call `bl` at `0x270CE4` (r0 = id << 2) | chained: each thunk takes its ids, `text_next` branches on |
| Menu item ids | `0x40..0x5F` this project, `0x60..0x6B` PS3-Headset-Output; the emulator's are below `0x40` |
| `0x5ED58` bl FUN_85684 (USB driver registration) | PS3-Headset-Output |
| `/dev_hdd0/tmp/mcslots.bin` | plugin writes (XMB), `mcne.c vmc_read` reads (slot chosen) |

## 4. Known behaviour and past findings

- The emulator has no directory listing: the plugin must write the list in
  the XMB. Until v3.1.8 this lived in PS3-Dualsense (`ds5vmc.bin`, patch M of
  its `netemu_patch.py`, `nex.c` `.vtext`); moved here on 2026-12-24 without
  functional change.
- `FUN_12ABC4` refuses (-1) while a card is being written or was written in
  the last second: nothing changes, press again. Never put one card in both
  slots (two RAM copies, each flush overwrites the other's saves).
- A swap in the emulator is not copied to the XMB (user decision,
  2026-12-23). Tried and reverted in PS3-Dualsense: passing it through
  basic_plugins' game_plugin entry (`FindPlugin("game_plugin")` fails in the
  idle XMB).
- PS2 Classics (`.VME`, `NE_MCCFG_PP +0x2660`): no entry.
- Chain order: the patch installed last is on top. Removing a patch that is
  not on top is refused (its saved "previous" values would be stale); the
  user removes the one above first. PS3-Dualsense's installer always starts
  from the original emulator and wipes both other patches.
- Entry order in the menu follows the chain: the top patch inserts first,
  each inserts before "Controller Settings". With the headset patch on top:
  "Headset Volume", "Assign Slots", "Controller Settings" (as on the user's
  console since 2026-12-24).

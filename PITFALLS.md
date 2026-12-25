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
9. Offline: the chain test of "Shared PS2 emulator chain" below.

## 3. Shared state in the PS2 emulator (4.84 CEX ps2_netemu)

| What | Who |
|---|---|
| Text `0x4820..0x7E00` (cave, nex) | PS3-Dualsense |
| Zero tail of the text segment `0x2900AC..0x2FF940` (nothing refers to it) | `0x2D0000..0x2E0000` PS3-Dualsense (nex, from v3.2.0), `0x2E0000..0x2F0000` this project (`mcne.bin`), `0x2F0000..0x2FF940` PS3-Headset-Output; below `0x2D0000` free |
| Pad type struct (TOC `-0x5B80` → copy at `0x4820`) and its five fixed-offset reads `0xBC7C8`, `0xBCDF8`, `0xBCFB4`, `0xBD400` (LED +0xB4 → +0xE4), `0xBD0E4` (port order +0xD0 → +0x100) | PS3-Dualsense |
| `.bss` `0x3174478..` Cobra's payload_vars (code reaches +0x828) | Cobra |
| `0x31753F0` (u64) | this project: address of `struct vmc` (menu malloc) |
| `0x31753F8` (u64) | PS3-Headset-Output |
| `0x3175400..0x3175478` | PS3-Dualsense nex state |
| Main menu page vtable `0x949A78` +0x10 enter, +0x30 confirm, +0x38 back | chained: each patch saves the previous OPD in its blob (`+0x38`) |
| Item text call `bl` at `0x270CE4` (r0 = id << 2) | chained: each thunk takes its ids, `text_next` branches on |
| Menu item ids | `0x40..0x5F` this project, `0x60..0x6B` PS3-Headset-Output; the emulator's are below `0x40` |
| `0x5ED58` bl FUN_85684 (USB driver registration) | PS3-Headset-Output |
| `/dev_hdd0/tmp/mcslots.bin` | plugin writes (XMB), `mcne.c vmc_read` reads (slot chosen) |

## Shared PS2 emulator chain (netemu_chain.py)

Three projects patch the same PS2 emulator: PS3-Dualsense (controllers),
PS3-PS2NetEMU-MCSlots ("Assign Slots"), PS3-Headset-Output (headset). Since
PS3-Dualsense v3.1.10, MC Slots v1.1.0 and Headset v1.1.0 they can be
installed, updated and removed in any order. This section is the same in
all three projects' PITFALLS.md: change it in all three together.

- Firmwares: Sony's emulator is the same from 4.84 to 4.93 CEX. Rebug 4.84 REX
  ships it with a text segment longer by 0x70000 (the zero tail). Every other
  Cobra firmware keeps Sony's size: `Elf()` extends it the same way
  (`extend_text`), so the links and the released versions see one layout. The
  signature takes key, version and flags from the emulator on the PS3
  (scetool `--template`; keys up to 4.93). Cobra's own code differs: in
  Evilnat 4.93 it ends at `0x4807` and it also changes `0x1EEEF0..0x1EF178`
  and `0x26E300`. An emulator without Cobra is refused (.bss too small).
- `ps2_netemu/netemu_chain.py` is byte-identical in all three repos
  (`CHAIN_VERSION`). Change it only in all three at once and release all
  three. Each project is also updated on its own, so a new version must keep
  working with the others' released versions: never change header layout 1
  (magic, +0x08 text thunk, +0x10 text "b", +0x18 driver thunk, +0x20 own
  OPDs, +0x38 next OPDs), the link spaces, the hooked sites or the id ranges.
  A real change needs a new layout number that older code refuses cleanly
  (it then says "a patch this does not know").
- Owners. Zero tail of the text segment `0x2900AC..0x2FF940` (nothing refers
  to it; PS3-Dualsense uses `0x2D0000..0x2E0000` since v3.2.0):

  | Project | Space | .bss pointer | Menu ids | Other hooks |
  |---|---|---|---|---|
  | PS3-PS2NetEMU-MCSlots | `0x2E0000..0x2F0000` | `0x31753F0` | `0x40..0x5F` | none |
  | PS3-Headset-Output | `0x2F0000..0x2FF940` | `0x31753F8` | `0x60..0x6B` | `0x5ED58` (driver) |
  | PS3-Dualsense | `0x2D0000..0x2E0000` (nex, from v3.2.0; not a link) | `0x3175400..0x3175478` (nex) | none | its own sites, never the ones above |

  A new link takes a free 64 KiB in `0x2A0000..0x2D0000`, a free .bss word,
  a free id range from `0x40` up, its own magic `XXNE` and an entry in
  `NAMES`. Shared hooks: menu vtable `0x949A78` +0x10/+0x30/+0x38 and the
  item text call `0x270CE4`.
- Chain: the hooks point to the top link, each link's +0x38 OPDs and its
  text "b" to the next one, the last to the emulator. A new or updated link
  goes on top. Removing or updating a link in the middle rewrites the link
  above it (its +0x38 OPDs and text "b"): allowed, because the installers
  change the file before it is signed. Nothing is written at run time.
- Menu order does not depend on the chain: each link inserts its entry
  directly before "Controller Settings" (`ID_CTRL_SETTINGS` 6), after any
  patch entry (id from `0x40`) with a higher id. So: "Headset Volume",
  "Assign Slots", "Controller Settings". The v1.0.0 links insert right
  before "Controller Settings" (order = chain order, top first).
- PS3-Dualsense's installer builds from its backup of the original emulator
  and then takes the links over from the emulator on the PS3
  (`transplant`: their spaces and the hook words, after checking the whole
  chain); its `--restore` takes out only its own patch. A chain it cannot
  check (PS3-Dualsense v3.1.8's own "Assign Slots", OPDs at `0x290Cxx`) is
  dropped with a note. The other installers refuse that emulator.
- Versions on a PS3 that do not match:

  | Installed | Behaviour |
  |---|---|
  | PS3-Dualsense v3.1.9 | its installer builds from the original and drops MC Slots and Headset: install them again afterwards, or update it |
  | PS3-Dualsense v3.1.8 or older | has its own "Assign Slots" (patch M): the MC Slots and Headset installers refuse until it is updated |
  | MC Slots or Headset v1.0.0 | same header: the new installers keep, update and remove them at any position. Their own old installers only work while they are on top (installed last), and the menu order is the chain order until both are v1.1.0 |

- Offline test before every release that touches this (decrypted original
  `E:\PS3-Dualsense\re\netemu\ps2_netemu.elf` and Evilnat 4.93's in
  `E:\PS3-fw\evil`, never committed): all 6
  install orders, removal of each link at every position back to
  byte-identical, update in the middle equal to a fresh install on top,
  PS3-Dualsense reinstall and `--restore` keeping the links, v1.0.0 blobs in
  the chain, the old v3.1.8 patch refused; then one signed run of the three
  installers in a new order (`--in/--out`, PS3-Dualsense `--live`).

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
- Up to v1.0.0 the chain order was fixed (the patch installed last on top,
  only that one removable, the menu in chain order; PS3-Dualsense's
  installer wiped the others). Since v1.1.0: any order, fixed menu order
  "Headset Volume", "Assign Slots", "Controller Settings" (as on the user's
  console since 2026-12-24), see "Shared PS2 emulator chain".

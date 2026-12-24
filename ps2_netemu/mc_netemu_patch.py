"""Patch the decrypted ps2_netemu.elf of 4.84 CEX (the copy in
/dev_flash/ps2emu/) so the PS menu of a PS2 game gets "Assign Slots": swap
the internal memory card in slot 1 or 2 (src/mcne.c, mcne.bin):

  - mcne.bin goes to MCNE_BASE in the zero tail of the text segment (the
    emulator's code ends at 0x2900A8; nothing refers to the tail)
  - PS menu main page vtable 0x949A78 (+0x10 enter, +0x30 confirm, +0x38
    back) and the item text call at 0x270CE4

The hooks are chained: what the slots and the text call held before (the
emulator's own functions, or another patch's, such as PS3-Headset-Output's)
is kept in mcne.bin and called for everything that is not ours. Removing
the patch puts exactly that back.

  python mc_netemu_patch.py in.elf out.elf            # install (or reinstall)
  python mc_netemu_patch.py --remove in.elf out.elf   # remove
"""
import os
import struct
import sys

TEXT_OFF = 0x10000                    # file offset of VA 0 (segment 0)
DATA_SEG = (0x821000, 0x761000)       # VA, file offset
TOC = 0x751280
PHDRS = bytes.fromhex(                # program headers of the 4.84 CEX ps2_netemu
    '0000000100000007000000000001000000000000000000000000000000000000'
    '00000000002ff94000000000002ff94000000000000100000000000100000006'
    '000000000031000000000000003000000000000000300000000000000044e930'
    '000000000044e930000000000001000000000001000000060000000000761000'
    '0000000000821000000000000082100000000000002ffa000000000002954478'
    '0000000000010000')
ZERO_TAIL = 0x2900AC                  # .. TAIL_END: zero in the original
MCNE_BASE, MCNE_END = 0x2E0000, 0x2F0000   # src/mcne.ld; above it PS3-Headset-Output
TAIL_END = 0x2FF940                   # end of the text segment
MAGIC = 0x4D434E4500000001            # src/mcnestart.S _start
MENU_VT = ((0x949A78 + 0x10, 0x747188),   # main menu page: enter (FUN_277A04)
           (0x949A78 + 0x30, 0x747338),   #   confirm (FUN_278C1C)
           (0x949A78 + 0x38, 0x747050))   #   back (FUN_277518)
TEXT_SITE, TEXT_FN = 0x270CE4, 0x27E538   # FUN_270C24 (menu draw): bl FUN_27E538, item text
HERE = os.path.dirname(os.path.abspath(__file__))
MCNE = os.path.join(HERE, 'mcne.bin')


class PatchError(Exception):
    pass


def check(cond, msg):
    if not cond:
        raise PatchError(msg)


def branch_word(at, to, link=False):
    d = to - at
    assert -0x2000000 <= d < 0x2000000 and not d & 3
    return 0x48000000 | (d & 0x3FFFFFC) | (1 if link else 0)


def branch_target(at, w):
    """target of an I-form branch word at 'at', or None"""
    if w >> 26 != 18 or w & 2:
        return None
    d = w & 0x3FFFFFC
    return at + (d - 0x4000000 if d & 0x2000000 else d)


class Elf:
    def __init__(self, data):
        self.b = bytearray(data)
        check(self.b[:4] == b'\x7fELF' and len(self.b) > TEXT_OFF + TAIL_END,
              'not a decrypted ps2_netemu.elf')
        phoff = struct.unpack('>Q', self.b[0x20:0x28])[0]
        check(self.b[phoff:phoff + len(PHDRS)] == PHDRS,
              'not the ps2_netemu of 4.84 CEX (other layout), nothing changed')

    def r32(self, va):
        return struct.unpack('>I', self.b[TEXT_OFF + va:TEXT_OFF + va + 4])[0]

    def w32(self, va, v):
        self.b[TEXT_OFF + va:TEXT_OFF + va + 4] = struct.pack('>I', v)

    def r64(self, va):
        return struct.unpack('>Q', self.b[TEXT_OFF + va:TEXT_OFF + va + 8])[0]

    def w64(self, va, v):
        self.b[TEXT_OFF + va:TEXT_OFF + va + 8] = struct.pack('>Q', v)

    def slot(self, va):
        o = DATA_SEG[1] + va - DATA_SEG[0]
        return struct.unpack('>Q', self.b[o:o + 8])[0]

    def set_slot(self, va, v):
        o = DATA_SEG[1] + va - DATA_SEG[0]
        self.b[o:o + 8] = struct.pack('>Q', v)

    def installed(self):
        return self.r64(MCNE_BASE) == MAGIC


def entries(elf):
    """text_thunk, text_next, 0, 3 OPDs, address of mc_next_opd"""
    e = [elf.r64(MCNE_BASE + 8 * i) for i in range(1, 7)]
    return e + [MCNE_BASE + 0x38]


def remove(elf):
    check(elf.installed(), 'the Assign Slots patch is not installed')
    text_thunk, text_next, _, *opds, nxt = entries(elf)
    on_top = all(elf.slot(slot) == opds[k] for k, (slot, _) in enumerate(MENU_VT)) and \
        elf.r32(TEXT_SITE) == branch_word(TEXT_SITE, text_thunk, True)
    check(on_top, 'another patch of the PS menu was installed after this one (such as '
          'PS3-Headset-Output\'s): remove it first, run this, then install it again')
    prev = branch_target(text_next, elf.r32(text_next))
    check(prev is not None, 'the saved text call is broken')
    for k, (slot, _) in enumerate(MENU_VT):
        elf.set_slot(slot, elf.r64(nxt + 8 * k))
    elf.w32(TEXT_SITE, branch_word(TEXT_SITE, prev, True))
    elf.b[TEXT_OFF + MCNE_BASE:TEXT_OFF + MCNE_END] = bytes(MCNE_END - MCNE_BASE)


def opd_ok(elf, opd, orig):
    """the emulator's OPD, or one of another patch: in the zero tail outside
    ours, entry in it too, the emulator's TOC"""
    if opd == orig:
        return True
    if not in_tail(opd) or not in_tail(opd + 16):
        return False
    return in_tail(elf.r64(opd)) and elf.r64(opd + 8) == TOC


def in_tail(a):
    return ZERO_TAIL <= a < TAIL_END and not MCNE_BASE <= a < MCNE_END


def install(elf, blob):
    if elf.installed():
        remove(elf)
    check(elf.b[TEXT_OFF + MCNE_BASE:TEXT_OFF + MCNE_END] == bytes(MCNE_END - MCNE_BASE),
          'the space for the Assign Slots patch (%#x..%#x) is in use' % (MCNE_BASE, MCNE_END))
    check(struct.unpack('>Q', blob[:8])[0] == MAGIC and len(blob) <= MCNE_END - MCNE_BASE,
          'mcne.bin is not the PS2 part of this version')
    prev_text = branch_target(TEXT_SITE, elf.r32(TEXT_SITE))
    check(prev_text is not None and elf.r32(TEXT_SITE) & 1 and
          (prev_text == TEXT_FN or in_tail(prev_text)),
          'the menu text call at %#x is not the emulator\'s or a known patch\'s' % TEXT_SITE)
    prev = [elf.slot(slot) for slot, _ in MENU_VT]
    for (slot, orig), p in zip(MENU_VT, prev):
        check(opd_ok(elf, p, orig), 'menu slot %#x is not the emulator\'s or a known patch\'s' % slot)

    elf.b[TEXT_OFF + MCNE_BASE:TEXT_OFF + MCNE_BASE + len(blob)] = blob
    text_thunk, text_next, _, *opds, nxt = entries(elf)
    check(all(MCNE_BASE <= a < MCNE_BASE + len(blob) for a in (text_thunk, text_next, *opds)),
          'mcne.bin entry table out of range')
    check(elf.r32(text_next) == 0 and all(elf.r64(nxt + 8 * k) == 0 for k in range(3)),
          'mcne.bin: the slots for the previous hooks are not empty')
    for k, (slot, _) in enumerate(MENU_VT):
        elf.w64(nxt + 8 * k, prev[k])
        elf.set_slot(slot, opds[k])
    elf.w32(text_next, branch_word(text_next, prev_text))
    elf.w32(TEXT_SITE, branch_word(TEXT_SITE, text_thunk, True))
    chained = prev_text != TEXT_FN or any(p != o for p, (_, o) in zip(prev, MENU_VT))
    return chained


def main():
    args = sys.argv[1:]
    rm = args[:1] == ['--remove']
    if rm:
        args = args[1:]
    if len(args) != 2:
        sys.exit(__doc__)
    elf = Elf(open(args[0], 'rb').read())
    try:
        if rm:
            remove(elf)
            print('Assign Slots patch removed')
        else:
            chained = install(elf, open(MCNE, 'rb').read())
            print('Assign Slots patch at %#x (%s)' % (MCNE_BASE, 'on top of another patch' if chained
                                                  else 'original emulator'))
    except PatchError as e:
        sys.exit('ERROR: %s' % e)
    open(args[1], 'wb').write(elf.b)


if __name__ == '__main__':
    main()

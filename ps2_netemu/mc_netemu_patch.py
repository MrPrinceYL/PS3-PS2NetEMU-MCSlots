"""Patch the decrypted ps2_netemu.elf of 4.84 CEX (the copy in
/dev_flash/ps2emu/) so the PS menu of a PS2 game gets "Assign Slots": swap
the internal memory card in slot 1 or 2 (src/mcne.c, mcne.bin):

  - mcne.bin goes to MCNE_BASE in the zero tail of the text segment (the
    emulator's code ends at 0x2900A8; nothing refers to the tail)
  - PS menu main page vtable 0x949A78 (+0x10 enter, +0x30 confirm, +0x38
    back) and the item text call at 0x270CE4

The menu hooks are a chain shared with the other PS2 emulator patches
(PS3-Dualsense, PS3-Headset-Output), see netemu_chain.py: the patches can be
installed, updated and removed in any order, the others keep working.

  python mc_netemu_patch.py in.elf out.elf            # install (or update)
  python mc_netemu_patch.py --remove in.elf out.elf   # remove
"""
import os
import sys

import netemu_chain as chain
from netemu_chain import Elf, ChainError as PatchError  # noqa: F401 (make_mc_netemu.py)

MCNE_BASE = 0x2E0000                  # src/mcne.ld (..0x2F0000; above it PS3-Headset-Output)
MAGIC = 0x4D434E4500000001            # src/mcnestart.S _start: "MCNE", layout 1
HERE = os.path.dirname(os.path.abspath(__file__))
MCNE = os.path.join(HERE, 'mcne.bin')


def install(elf, blob):
    """install or update; returns the names of the other patches in the chain"""
    return chain.install(elf, blob, MCNE_BASE)


def remove(elf):
    chain.remove(elf, MAGIC, 'the Assign Slots patch')


def main():
    args = sys.argv[1:]
    rm = args[:1] == ['--remove']
    if rm:
        args = args[1:]
    if len(args) != 2:
        sys.exit(__doc__)
    try:
        elf = Elf(open(args[0], 'rb').read())
        if rm:
            remove(elf)
            print('Assign Slots patch removed')
        else:
            others = install(elf, open(MCNE, 'rb').read())
            print('Assign Slots patch at %#x (%s)' % (MCNE_BASE, 'with ' + ', '.join(others) if others
                                                      else 'no other menu patch'))
    except PatchError as e:
        sys.exit('ERROR: %s, nothing changed' % e)
    open(args[1], 'wb').write(elf.b)


if __name__ == '__main__':
    main()

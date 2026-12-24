/* Entry table, read and completed by ../mc_netemu_patch.py. Text is read
 * only at run time: what the patcher writes is a constant from then on.
 * r2 is the emulator's TOC (0x751280) in every entry; this code never uses it. */

	.section .text.start,"ax"
	.globl _start
_start:
	.quad	0x4D434E4500000001	/* 0x00 "MCNE", layout 1 */
	.quad	text_thunk, text_next, 0	/* 0x08 (0: no driver hook) */
	.quad	opd_enter, opd_cross, opd_circle	/* 0x20 our OPDs for the menu vtable */
	.globl	mc_next_opd
mc_next_opd:	/* 0x38: patcher: the OPDs those vtable slots held before (the
		 * emulator's, or another patch's): enter, confirm, back */
	.quad	0, 0, 0
opd_enter:
	.quad	enter_stub, 0x751280, 0
opd_cross:
	.quad	cross_stub, 0x751280, 0
opd_circle:
	.quad	circle_stub, 0x751280, 0

enter_stub:	/* PS menu page 1 entered (vtable 0x949A78+0x10) */
	b	nvm_enter
cross_stub:	/* confirm (+0x30) */
	b	nvm_cross
circle_stub:	/* back (+0x38) */
	b	nvm_circle
text_thunk:	/* FUN_270C24 at 0x270CE4, for "bl <item text>(r3 text, r4 id)":
		 * r0 = item id << 2 (lwzx index, still live). Ours: 0x40..0x5F,
		 * the rest goes on with r0 and r3 untouched. Uses cr7 (dead). */
	cmplwi	7,0,0x40 << 2		/* ID_FIRST */
	blt	7,text_next
	cmplwi	7,0,0x5F << 2		/* ID_LAST */
	bgt	7,text_next
	srwi	4,0,2
	b	nvm_text
text_next:	/* patcher: "b" to what the bl at 0x270CE4 called before
		 * (FUN_27E538, or another patch's thunk) */
	.long	0

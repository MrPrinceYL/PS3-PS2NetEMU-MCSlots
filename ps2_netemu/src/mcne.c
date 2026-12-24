/* PS3-PS2NetEMU-MCSlots, PS2 emulator part (mcne.bin, patched into
 * ps2_netemu of 4.84 CEX by ../mc_netemu_patch.py at MCNE_BASE in the zero
 * tail of the emulator's text segment).
 *
 * PS menu "Assign Slots" (internal memory cards, as the PS1 emulator):
 * ps2_netemu has the strings (20, 22-26, 60) and the swap (FUN_12ABC4: flush
 * both cards, eject, load /savedata/vmc/<name>.VM2; name 0 ejects), but no
 * menu entry calls it. Here the main menu (page 1) gets the entry, its list
 * shows the two slots, then the cards; the emulator's own list, drawing and
 * cursor do the rest:
 *
 *   enter   page 1 entered (vtable 0x949A78+0x10): the main list again if a
 *           sub list was left open, and the entry (before "Controller
 *           Settings") when the cards are internal ones (.VM2, not a PS2
 *           Classic's .VME)
 *   cross   confirm (+0x30): entry -> slots -> cards -> swap
 *   circle  back (+0x38): one level up, closes the menu from the main list
 *   text    FUN_270C24 (draw, every frame) at 0x270CE4: text of our item ids
 *           0x40..0x5F (mcnestart.S)
 *
 * All hooks are chained to what was there before (the emulator's functions,
 * or another patch's of the same menu, such as PS3-Headset-Output's).
 *
 * The card names come from /tmp/mcslots.bin (the plugin writes it in the
 * XMB: the emulator has no directory listing), read when the slot is chosen.
 * The card in one slot is never put into the other (two copies in RAM, each
 * flush overwrites the other's saves). FUN_12ABC4 refuses (-1) while a card
 * is being written or was written in the last second: nothing changes, press
 * again. All of it runs in the menu's thread (malloc as the menu's text
 * cache does). Text is read only at run time; the state is one heap block,
 * its address at MC_PTR. r2 is the emulator's TOC in every entry; this code
 * never uses it. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed int s32;

typedef long (*fn1)(u64);
typedef long (*fn2)(u64, u64);
typedef long (*fn4)(u64, u64, u64, u64);
#define CALL1(o, a)                ((fn1)(o))((u64)(a))
#define CALL2(o, a, b)             ((fn2)(o))((u64)(a), (u64)(b))
#define CALL4(o, a, b, c, d)       ((fn4)(o))((u64)(a), (u64)(b), (u64)(c), (u64)(d))
#define B8(p, o)  (*(volatile u8 *)((u64)(p) + (o)))
#define U32(p, o) (*(volatile u32 *)((u64)(p) + (o)))
#define U64(p, o) (*(volatile u64 *)((u64)(p) + (o)))
#define ADDR(sym) ({ u64 a_; __asm__("lis %0," #sym "@ha\n\taddi %0,%0," #sym "@l" : "=b"(a_)); a_; })
#define VT

/* .bss of the emulator ends at 0x3175478 and is zeroed at start (_start,
 * 0x154). Cobra's payload_vars start at 0x3174478 (its code reaches +0x828),
 * PS3-Dualsense's nex state is 0x3175400..0x3175478, PS3-Headset-Output's
 * pointer 0x31753F8: 0x31753F0 is used by none of them. */
#define MC_PTR             0x31753F0ULL

/* emulator (4.84 ps2_netemu), OPD addresses: {code, emulator TOC} */
#define NE_OPD_CURSOR      0x7467C8ULL /* FUN_27551C(state, i) */
#define NE_OPD_TEXT_ID     0x7484A8ULL /* FUN_27E538(text, string id) -> text handle */
#define NE_OPD_TEXT_STR    0x748490ULL /* FUN_27E4A8(text, utf8) -> text handle (as items 0x13/0x14) */
#define NE_OPD_STRING      0x7482F8ULL /* FUN_27DCF8(string id) -> utf8, system language */
#define NE_OPD_MALLOC      0x73EFF8ULL /* FUN_1EAC60(size) */
#define NE_OPD_VMC_SWAP    0x724028ULL /* FUN_12ABC4(slot, name) -> 0 / -1 */
#define NE_OPD_UFS_OPEN    0x73F298ULL /* (0, path) -> fd */
#define NE_OPD_UFS_READ    0x73F2C8ULL /* (fd, offset, buf, size) -> bytes */
#define NE_OPD_UFS_CLOSE   0x73F280ULL /* (fd) */
#define NE_CARDS_PP        (0x751280ULL - 0x7020) /* &cards: 2 x CARD_SIZE */
#define NE_MCCFG_PP        (0x751280ULL - 0x7008) /* +0x2660: .VME (PS2 Classic) */
#define CARD_SIZE          0x840140ULL
#define CARD_PATH          0x840000ULL           /* char[0x100] */
#define CARD_FLAGS         0x84013CULL           /* bit 0: inserted */
#define M_COUNT            8                     /* menu model: count, then u32 items[] */
#define M_ITEM(i)          (0xC + 4 * (i))
#define MENU_MAX           21                    /* room in the model (up to +0x60) */
#define ID_CTRL_SETTINGS   6
#define ID_PATCH           0x40                  /* ids from here: the patches' entries */
#define ID_DBG1            0x13                  /* last two items, drawn with the */
#define ID_DBG2            0x14                  /* debug flag only (count - 2) */
#define ID_FIRST           0x40                  /* ours: 0x40..0x5F (mcnestart.S) */
#define ID_LAST            0x5F
#define ID_ASSIGN          0x40
#define ID_SLOT            0x41                  /* + slot */
#define ID_NONE            0x4E                  /* "There are no internal memory cards." */
#define ID_REMOVE          0x4F
#define ID_CARD            0x50                  /* + index */
#define S_ASSIGN           20
#define S_SLOT1            24
#define S_REMOVE           26
#define S_NOCARDS          60
#define NVMC               16                    /* plugin: MC_MAX */
#define VMC_NAME           64                    /* plugin: MC_NAME */

extern char mc_next_opd[];

struct vmc {
	u8 level, slot, n, pad;          /* level 0 main list, 1 slots, 2 cards */
	u32 cursor;                      /* the entry's index in the main list */
	u32 saved[1 + MENU_MAX];         /* main list: count, items */
	char label[160];
	char name[NVMC][VMC_NAME];
};

static void zero(volatile u8 *d, int n)
{
	while (n-- > 0)
		*d++ = 0;
}

static struct vmc *vmc_get(int create)
{
	u64 p = U64(MC_PTR, 0);

	if (!p && create) {
		p = (u64)CALL1(NE_OPD_MALLOC, sizeof(struct vmc));
		if (!p)
			return 0;
		zero((volatile u8 *)p, sizeof(struct vmc));
		U64(MC_PTR, 0) = p;
	}
	return (struct vmc *)p;
}

/* the hook's previous function (the emulator's, or another patch's): OPD */
static u64 next_opd(int k)
{
	return U64(ADDR(mc_next_opd), 8 * k);
}

#define NE_OPD_MENU_ENTER  next_opd(0)
#define NE_OPD_MENU_CROSS  next_opd(1)
#define NE_OPD_MENU_CIRCLE next_opd(2)

static u64 card(int slot)
{
	return U64(NE_CARDS_PP, 0) + (u64)slot * CARD_SIZE;
}

/* name of the card in a slot: after the last '/', up to the last '.' */
static int card_name(int slot, const char **name)
{
	const char *p = (const char *)(card(slot) + CARD_PATH), *b = p, *dot = 0;
	int i;

	if (!(U32(card(slot), CARD_FLAGS) & 1) || !p[0])
		return 0;
	for (i = 0; i < 0x100 && p[i]; i++) {
		if (p[i] == '/')
			b = p + i + 1, dot = 0;
		else if (p[i] == '.')
			dot = p + i;
	}
	*name = b;
	return (int)((dot ? dot : p + i) - b);
}

static void set_cursor(u64 ctrl, u64 state, u32 i)
{
	U32(ctrl, 0x1C) = i;
	CALL2(NE_OPD_CURSOR, state, i);
}

static void vmc_read(struct vmc *v)
{
	u8 path[24] __attribute__((aligned(8)));
	long fd;
	int i;

	U64(path, 0) = 0x2F746D702F6D6373ULL;   /* "/tmp/mcs" */
	U64(path, 8) = 0x6C6F74732E62696EULL;   /* "lots.bin" */
	U64(path, 16) = 0;
	zero((volatile u8 *)v->name, sizeof v->name);
	v->n = 0;
	fd = CALL2(NE_OPD_UFS_OPEN, 0, (u64)path);
	if (fd < 0)
		return;
	CALL4(NE_OPD_UFS_READ, fd, 0, (u64)v->name, sizeof v->name);
	CALL2(NE_OPD_UFS_CLOSE, fd, 0);
	for (i = 0; i < NVMC && v->name[i][0]; i++)
		v->name[i][VMC_NAME - 1] = 0;
	v->n = (u8)i;
}

/* sub list (level 1, 2) into the model, the main list kept */
static void menu_level(u64 ctrl, u64 state, struct vmc *v, int level, u32 cursor)
{
	u64 m = U64(state, 0x50);
	u32 n = 0, i;

	if (!v->level)
		for (i = 0; i <= MENU_MAX; i++)
			v->saved[i] = U32(m, M_COUNT + 4 * i);
	if (!level) {
		for (i = 0; i <= MENU_MAX; i++)
			U32(m, M_COUNT + 4 * i) = v->saved[i];
	} else {
		if (level == 1) {
			U32(m, M_ITEM(n++)) = ID_SLOT;
			U32(m, M_ITEM(n++)) = ID_SLOT + 1;
		} else {
			for (i = 0; i < v->n; i++)
				U32(m, M_ITEM(n++)) = ID_CARD + i;
			if (!v->n)
				U32(m, M_ITEM(n++)) = ID_NONE;
			U32(m, M_ITEM(n++)) = ID_REMOVE;
		}
		U32(m, M_ITEM(n++)) = ID_DBG1;
		U32(m, M_ITEM(n++)) = ID_DBG2;
		U32(m, M_COUNT) = n;
	}
	v->level = (u8)level;
	set_cursor(ctrl, state, cursor);
}

void nvm_enter(u64 ctrl, u64 state)
{
	struct vmc *v = vmc_get(1);
	u64 m = U64(state, 0x50), cfg = U64(NE_MCCFG_PP, 0);
	u32 n, i, at;

	if (v && v->level) {             /* menu closed in a sub list */
		menu_level(ctrl, state, v, 0, v->cursor);
	}
	n = U32(m, M_COUNT);
	if (v && cfg && !B8(cfg, 0x2660) && n < MENU_MAX) {
		for (i = 0; i < n && U32(m, M_ITEM(i)) != ID_ASSIGN; i++)
			;
		for (at = 0; at < n && U32(m, M_ITEM(at)) != ID_CTRL_SETTINGS; at++)
			;
		while (at && at < n && U32(m, M_ITEM(at - 1)) >= ID_PATCH &&
		       U32(m, M_ITEM(at - 1)) < ID_ASSIGN)
			at--;            /* patch entries: higher id first (netemu_chain) */
		if (i == n && at < n) {
			for (i = n; i > at; i--)
				U32(m, M_ITEM(i)) = U32(m, M_ITEM(i - 1));
			U32(m, M_ITEM(at)) = ID_ASSIGN;
			U32(m, M_COUNT) = n + 1;
		}
	}
	CALL2(NE_OPD_MENU_ENTER, ctrl, state);
}

void nvm_cross(u64 ctrl, u64 state)
{
	struct vmc *v = vmc_get(0);
	u64 m = U64(state, 0x50);
	u32 cur = U32(ctrl, 0x1C), id;
	const char *other;
	int k, len;
	long r;

	id = cur < U32(m, M_COUNT) ? U32(m, M_ITEM(cur)) : 0;
	if (!v || id < ID_FIRST || id > ID_LAST) {
		CALL2(NE_OPD_MENU_CROSS, ctrl, state);
		return;
	}
	if (id == ID_ASSIGN) {
		v->cursor = cur;
		menu_level(ctrl, state, v, 1, 0);
	} else if (id == ID_SLOT || id == ID_SLOT + 1) {
		v->slot = (u8)(id - ID_SLOT);
		vmc_read(v);
		menu_level(ctrl, state, v, 2, 0);
	} else if (id == ID_REMOVE || (id >= ID_CARD && id < ID_CARD + (u32)v->n)) {
		k = id == ID_REMOVE ? 0xFF : (int)(id - ID_CARD);
		if (k != 0xFF) {
			len = card_name(v->slot ^ 1, &other);
			for (r = 0; r < len && v->name[k][r] == other[r]; r++)
				;
			if (len && r == len && !v->name[k][len])
				return;          /* in the other slot */
		}
		r = CALL2(NE_OPD_VMC_SWAP, v->slot, k == 0xFF ? 0 : (u64)v->name[k]);
		if ((s32)r < 0)
			return;                  /* being written: press again */
		menu_level(ctrl, state, v, 1, v->slot);
	}
}

void nvm_circle(u64 ctrl, u64 state)
{
	struct vmc *v = vmc_get(0);

	if (v && v->level == 2)
		menu_level(ctrl, state, v, 1, v->slot);
	else if (v && v->level == 1)
		menu_level(ctrl, state, v, 0, v->cursor);
	else
		CALL2(NE_OPD_MENU_CIRCLE, ctrl, state);
}

long nvm_text(u64 text, u32 id)
{
	struct vmc *v = vmc_get(0);
	const char *s, *name;
	int i = 0, j, len;

	if (v && id >= ID_CARD && id < ID_CARD + (u32)v->n)
		return CALL2(NE_OPD_TEXT_STR, text, (u64)v->name[id - ID_CARD]);
	if (v && (id == ID_SLOT || id == ID_SLOT + 1)) {      /* "Slot 1: NAME" */
		s = (const char *)CALL1(NE_OPD_STRING, S_SLOT1 + (id - ID_SLOT));
		for (; s && s[i] && i < 100; i++)
			v->label[i] = s[i];
		len = card_name((int)(id - ID_SLOT), &name);
		if (len) {
			v->label[i++] = ':';
			v->label[i++] = ' ';
			for (j = 0; j < len && i < (int)sizeof v->label - 1; j++)
				v->label[i++] = name[j];
		}
		v->label[i] = 0;
		return CALL2(NE_OPD_TEXT_STR, text, (u64)v->label);
	}
	return CALL2(NE_OPD_TEXT_ID, text, id == ID_REMOVE ? S_REMOVE :
	             id == ID_NONE ? S_NOCARDS : S_ASSIGN);
}

/*
 * PS3-PS2NetEMU-MCSlots - VSH plugin: the list of the internal PS2 memory
 * cards for "Assign Slots" in the PS2 emulator's PS menu (ps2_netemu/). The
 * emulator cannot list a directory, so the names of /dev_hdd0/savedata/vmc/
 * <name>.VM2 (without ".VM2", sorted, MC_MAX x MC_NAME bytes, zero padded)
 * go into MC_FILE, written again when the list changes. The emulator's swap
 * (FUN_12ABC4) appends ".VM2" itself: other spellings could not be loaded.
 * Licensed under GPLv2 - see LICENSE.
 */
#include <stdint.h>
#include <string.h>
#include <cell/cell_fs.h>
#include <sys/ppu_thread.h>
#include <sys/prx.h>
#include <sys/syscall.h>
#include <sys/timer.h>

#define MC_DIR    "/dev_hdd0/savedata/vmc"     /* internal PS2 memory cards <name>.VM2 */
#define MC_FILE   "/dev_hdd0/tmp/mcslots.bin"  /* their names (ps2_netemu/src/mcne.c MC_PATH) */
#define MC_MAX    16                           /* mcne.c NVMC */
#define MC_NAME   64                           /* mcne.c VMC_NAME, with the 0 */
#define POLL_MS   2000

int mcslots_start(uint64_t arg);
int mcslots_stop(void);

SYS_MODULE_INFO(MCSLOTS, 0, 1, 0);
SYS_MODULE_START(mcslots_start);
SYS_MODULE_STOP(mcslots_stop);

#define THREAD_PRIO  1000
#define THREAD_STACK 0x4000

static sys_ppu_thread_t s_thread = (sys_ppu_thread_t)-1;
static volatile int     s_running;
static char s_list[MC_MAX][MC_NAME], s_new[MC_MAX][MC_NAME];

static void list_save(void)
{
	static int s_written;
	CellFsDirent e;
	uint64_t nread, written;
	int fd, n = 0, i, len;

	memset(s_new, 0, sizeof s_new);
	if (cellFsOpendir(MC_DIR, &fd) == CELL_FS_SUCCEEDED) {
		while (cellFsReaddir(fd, &e, &nread) == CELL_FS_SUCCEEDED && nread) {
			len = e.d_namlen;
			if (n == MC_MAX || len < 5 || len - 4 >= MC_NAME ||
			    strcmp(e.d_name + len - 4, ".VM2"))
				continue;
			e.d_name[len - 4] = 0;
			for (i = n++; i > 0 && strcmp(s_new[i - 1], e.d_name) > 0; i--)
				memcpy(s_new[i], s_new[i - 1], MC_NAME);
			memset(s_new[i], 0, MC_NAME);
			memcpy(s_new[i], e.d_name, (size_t)(len - 4));
		}
		cellFsClosedir(fd);
	}
	if (s_written && !memcmp(s_new, s_list, sizeof s_list))
		return;
	if (cellFsOpen(MC_FILE, CELL_FS_O_WRONLY | CELL_FS_O_CREAT | CELL_FS_O_TRUNC,
	               &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return;
	cellFsWrite(fd, s_new, sizeof s_new, &written);
	cellFsClose(fd);
	memcpy(s_list, s_new, sizeof s_list);
	s_written = 1;
}

static void mcslots_thread(uint64_t arg)
{
	int t;

	(void)arg;
	while (s_running) {
		list_save();
		for (t = 0; t < POLL_MS / 100 && s_running; t++)
			sys_timer_usleep(100 * 1000);
	}
	sys_ppu_thread_exit(0);
}

/* the loader expects the start/stop entry to leave through this */
static inline void prx_thread_exit(uint64_t val)
{
	system_call_1(41, val);
}

int mcslots_start(uint64_t arg)
{
	(void)arg;
	s_running = 1;
	if (sys_ppu_thread_create(&s_thread, mcslots_thread, 0, THREAD_PRIO,
	                          THREAD_STACK, SYS_PPU_THREAD_CREATE_JOINABLE,
	                          "mcslots") != 0) {
		s_running = 0;
		return SYS_PRX_NO_RESIDENT;
	}
	prx_thread_exit(0);
	return SYS_PRX_RESIDENT;
}

static void mcslots_stop_thread(uint64_t arg)
{
	uint64_t code;

	(void)arg;
	s_running = 0;
	if (s_thread != (sys_ppu_thread_t)-1)
		sys_ppu_thread_join(s_thread, &code);
	sys_ppu_thread_exit(0);
}

int mcslots_stop(void)
{
	sys_ppu_thread_t t;
	uint64_t code;

	if (sys_ppu_thread_create(&t, mcslots_stop_thread, 0, THREAD_PRIO,
	                          THREAD_STACK, SYS_PPU_THREAD_CREATE_JOINABLE,
	                          "mcslots_stop") == 0)
		sys_ppu_thread_join(t, &code);
	prx_thread_exit(0);
	return SYS_PRX_STOP_OK;
}

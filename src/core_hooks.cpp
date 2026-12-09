// SPDX-License-Identifier: MPL-2.0
/* Hooks into FinalBurn Neo that change none of its files: its progress
 * callbacks, and three of its functions wrapped at link time (the Makefile's
 * CORE_WRAPS):
 *
 *   ZipLoadFile   the ROM bytes read so far: the loading bar;
 *   BurnDrvInit   a game starts: the bar from zero, its CPU clock chosen;
 *   BurnDrvFrame  the clock chosen again after the core read its options
 *                 (they changed: it sets the clock they name). */
#include "core_hooks.hpp"

#include <string.h>

#include "burner.h" /* through the core's flags (Makefile) */
#include "nbt/app/log.hpp"
#include "nbt/retro/host.hpp"

extern "C" INT32 __real_BurnDrvInit();
extern "C" INT32 __real_BurnDrvFrame();
extern "C" INT32 __real__Z11ZipLoadFilePhiPii(UINT8* dest, INT32 len, INT32* wrote, INT32 entry);

namespace fbneo {

namespace {

const INT32 kClock100 = 0x100;

/* Games that slow down on their own board, and the clock that takes most of
 * it away (by set name: clones and hacks follow their parent). Metal Slug 2's
 * 30 fps lock drops two frames where it misses one (2015, trap15's "Turbo"
 * hack fixed that in its program ROM; FinalBurn Neo has it as mslug2t); the
 * series is known for slowdown, and players run it at 150-170%. */
struct SlowGame {
  const char* set;
  int percent;
};
const SlowGame kSlowGames[] = {{"mslug", 170},  {"mslug2", 170}, {"mslugx", 170},
                               {"mslug3", 170}, {"mslug4", 170}, {"mslug5", 170}};

/* The load: ROM bytes to read (the driver's, not the optional ones), read,
 * and the driver's own progress (BurnUpdateProgress: unpacking graphics),
 * 0 to 1. */
double g_rom_bytes, g_read_bytes, g_driver;
float g_shown;
/* The clock `auto` gives the game running, or 0: the setting's own. */
INT32 g_auto_clock;

void show_progress() {
  const double roms = g_rom_bytes > 0 ? g_read_bytes / g_rom_bytes : 0.0;
  const double driver = g_driver;
  float f = static_cast<float>(0.85 * (roms < 1.0 ? roms : 1.0) + 0.15 * (driver < 0.0   ? 0.0
                                                                          : driver < 1.0 ? driver
                                                                                         : 1.0));
  if (f < g_shown) f = g_shown; /* never back */
  g_shown = f;
  nbt::retro::show_load_progress(f);
}

INT32 progress_range(double) {
  return 0;
}

/* As FinalBurn Neo's own front end counts it: steps of the driver's share
 * of the bar, or where it is (bAbs). */
INT32 progress_update(double progress, const TCHAR*, bool absolute) {
  g_driver = absolute ? progress : g_driver + progress;
  show_progress();
  return 0;
}

double driver_rom_bytes() {
  double total = 0;
  /* The game's own ROMs: below 0x80 (a BIOS set's follow from there). */
  for (UINT32 i = 0; i < 0x80; ++i) {
    struct BurnRomInfo ri;
    memset(&ri, 0, sizeof(ri));
    if (BurnDrvGetRomInfo(&ri, i)) break;
    if (ri.nLen && !(ri.nType & (BRF_OPT | BRF_NODUMP))) total += ri.nLen;
  }
  return total;
}

/* The clock `auto` gives the game, when the setting is `auto` and the core's
 * clock is the one `auto` names (100%: not one the driver set itself). */
bool apply_auto_clock() {
  if (!g_auto_clock || nBurnCPUSpeedAdjust != kClock100) return false;
  if (strcmp(nbt::retro::setting("cpu_clock", "auto"), "auto") != 0) return false;
  nBurnCPUSpeedAdjust = g_auto_clock;
  return true;
}

}  // namespace

int auto_clock_percent(const char* name, const char* parent) {
  for (size_t i = 0; i < sizeof(kSlowGames) / sizeof(kSlowGames[0]); ++i) {
    if ((name && !strcmp(name, kSlowGames[i].set)) ||
        (parent && !strcmp(parent, kSlowGames[i].set))) {
      return kSlowGames[i].percent;
    }
  }
  return 100;
}

void install_core_hooks() {
  BurnExtProgressRangeCallback = &progress_range;
  BurnExtProgressUpdateCallback = &progress_update;
}

}  // namespace fbneo

extern "C" INT32 __wrap_BurnDrvInit() {
  using namespace fbneo;
  g_rom_bytes = driver_rom_bytes();
  g_read_bytes = g_driver = 0;
  g_shown = 0.0f;
  const int percent = auto_clock_percent(BurnDrvGetTextA(DRV_NAME), BurnDrvGetTextA(DRV_PARENT));
  /* As the core reads a percentage (retro_common.cpp's percent_parser). */
  g_auto_clock = percent != 100 ? (kClock100 * percent + 50) / 100 : 0;
  if (apply_auto_clock()) {
    nbt::app::log_info("CPU clock %d%% (auto: %s slows down at 100%%)", percent,
                       BurnDrvGetTextA(DRV_NAME));
  }
  const INT32 r = __real_BurnDrvInit();
  nbt::app::log_debug("load: %.0f bytes of ROM read (%.0f expected), driver progress %.2f",
                      g_read_bytes, g_rom_bytes, g_driver);
  return r;
}

extern "C" INT32 __wrap_BurnDrvFrame() {
  fbneo::apply_auto_clock();
  return __real_BurnDrvFrame();
}

extern "C" INT32 __wrap__Z11ZipLoadFilePhiPii(UINT8* dest, INT32 len, INT32* wrote, INT32 entry) {
  const INT32 r = __real__Z11ZipLoadFilePhiPii(dest, len, wrote, entry);
  if (len > 0) fbneo::g_read_bytes += len;
  fbneo::show_progress();
  return r;
}

// SPDX-License-Identifier: MPL-2.0
/* FinalBurn Neo on NBT Manager: the upstream libretro core, linked
 * statically, on the SDK's libretro host (game list, saves, states, pause
 * menu, controls). */
#include <stddef.h>

#include "controls.hpp"
#include "core_hooks.hpp"
#include "games.hpp"
#include "nbt/retro/host.hpp"

namespace {

/* The games offered: romsets, zipped as FinalBurn Neo expects them (one
 * archive per set, named after it). BIOS and device sets sit beside the
 * games, where the core looks for them (the files folder is its system
 * folder), and are left out of the list (games.cpp). */
const char* const kExtensions[] = {"zip", "7z", NULL};

/* Manager settings feeding the core's variables
 * (src/burner/libretro/retro_common.cpp): setting value, core value. */
const char* const kNeoGeo[] = {"auto",    "DIPSWITCH", "mvs",     "MVS_EUR", "aes",
                               "AES_EUR", "unibios",   "UNIBIOS", NULL};
/* auto: 100%, but more for a game that slows down on its own board at that
 * clock (Metal Slug 2): core_hooks.cpp. The setting is cpu_clock, no longer
 * cpu_speed (0.3.x, 100% by default): everyone starts on auto. */
const char* const kCpuClock[] = {"auto", "100%", "80",   "80%", "100",  "100%", "150",
                                 "150%", "170",  "170%", "200", "200%", NULL};
const nbt::retro::VariableMap kVariables[] = {{"neogeo", "fbneo-neogeo-mode", kNeoGeo},
                                              {"cpu_clock", "fbneo-cpu-speed-adjust", kCpuClock}};

}  // namespace

int main(int argc, char** argv) {
  const nbt::retro::HostConfig config = {"fbneo",
                                         "FinalBurn Neo",
                                         "Arcade",
                                         kExtensions,
                                         &fbneo::controls(),
                                         kVariables,
                                         sizeof(kVariables) / sizeof(kVariables[0]),
                                         0.0f /* the game's own (3:4 when vertical) */,
                                         0 /* the core reads its romsets itself */,
                                         true /* BIOS sets with the games */,
                                         NULL /* each game one archive */,
                                         &fbneo::describe_game};
  fbneo::install_core_hooks();
  return nbt::retro::run(argc, argv, config);
}

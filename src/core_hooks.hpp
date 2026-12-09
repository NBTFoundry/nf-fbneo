// SPDX-License-Identifier: MPL-2.0
#ifndef FBNEO_CORE_HOOKS_HPP
#define FBNEO_CORE_HOOKS_HPP

namespace fbneo {

/* FinalBurn Neo's load progress, for the host's loading bar, and the CPU
 * clock chosen by game (setting cpu_clock `auto`): core_hooks.cpp. Before
 * nbt::retro::run(). */
void install_core_hooks();

/* The CPU clock `auto` gives a driver (FinalBurn Neo's set name, its
 * parent's), in percent: 100, more for a game that slows down on its own
 * board at that clock. */
int auto_clock_percent(const char* name, const char* parent);

}  // namespace fbneo

#endif /* FBNEO_CORE_HOOKS_HPP */

// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The disc's other programs: Arcade History (Tekken 1, 2 and 3 in their arcade versions) and Devil Within. Tekken 5 starts
// TK5DATA4.BIN, which unpacks one of them into memory and jumps to it; each comes back by starting Tekken 5 again.
#pragma once

namespace t5 {

// Before ps2::boot(): what the runtime asks when a program unpacked in memory is about to run, and the boot file's name.
void install_modes();
// The program running now: "" for Tekken 5, else "TK5DATA4.BIN" (the loader), "T1.BIN", "T2.BIN", "T3.BIN" or "DW.BIN".
const char *mode_running();

// The game stopped because the player chose StarBlade, which this version does not have.
bool starblade_chosen();

}

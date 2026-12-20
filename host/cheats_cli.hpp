// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronCheats in t5run, for the tests: T5_CHEATS=<file> (the same text as user/ironcheats.ini) turns the runtime on;
// T5_CHEATS_LOG=<file> writes, each VBlank, the frame and what the cheats act on (health, round time);
// T5_CHEATS_PROGRESS=<frame>:<money>:<count>[:permanent] changes the progress at that VBlank, as the menu does;
// T5_CHEATS_AT=<frame>:<file>,... reads the values again at those VBlanks (the menu, opened during play);
// T5_CHEATS_TRACE=<file>: every damage the cheats saw (frame, victim, damage, damage after; -1 skipped);
// T5_CHEATS_CARD=1 (with --memcard <file>): the card goes through SaveGuard as in tekken5 (copies in ironcheats/ beside it), with
// T5_CHEATS_RESTORE=<copy> asking for a restore at the next start.
// None of them set: nothing is installed and t5run runs as it always has.
#pragma once

namespace t5::cheats_cli {
void install_from_env();
void vblank();
void report();
}

// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Keeps the game's own data where it was measured. The last of the host's files in the link: what comes after it (the console's registers and
// memory, in the runtime) starts at the same place of a page whatever the host's files have before. Without it, 224 bytes more of variables in
// the online game left ps2::g_cpu across two cache lines and every NTSC-U frame took 3.6 % longer. The size below leaves g_cpu at
// 9C0h of its page, where the published programs have been measured; build/<edition>/tekken5.map tells it, and play.cpp complains if it is not
// at the beginning of a cache line.
alignas(4096) __attribute__((used)) char t5_layout[0x830];

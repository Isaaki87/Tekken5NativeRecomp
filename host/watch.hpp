// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronCheats research (t5run only): with code translated with store probes (tools/ironcheats/store_sites.py) and
// T5_WATCH=<hex address>[,...], every guest store that touches one of the addresses is written to stderr with its
// instruction's address, the value, the return address and the frame. Nothing is changed; without T5_WATCH nothing is
// installed.
#pragma once

namespace t5::watch {
void install_from_env();
}

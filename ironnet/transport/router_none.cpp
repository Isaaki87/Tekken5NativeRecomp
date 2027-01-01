// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Outside Windows there is no system UPnP client: the router is never asked, and the room says "router_no" as with a router that does not
// answer. The rest of IronNet (meeting server, relay, direct addresses) does not need it.
#include "ironnet/transport/router.hpp"

namespace ironnet {

RouterPort open_router_port(std::uint32_t, std::uint16_t) { return {}; }
void RouterPort::close() { ok = false; }

}

// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Windows' own UPnP client. It changes the router's configuration, so it is only used when the player has asked for it, and undone at the end.
#include "ironnet/transport/router.hpp"
#include "ironnet/transport/address.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <natupnp.h>
#include <oleauto.h>

namespace ironnet {
namespace {
template <typename T> struct Com {
    T *p = nullptr;
    ~Com() { if (p) p->Release(); }
};
struct Text {
    BSTR s;
    explicit Text(const wchar_t *t) : s(SysAllocString(t)) {}
    ~Text() { SysFreeString(s); }
};
struct Apartment {
    const HRESULT r = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ~Apartment() { if (SUCCEEDED(r)) CoUninitialize(); }
};
bool mappings(Com<IUPnPNAT> &nat, Com<IStaticPortMappingCollection> &all) {
    return SUCCEEDED(CoCreateInstance(__uuidof(UPnPNAT), nullptr, CLSCTX_ALL, __uuidof(IUPnPNAT), reinterpret_cast<void **>(&nat.p))) && SUCCEEDED(nat.p->get_StaticPortMappingCollection(&all.p)) && all.p;
}
}

RouterPort open_router_port(std::uint32_t local, std::uint16_t port) {
    RouterPort out;
    const Apartment a;
    Com<IUPnPNAT> nat;
    Com<IStaticPortMappingCollection> all;
    if (!mappings(nat, all)) return out;
    const std::string ip = text({local, port});
    const Text udp(L"UDP"), name(L"IronNet"), here(std::wstring(ip.begin(), ip.begin() + static_cast<std::ptrdiff_t>(ip.find(':'))).c_str());
    // Somebody else's rule for the same port is left as it is.
    if (Com<IStaticPortMapping> there; SUCCEEDED(all.p->get_Item(port, udp.s, &there.p)) && there.p) {
        BSTR d = nullptr;
        there.p->get_Description(&d);
        const bool ours = d && std::wstring(d) == name.s;
        SysFreeString(d);
        if (!ours) return out;
    }
    Com<IStaticPortMapping> m;
    if (FAILED(all.p->Add(port, udp.s, port, here.s, VARIANT_TRUE, name.s, &m.p)) || !m.p) return out;
    out.ok = true, out.port = port;
    if (BSTR e = nullptr; SUCCEEDED(m.p->get_ExternalIPAddress(&e)) && e) {
        std::string t;
        for (const wchar_t *c = e; *c; ++c) t += static_cast<char>(*c < 128 ? *c : '?');
        SysFreeString(e);
        parse_ip(t, out.public_ip);
    }
    return out;
}

void RouterPort::close() {
    if (!ok) return;
    ok = false;
    const Apartment a;
    Com<IUPnPNAT> nat;
    Com<IStaticPortMappingCollection> all;
    const Text udp(L"UDP");
    if (mappings(nat, all)) all.p->Remove(port, udp.s);
}

}

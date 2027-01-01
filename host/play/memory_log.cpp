// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "memory_log.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dxgi1_4.h>
#include <psapi.h>
#endif

#include <chrono>
#include <fstream>
#include <vector>

namespace t5::play {

void MemoryLog::renderer(const Renderer &r) {
    const std::uint64_t v[] = {r.frame, r.textures_cached, r.scaled_image_bytes, r.chunks, r.submissions, r.upload_bytes, r.textures, r.scaled_refreshes};
    for (std::size_t i = 0; i < seen_.size(); ++i) seen_[i].store(v[i], std::memory_order_relaxed);
}

bool MemoryLog::start(const std::filesystem::path &file) {
    if (!std::ofstream(file)) return false;
    thread_ = std::thread([this, file] { run(file); });
    return true;
}

void MemoryLog::stop() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
}

#ifdef _WIN32
namespace {

// This process' share of the cards' memory: their own, and the system's lent to them.
struct Cards {
    std::vector<IDXGIAdapter3 *> all;
    Cards() {
        const HMODULE dll = LoadLibraryW(L"dxgi.dll");
        const auto make = dll ? reinterpret_cast<HRESULT(WINAPI *)(REFIID, void **)>(reinterpret_cast<void *>(GetProcAddress(dll, "CreateDXGIFactory1"))) : nullptr;
        IDXGIFactory1 *factory = nullptr;
        if (!make || FAILED(make(__uuidof(IDXGIFactory1), reinterpret_cast<void **>(&factory)))) return;
        IDXGIAdapter1 *a = nullptr;
        for (UINT i = 0; factory->EnumAdapters1(i, &a) == S_OK; ++i) {
            IDXGIAdapter3 *b = nullptr;
            if (SUCCEEDED(a->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void **>(&b)))) all.push_back(b);
            a->Release();
        }
        factory->Release();
    }
    ~Cards() { for (IDXGIAdapter3 *a : all) a->Release(); }
    std::uint64_t used(DXGI_MEMORY_SEGMENT_GROUP group) const {
        std::uint64_t n = 0;
        for (IDXGIAdapter3 *a : all) {
            DXGI_QUERY_VIDEO_MEMORY_INFO v{};
            if (SUCCEEDED(a->QueryVideoMemoryInfo(0, group, &v))) n += v.CurrentUsage;
        }
        return n;
    }
};

}

void MemoryLog::run(const std::filesystem::path &file) {
    using Clock = std::chrono::steady_clock;
    std::ofstream o(file);
    o << "second,frame,private_mb,resident_mb,heap_used_mb,heap_committed_mb,blocks_under_1m_mb,blocks_1m_16m_mb,blocks_over_16m_mb,blocks,mapped_mb,image_mb,card_mb,card_shared_mb,handles,"
         "textures_cached,scaled_images_mb,gpu_chunks,gpu_submissions,gpu_upload_mb,textures,scaled_refreshes,cost_ms\n";
    const Cards cards;
    const auto mb = [](std::uint64_t v) { return static_cast<double>(v) / 1048576; };
    const auto start = Clock::now();
    for (auto next = start; !stop_; next += std::chrono::seconds(1)) {
        while (!stop_ && Clock::now() < next) std::this_thread::sleep_for(std::chrono::milliseconds(50));
        if (stop_) break;
        const auto from = Clock::now();
        PROCESS_MEMORY_COUNTERS_EX memory{};
        K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&memory), sizeof memory);
        std::uint64_t heap_used = 0, heap_committed = 0;
        HANDLE heaps[256];
        const DWORD n = GetProcessHeaps(256, heaps);
        for (DWORD i = 0; i < n && i < 256; ++i) {
            HEAP_SUMMARY s{};
            s.cb = sizeof s;
            if (HeapSummary(heaps[i], 0, &s)) heap_used += s.cbAllocated, heap_committed += s.cbCommitted;
        }
        // Every region in use; those of one reservation count as one block, by its committed size.
        std::uint64_t size[3]{}, blocks = 0, mapped = 0, image = 0, one = 0;
        const void *base = nullptr;
        const auto close = [&] {
            if (one) ++blocks, size[one < 1048576 ? 0 : one <= 16 * 1048576 ? 1 : 2] += one;
            one = 0;
        };
        MEMORY_BASIC_INFORMATION m{};
        for (const char *at = nullptr; VirtualQuery(at, &m, sizeof m); at = static_cast<const char *>(m.BaseAddress) + m.RegionSize) {
            if (m.State == MEM_FREE || m.AllocationBase != base) close();
            base = m.AllocationBase;
            if (m.State != MEM_COMMIT) continue;
            if (m.Type == MEM_PRIVATE) one += m.RegionSize;
            else (m.Type == MEM_MAPPED ? mapped : image) += m.RegionSize;
        }
        close();
        DWORD handles = 0;
        GetProcessHandleCount(GetCurrentProcess(), &handles);
        std::uint64_t r[8];
        for (std::size_t i = 0; i < 8; ++i) r[i] = seen_[i].load(std::memory_order_relaxed);
        o << std::chrono::duration<double>(from - start).count() << ',' << r[0] << ',' << mb(memory.PrivateUsage) << ',' << mb(memory.WorkingSetSize) << ',' << mb(heap_used) << ',' << mb(heap_committed) << ',' << mb(size[0]) << ','
          << mb(size[1]) << ',' << mb(size[2]) << ',' << blocks << ',' << mb(mapped) << ',' << mb(image) << ',' << mb(cards.used(DXGI_MEMORY_SEGMENT_GROUP_LOCAL)) << ',' << mb(cards.used(DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL)) << ','
          << handles << ',' << r[1] << ',' << mb(r[2]) << ',' << r[3] << ',' << r[4] << ',' << mb(r[5]) << ',' << r[6] << ',' << r[7] << ',' << std::chrono::duration<double, std::milli>(Clock::now() - from).count() << std::endl;
    }
}
#else
void MemoryLog::run(const std::filesystem::path &) {}
#endif

}

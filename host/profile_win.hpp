// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Sampling profiler (Windows). Diagnosis only: it suspends threads, so a profiled run is never a timing.
#pragma once
#include <string>

namespace t5::profile {
// Samples every thread of the process about once a millisecond until write().
void start();
// Per thread: share of samples by function (self) and by function anywhere on the stack (inclusive).
void write(const std::string &path);
// Names the calling thread in the report.
void name_thread(const char *name);
}

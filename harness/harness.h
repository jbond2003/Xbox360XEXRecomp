#pragma once
#include <atomic>
#include <cstdint>

// state the headless host's parts share
namespace harness {

inline std::atomic<uint64_t> g_frames{0};  // frames presented
inline std::atomic<uint64_t> g_draws{0};   // draws, clears and resolves the renderer was given

}  // namespace harness

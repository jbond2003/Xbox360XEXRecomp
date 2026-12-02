// the renderer without a GPU: shaders are translated, frames counted
#include <memory>

#include "core/log.h"
#include "gpu/backend.h"
#include "harness.h"
#include "kernel/kernel.h"

namespace gpu {
namespace {

class HeadlessBackend final : public Backend {
public:
    bool Init(uint32_t, uint32_t) override { return true; }
    void Draw(const State&, const DrawArgs&) override { harness::g_draws++; }
    void Clear(const State&, uint32_t, const float*, float, uint32_t, const Rect*) override { harness::g_draws++; }
    void Resolve(const State&, const ResolveArgs&) override { harness::g_draws++; }
    void Present(const uint32_t*) override {
        if (harness::g_frames++ == 0) LOGR("harness: first frame");
    }
    void BeginQuery(uint32_t) override {}
    void EndQuery(uint32_t) override {}
    bool QueryResult(uint32_t, uint32_t& samples) override {
        samples = 0;
        return true;
    }
};

}  // namespace

std::unique_ptr<Backend> CreateBackend() { return std::make_unique<HeadlessBackend>(); }
app::Renderer Renderer(app::Renderer setting) { return setting; }
bool Supported(app::Renderer) { return true; }
void LogSupport() {}
std::unique_ptr<Backend> CreateRenderer(app::Renderer) { return CreateBackend(); }

void NoRenderer() {
    LOGE("harness: no renderer");
    kernel::Shutdown(1);
}

// stand in for the shader cache's hash (gpu/compiler.cpp): FNV-1a, 64 bit
uint64_t Hash64(const void* data, size_t n, uint64_t seed) {
    uint64_t h = 0xCBF29CE484222325ull ^ seed;
    const uint8_t* p = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001B3ull;
    return h;
}

}  // namespace gpu

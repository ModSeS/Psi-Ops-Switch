// Headless null renderer: keeps the guest's CPU-visible copies correct, draws nothing, counts frames.
#include <cstdint>
#include <cstdio>

#include "core/log.h"
#include "gpu/backend.h"
#include "gpu/texture.h"

namespace gpu {

namespace {

class NullBackend final : public Backend {
public:
    bool Init(uint32_t w, uint32_t h) override {
        LOGI("renderer: null %ux%u", w, h);
        return true;
    }

    void Clear(const State&, uint32_t, const uint8_t*, uint32_t, uint32_t, float, uint32_t) override {}

    void Draw(const State&, uint32_t, uint32_t, uint32_t, const uint8_t*) override { draws_++; }

    void Copy(const Surface& src, const Surface& dst, uint32_t count, uint32_t rects, uint32_t points) override {
        if (!CopySurfaceMemory(src, dst, count, rects, points)) LOG_FIRST(8, "renderer: copy failed");
    }

    void Present(const Surface&) override {
        frames_++;
        if (frames_ % 300 == 0) LOGI("renderer: frame %llu, %llu draws", frames_, draws_);
    }

    void Sync(uint32_t, uint32_t) override {}
    void SyncLate(uint32_t) override {}
    void Flush() override {}
    void SetGamma(const uint8_t*) override {}

private:
    unsigned long long frames_ = 0;
    unsigned long long draws_ = 0;
};

}  // namespace

std::unique_ptr<Backend> CreateBackend() { return std::make_unique<NullBackend>(); }

}  // namespace gpu

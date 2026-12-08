// The host hooks the Switch recompilation was configured with (config/game_switch.toml).
// The PC build's hooks.cpp implements mouse aim and menus; none of that exists on Horizon yet. These stubs keep the
// guest's own controller aim and menu logic and make ADX's lock safe on a preemptive OS.
#include <array>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <map>
#include <mutex>
#include <thread>

#include "core/log.h"
#include "cpu/x86_ops.h"
#include "gpu/state.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

namespace {

constexpr uint32_t kAdxmLockLevelVa = 0x0056C360u;
constexpr uint32_t kAdxmMwidleBorderFlagVa = 0x0056C364u;
constexpr uint32_t kAdxmMwidleDoneFlagVa = 0x0056C39Cu;
constexpr uint32_t kAdxmMwidleHandleVa = 0x00604EA4u;

std::recursive_mutex& AdxmMutex() {
    static std::recursive_mutex m;
    return m;
}

struct AdxmThreadLockState {
    uint32_t depth = 0;
    ~AdxmThreadLockState() {
        while (depth > 0) {
            depth--;
            AdxmMutex().unlock();
        }
    }
};
thread_local AdxmThreadLockState t_adxm_lock;

bool GuestMapped(uint32_t va, uint32_t bytes = 4) {
    if (!kernel::g_base || bytes == 0 || va < 0x10000) return false;
    if (va > 0xFFFFFFFFu - (bytes - 1)) return false;
    return mem::IsCommitted(va) && mem::IsCommitted(va + bytes - 1);
}

void WriteU32(uint8_t* base, uint32_t va, uint32_t v) { std::memcpy(base + va, &v, 4); }
uint32_t ReadU32(const uint8_t* base, uint32_t va) {
    uint32_t v;
    std::memcpy(&v, base + va, 4);
    return v;
}

}  // namespace

// SHRX keeps pixel shader definitions in archive storage that is reused across level loads. The effect objects hold
// these borrowed records (a header, then the packed D3DPIXELSHADERDEF) for the life of the effect, so once the archive
// moves on they point at another shader's words: the renderer then builds the wrong combiner for the effect (wrong
// colours) and every move makes a new shader key, which compiles again. Each distinct definition is therefore copied
// once into memory of our own and the guest gets that address back, as the PC build's src/game/hooks.cpp does.
void Hook_RetainPixelShader(X86Context& ctx, uint8_t* base) {
    struct Header {
        uint32_t definition;
        uint32_t size;
    };
    using Definition = std::array<uint32_t, sizeof(gpu::PixelShader::def) / sizeof(uint32_t)>;
    struct Record {
        Header header;
        Definition words;
    };
    Header header{};
    if (!mem::TryRead(ctx.eax, &header, sizeof(header)) || header.size != sizeof(Definition) ||
        header.definition != uint64_t(ctx.eax) + sizeof(Header))
        return;
    Definition words{};
    if (!mem::TryRead(header.definition, words.data(), sizeof(words))) return;

    static std::mutex mutex;
    static std::map<Definition, uint32_t> retained;
    std::lock_guard lock(mutex);
    const auto found = retained.find(words);
    if (found != retained.end()) {
        ctx.eax = found->second;
        return;
    }
    const uint32_t va = mem::AllocSystem(sizeof(Record));
    if (!va) return;
    const Record owned{{va + static_cast<uint32_t>(offsetof(Record, words)), header.size}, words};
    std::memcpy(base + va, &owned, sizeof(owned));
    retained.emplace(words, va);
    LOGI("hook: pixel shader definition %zu kept at %08X", retained.size(), va);
    ctx.eax = va;
}

// ADXM_Lock: the original assumes an Xbox priority scheme where a higher-priority thread is never preempted inside
// the lock. Horizon is preemptive, so the lock is a real recursive mutex; the guest's level word is kept in step.
bool Hook_AdxLock(X86Context& ctx, uint8_t* base) {
    AdxmMutex().lock();
    ++t_adxm_lock.depth;
    if (GuestMapped(kAdxmLockLevelVa)) WriteU32(base, kAdxmLockLevelVa, t_adxm_lock.depth);
    ctx.eax = t_adxm_lock.depth;
    return true;
}

bool Hook_AdxUnlock(X86Context& ctx, uint8_t* base) {
    if (t_adxm_lock.depth > 0) {
        --t_adxm_lock.depth;
        if (GuestMapped(kAdxmLockLevelVa)) WriteU32(base, kAdxmLockLevelVa, t_adxm_lock.depth);
        ctx.eax = t_adxm_lock.depth;
        AdxmMutex().unlock();
    } else {
        ctx.eax = 0;
    }
    return true;
}

// The border routine spins up to three million times waiting for the ADX worker. Yield the core briefly and move
// the guest's spin counter along so the worker gets scheduled.
void Hook_AdxMwidleBorderWait(X86Context& ctx, uint8_t* base) {
    if (!GuestMapped(kAdxmMwidleBorderFlagVa) || ReadU32(base, kAdxmMwidleBorderFlagVa) == 0) return;
    const bool missing =
        (GuestMapped(kAdxmMwidleHandleVa) && ReadU32(base, kAdxmMwidleHandleVa) == 0) ||
        (GuestMapped(kAdxmMwidleDoneFlagVa) && ReadU32(base, kAdxmMwidleDoneFlagVa) != 0);
    if (missing) {
        WriteU32(base, kAdxmMwidleBorderFlagVa, 0);
        return;
    }
    std::this_thread::sleep_for(std::chrono::microseconds(200));
    constexpr uint32_t kMaxSpin = 0x002DC6C0u;
    constexpr uint32_t kStep = 299u;
    if (ctx.esi + kStep + 1 < kMaxSpin)
        ctx.esi += kStep;
    else if (ctx.esi + 1 < kMaxSpin)
        ctx.esi = kMaxSpin - 2;
}

void Hook_AdxSpinYield(X86Context&, uint8_t*) {
    kernel::SuspendPoint();
    std::this_thread::yield();
}

// Mouse aim, PC HUD navigation and the M&K action override have no Switch implementation yet.
void Hook_CameraApplyManualAim(X86Context&, uint8_t*) {}
void Hook_RemoteViewAim(X86Context&, uint8_t*) {}
void Hook_UpdateTKPitch(X86Context&, uint8_t*) {}
bool Hook_CameraAutoSteerBypass(X86Context&, uint8_t*) { return false; }
void Hook_HudUpdate(X86Context&, uint8_t*) {}
void Hook_InputManagerUpdate(X86Context&, uint8_t*) {}
bool Hook_InputManagerGetActionValue(X86Context&, uint8_t*) { return false; }

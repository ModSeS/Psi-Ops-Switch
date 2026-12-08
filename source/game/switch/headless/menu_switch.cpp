#include "menu_switch.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "core/log.h"
#include "kernel/memory.h"
#include "settings_switch.h"

namespace menu {

namespace {

constexpr int kRepeatDelayMs = 400;
constexpr int kRepeatEveryMs = 90;
constexpr int kSettleMs = 400;  // after the last edit the file is written

State g_state;
Input g_prev;

float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// true on the frame the key goes down, then again after a delay while it is held
bool Press(bool now, bool before, int& held_ms, uint32_t dt) {
    if (!now) {
        held_ms = 0;
        return false;
    }
    held_ms += int(dt);
    if (!before) return true;
    if (held_ms < kRepeatDelayMs) return false;
    const int over = held_ms - kRepeatDelayMs;
    return over % kRepeatEveryMs < int(dt);
}

void Change(int row, int dir) {
    cfg::Values& v = cfg::Get();
    switch (row) {
        case kRowGamma:
            v.gamma = Clamp(v.gamma + 0.05f * float(dir), 0.50f, 3.00f);
            break;
        case kRowAura:
            v.aura = dir > 0;
            break;
        case kRowGyro:
            v.gyro = dir > 0;
            break;
        case kRowGyroSens:
            v.gyro_sens = std::clamp(v.gyro_sens + dir, 1, 10);
            break;
        case kRowResFloor:
            v.res_floor = Clamp(v.res_floor + 0.05f * float(dir), 0.40f, 1.00f);
            break;
        case kRowVerbose:
            v.verbose = dir > 0;
            break;
        default:
            return;
    }
    cfg::Touch();
    g_state.dirty_ms = 1;
}

}  // namespace

State& Get() { return g_state; }

// The title's options screen, found the way the PC build's menu code does: the HUD object holds a UI manager
// (hud+0xB0), the manager keeps a stack of screens (top index at +0x1A4, the screens at +0x1A8), and each screen
// carries its name as text at +0x8. The options screen's name contains "Option".
bool GameOptionsOpen() {
    uint32_t hud = 0;
    if (!mem::TryRead(0x005CCB90u, &hud, 4) || !hud) return false;
    const uint64_t mgr = uint64_t(hud) + 0xB0u;
    uint32_t busy = 0, live = 0;
    if (!mem::TryRead(mgr + 0x10u, &busy, 4) || busy != 0) return false;
    if (!mem::TryRead(mgr + 0x14u, &live, 4) || live == 0) return false;
    uint32_t top_index = 0;
    if (!mem::TryRead(mgr + 0x1A4u, &top_index, 4) || top_index >= 16) return false;
    uint32_t screen = 0;
    if (!mem::TryRead(mgr + 0x1A8u + uint64_t(top_index) * 4u, &screen, 4) || !screen) return false;
    char name[64] = {};
    for (int i = 0; i < 63; i++) {
        uint8_t c = 0;
        if (!mem::TryRead(uint64_t(screen) + 0x8u + uint64_t(i), &c, 1)) return false;
        if (c == 0 || c < 0x20 || c >= 0x7F) break;
        name[i] = char(c);
    }
    return std::strstr(name, "Option") != nullptr;
}

bool Update(const Input& in, uint32_t dt_ms) {
    static int up_ms = 0, down_ms = 0, left_ms = 0, right_ms = 0;
    const bool up = Press(in.up, g_prev.up, up_ms, dt_ms);
    const bool down = Press(in.down, g_prev.down, down_ms, dt_ms);
    const bool left = Press(in.left, g_prev.left, left_ms, dt_ms);
    const bool right = Press(in.right, g_prev.right, right_ms, dt_ms);
    const bool confirm = in.confirm && !g_prev.confirm;
    const bool back = in.back && !g_prev.back;
    g_prev = in;

    // offered from the title's own options screen, so it is one press away from where the settings belong
    if (in.open_request && !g_state.open) {
        g_state.open = true;
        g_state.repeat_ms = 0;
        LOGI("menu: open");
    }

    if (g_state.open) {
        if (up) g_state.cursor = (g_state.cursor + kRowCount - 1) % kRowCount;
        if (down) g_state.cursor = (g_state.cursor + 1) % kRowCount;
        if (left) Change(g_state.cursor, -1);
        if (right) Change(g_state.cursor, +1);
        if (confirm || back) {
            g_state.open = false;
            cfg::Save();
        }
    }

    // a slider left alone for a moment is written out, so a value survives a restart even if the overlay is left open
    if (g_state.dirty_ms > 0) {
        g_state.dirty_ms += int(dt_ms);
        if (g_state.dirty_ms >= kSettleMs) {
            cfg::Save();
            g_state.dirty_ms = 0;
        }
    }
    return g_state.open;
}

const char* Label(int row) {
    switch (row) {
        case kRowGamma: return "GAMMA";
        case kRowAura: return "TELEKINESIS AURA";
        case kRowGyro: return "GYRO AIMING";
        case kRowGyroSens: return "GYRO SENSITIVITY";
        case kRowResFloor: return "RESOLUTION FLOOR";
        case kRowVerbose: return "DIAGNOSTIC LOG";
        default: return "";
    }
}

void Value(int row, char* out, size_t size) {
    const cfg::Values& v = cfg::Get();
    switch (row) {
        case kRowGamma: std::snprintf(out, size, "%.2f", double(v.gamma)); break;
        case kRowAura: std::snprintf(out, size, "%s", v.aura ? "ON" : "OFF"); break;
        case kRowGyro: std::snprintf(out, size, "%s", v.gyro ? "ON" : "OFF"); break;
        case kRowGyroSens: std::snprintf(out, size, "%d", v.gyro_sens); break;
        case kRowResFloor: std::snprintf(out, size, "%.2f", double(v.res_floor)); break;
        case kRowVerbose: std::snprintf(out, size, "%s", v.verbose ? "ON" : "OFF"); break;
        default: out[0] = 0; break;
    }
}

bool Adjustable(int row) { return row != kRowAura && row != kRowGyro && row != kRowVerbose; }

}  // namespace menu

// Controllers on Horizon, read into the runtime's Xbox pad report.
// Port 0 is the handheld Joy-Cons or player 1's controller. Buttons keep their labels, as on the Xbox:
//   A B X Y -> A B X Y, R -> black, L -> white, ZL/ZR -> left/right trigger (full press)
//   + -> START, - -> BACK, stick clicks -> left/right thumb, d-pad -> d-pad
// Telekinesis is the left trigger, which the title reads as pressure: ZL grabs and, while it is held, R raises the
// object and L lowers it (black and white are unused while lifting).
// The settings overlay is called with Y from the title's own menu screens, and while it is open the game sees a quiet pad.
// The gyroscope aims the right stick when the overlay's setting is on.
#include <switch.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

#include "core/input.h"
#include "core/log.h"
#include "kernel/memory.h"
#include "menu_switch.h"
#include "settings_switch.h"

namespace input {

namespace {

constexpr float kDeadZone = 0.12f;
constexpr uint64_t kReadIntervalNs = 1000000;  // 1 ms

// Telekinesis height. On the console the left trigger is analog and the lifted object floats as high as the trigger
// is pressed; a Switch trigger is a plain button, so the grab is ZL and, while it is held, the shoulders move the
// pressure the title reads: R higher, L lower. A new grab starts halfway up rather than at the top.
constexpr float kTkSweepPerSecond = 320.0f;  // the whole 0..255 range in about 0.8 s

// Gyro aiming: a rotation rate becomes a stick deflection. The game itself puts a dead zone and an acceleration curve
// on the right stick, so a small rate has to reach a fair part of the stick to move the camera at all: the curve below
// lifts what is just above the dead zone, and a full deflection comes from a small wrist turn at high sensitivity.
constexpr float kGyroFullScale = 0.55f;  // rad/s for a full deflection at sensitivity 1
constexpr float kGyroDeadZone = 0.010f;  // rad/s, so a resting console does not drift
constexpr float kGyroShape = 0.60f;      // below one, small rotations count for more

std::mutex g_lock;
bool g_init = false;
PadState g_pad;
Pad g_state;
uint64_t g_read_tick = 0;
uint64_t g_raw = 0;  // the console's buttons this sample, before the telekinesis remapping
uint8_t g_tk_pressure = 0x80;
uint64_t g_tk_tick = 0;

HidSixAxisSensorHandle g_six[3];
int g_six_n = 0;

void StartSensors() {
    const struct {
        HidNpadIdType id;
        HidNpadStyleTag style;
    } wanted[3] = {
        {HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld},
        {HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey},
        {HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual},
    };
    for (const auto& w : wanted) {
        HidSixAxisSensorHandle h{};
        if (R_SUCCEEDED(hidGetSixAxisSensorHandles(&h, 1, w.id, w.style)) && R_SUCCEEDED(hidStartSixAxisSensor(h)))
            g_six[g_six_n++] = h;
    }
    if (g_six_n) LOGI("input: gyro on %d sensor(s)", g_six_n);
}

// the angular velocity of the first sensor with a sample, rad/s
bool AngularVelocity(float& pitch, float& yaw) {
    for (int i = 0; i < g_six_n; i++) {
        HidSixAxisSensorState st{};
        if (!hidGetSixAxisSensorStates(g_six[i], &st, 1)) continue;
        pitch = st.angular_velocity.x;  // around the screen's horizontal axis: looking up and down
        yaw = st.angular_velocity.y;    // around the vertical axis: looking left and right
        return true;
    }
    return false;
}

void Stick(const HidAnalogStickState& s, int16_t& x, int16_t& y) {
    const float fx = float(s.x) / 32767.0f, fy = float(s.y) / 32767.0f;
    if (fx * fx + fy * fy < kDeadZone * kDeadZone) {
        x = y = 0;
        return;
    }
    x = int16_t(std::clamp<int32_t>(s.x, -32767, 32767));
    y = int16_t(std::clamp<int32_t>(s.y, -32767, 32767));  // HID's Y is up, as XInput's
}

Pad Read() {
    Pad out;
    padUpdate(&g_pad);
    out.connected = padIsConnected(&g_pad);
    if (!out.connected) return out;
    const u64 b = padGetButtons(&g_pad);
    g_raw = b;
    constexpr u64 kButtons[8] = {HidNpadButton_Up,   HidNpadButton_Down,  HidNpadButton_Left,    HidNpadButton_Right,
                                 HidNpadButton_Plus, HidNpadButton_Minus, HidNpadButton_StickL, HidNpadButton_StickR};
    for (int i = 0; i < 8; i++)
        if (b & kButtons[i]) out.buttons |= uint16_t(1u << i);
    constexpr u64 kAnalog[8] = {HidNpadButton_A, HidNpadButton_B, HidNpadButton_X,  HidNpadButton_Y,
                                HidNpadButton_R, HidNpadButton_L, HidNpadButton_ZL, HidNpadButton_ZR};
    for (int i = 0; i < 8; i++)
        if (b & kAnalog[i]) out.analog[i] = 0xFF;
    // the grab: ZL holds it, the shoulders set the height the analog trigger would have set on the console
    const uint64_t now = armGetSystemTick();
    if (b & HidNpadButton_ZL) {
        const float dir = ((b & HidNpadButton_R) ? 1.0f : 0.0f) - ((b & HidNpadButton_L) ? 1.0f : 0.0f);
        if (dir != 0.0f) {
            if (g_tk_tick) {
                const double dt = double(armTicksToNs(now - g_tk_tick)) / 1e9;
                g_tk_pressure = uint8_t(std::clamp(double(g_tk_pressure) + dir * kTkSweepPerSecond * dt, 0.0, 255.0));
            }
            g_tk_tick = now;
        } else {
            g_tk_tick = 0;  // a fresh press starts from the height it is at
        }
        out.analog[6] = g_tk_pressure;
        out.analog[4] = out.analog[5] = 0;  // R and L moved the object instead of firing black and white
    } else {
        g_tk_pressure = 0x80;
        g_tk_tick = 0;
    }
    Stick(padGetStickPos(&g_pad, 0), out.lx, out.ly);
    Stick(padGetStickPos(&g_pad, 1), out.rx, out.ry);
    // gyro, on top of what the stick asks for
    const cfg::Values& c = cfg::Get();
    if (c.gyro) {
        if (!g_six_n) StartSensors();
        float pitch = 0, yaw = 0;
        if (g_six_n && AngularVelocity(pitch, yaw)) {
            const float sens = 0.3f * float(std::clamp(c.gyro_sens, 1, 10));  // 0.3 .. 3.0
            const float span = kGyroFullScale / sens;                         // rad/s for the whole stick
            auto axis = [&](float rate) -> float {
                const float v = std::fabs(rate);
                if (v <= kGyroDeadZone) return 0.0f;
                const float t = std::clamp((v - kGyroDeadZone) / span, 0.0f, 1.0f);
                return std::pow(t, kGyroShape) * (rate < 0.0f ? -1.0f : 1.0f) * 32767.0f;
            };
            out.rx = int16_t(std::clamp(float(out.rx) - axis(yaw), -32767.0f, 32767.0f));
            out.ry = int16_t(std::clamp(float(out.ry) - axis(pitch), -32767.0f, 32767.0f));
        }
    }
    return out;
}

// All readers share one HID sample per millisecond.
void Update() {
    const uint64_t now = armGetSystemTick();
    uint32_t dt = 0;
    if (g_read_tick) {
        const uint64_t ns = armTicksToNs(now - g_read_tick);
        if (ns < kReadIntervalNs) return;
        dt = uint32_t(ns / 1000000);
    }
    g_read_tick = now;
    const bool was = g_state.connected;
    g_state = Read();
    if (g_state.connected != was)
        LOGI("input: controller 1 %s, styles %X", g_state.connected ? "connected" : "disconnected",
             unsigned(padGetStyleSet(&g_pad)));

    // the overlay takes the pad: it reads the console's own buttons, and while it is open the game gets a quiet one
    menu::Input in;
    in.up = (g_raw & HidNpadButton_Up) != 0;
    in.down = (g_raw & HidNpadButton_Down) != 0;
    in.left = (g_raw & HidNpadButton_Left) != 0;
    in.right = (g_raw & HidNpadButton_Right) != 0;
    in.confirm = (g_raw & HidNpadButton_A) != 0;
    in.back = (g_raw & HidNpadButton_B) != 0;
    // the title's own menus offer the overlay on Y, so it is one press away from its options screen
    in.open_request = (g_raw & HidNpadButton_Y) && menu::GameOptionsOpen();
    if (menu::Update(in, dt ? dt : 1)) {
        const bool connected = g_state.connected;
        g_state = Pad{};
        g_state.connected = connected;
    }
}

}  // namespace

void Init() {
    std::lock_guard lock(g_lock);
    if (g_init) return;
    g_init = true;
    cfg::Load();
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&g_pad);
    Update();
    LOGI("input: HID pad, %s", g_state.connected ? "connected" : "waiting for a controller");
}

Pad Poll(int port) {
    std::lock_guard lock(g_lock);
    if (!g_init || port != 0) return {};
    Update();
    return g_state;
}

uint16_t HeldOnAnyController() {
    std::lock_guard lock(g_lock);
    if (!g_init) return 0;
    Update();
    return uint16_t(g_state.analog[0] ? 0x1000 : 0) | uint16_t(g_state.analog[1] ? 0x2000 : 0) |
           uint16_t(g_state.analog[2] ? 0x4000 : 0) | uint16_t(g_state.analog[3] ? 0x8000 : 0);
}

void Rumble(int, uint16_t, uint16_t) {}

}  // namespace input

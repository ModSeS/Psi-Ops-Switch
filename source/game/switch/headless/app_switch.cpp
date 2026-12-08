// Psi-Ops Switch headless host: the app layer the SDK runtime expects, with no window and no settings UI.
// The game runs on the console's stock services; this file only answers the runtime's host questions.
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>

#include "app/app.h"

namespace app {

Settings& Get() {
    static Settings s;
    return s;
}

void Load() {}
void Save() {}
void LogSettings() {}
void LogSystem() {}
void ApplyDisplay() {}

Mode Desktop() { return {1280, 720}; }
Mode Output() { return {1280, 720}; }
float RenderScale(uint32_t) { return 1.0f; }

// The Switch display is 16:9 in handheld and docked alike. Reporting the console as widescreen (the Xbox video
// flags' 0x10000 bit) makes the title render an anamorphic 640x480 picture and lay its HUD out for 16:9; the
// renderer then presents it over the whole 1280x720 (1920x1080 docked) display instead of 4:3 with black bars.
bool Widescreen() { return true; }

std::filesystem::path ExeDir() {
    static const std::filesystem::path dir = "sdmc:/switch/psiops";
    return dir;
}

int Instance() { return 0; }
void* Window() { return nullptr; }

bool OpenSplash() { return false; }
void SplashFirstFrame() {}
void CloseSplash() {}
void OpenGameWindow(bool) {}
bool StartHandover() { return false; }
bool HandingOver() { return false; }
void FinishHandover() {}

std::recursive_mutex& UiLock() {
    static std::recursive_mutex m;
    return m;
}

// Present runs on the guest's D3D thread. Without a renderer nothing waits for vsync, so cap the guest at 60 Hz
// unless PSIOPS_UNLOCKED=1 asks for a throughput run.
void Pace() {
    static const bool unlocked = [] {
        const char* e = std::getenv("PSIOPS_UNLOCKED");
        return e && *e == '1';
    }();
    if (unlocked) return;
    using clock = std::chrono::steady_clock;
    static clock::time_point next = clock::now();
    next += std::chrono::microseconds(16667);
    const auto now = clock::now();
    if (next < now - std::chrono::milliseconds(50)) next = now;
    std::this_thread::sleep_until(next);
}

const GameInfo kGame = {
    /*title*/ L"Psi-Ops: The Mindgate Conspiracy",
    /*short_title*/ L"Psi-Ops",
    /*name*/ L"PsiOps",
    /*log*/ "psiops",
    /*settings*/ "psiops.toml",
    /*splash*/ L"",
    /*missing*/ L"Game files not found in sdmc:/switch/psiops",
    /*images*/ {{"default.xbe", "PsiOps"}},
    /*options*/ {},
    /*load*/ nullptr,
    /*save*/ nullptr,
    /*init*/ nullptr,
    /*loaded*/ nullptr,
    /*window*/ nullptr,
    /*message*/ nullptr,
    /*ui*/ nullptr,
    /*pad*/ nullptr,
    /*rumble*/ nullptr,
};

}  // namespace app

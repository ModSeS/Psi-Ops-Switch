// Psi-Ops: The Mindgate Conspiracy, Russian Xbox release, statically recompiled for Horizon.
//
// sdmc:/switch/psiops/default.xbe and the rest of the disc as a folder, or the whole disc as game.iso beside them
// (the faster path: 2.9 GB not duplicated). Logs go to sdmc:/switch/psiops/logs and over nxlink.
#include <netinet/in.h>
#include <switch.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

#include "app/app.h"
#include "settings_switch.h"
#include "switch_legal.h"
#include "core/input.h"
#include "core/log.h"
#include "image_symbols.h"
#include "kernel/disc.h"
#include "kernel/kernel.h"

namespace {

constexpr const char* kRoot = "sdmc:/switch/psiops";
namespace fs = std::filesystem;

// The ISO is optional: with default.xbe plus the extracted disc tree the folder is also enough.
std::unique_ptr<kernel::Disc> MountIsoIfPresent() {
    for (const char* name : {"game.iso", "psiops.iso", "psiops-ru.iso"}) {
        fs::path path = fs::path(kRoot) / name;
        std::error_code ec;
        if (!fs::is_regular_file(path, ec)) continue;
        auto disc = std::make_unique<kernel::Disc>();
        std::string error;
        if (!disc->Open(path, error)) {
            LOGE("boot: %s: %s", path.string().c_str(), error.c_str());
            continue;
        }
        LOGI("boot: disc image %s", path.string().c_str());
        return disc;
    }
    return nullptr;
}

std::vector<uint8_t> LoadXbe() {
    std::vector<uint8_t> xbe;
    std::error_code ec;
    fs::path path = fs::path(kRoot) / IMAGE_XBE;
    if (fs::is_regular_file(path, ec)) {
        // one read: an ifstream is a request per KB through the fs service
        FILE* f = std::fopen(path.string().c_str(), "rb");
        if (f) {
            std::setvbuf(f, nullptr, _IONBF, 0);
            struct stat st {};
            if (fstat(fileno(f), &st) == 0 && st.st_size > 0) {
                xbe.resize(size_t(st.st_size));
                xbe.resize(std::fread(xbe.data(), 1, xbe.size(), f));
            }
            std::fclose(f);
        }
    }
    if (xbe.empty())
        if (const kernel::Disc* disc = kernel::MountedDisc()) disc->Load(IMAGE_XBE, xbe);
    return xbe;
}

}  // namespace

extern "C" {

bool g_sockets = false;

// switch/headless/crash.cpp: the file a fatal fault appends its report to
void CrashLogInit(const char* path);

void userAppInit(void) {
    if (__nxlink_host.s_addr && R_SUCCEEDED(socketInitializeDefault())) {
        g_sockets = true;
        if (nxlinkStdio() >= 0) return;
    }
    consoleDebugInit(debugDevice_SVC);
}

void userAppExit(void) {
    if (g_sockets) socketExit();
}

}

int main(int argc, char** argv) {
    std::set_terminate([] {
        try {
            if (auto e = std::current_exception()) std::rethrow_exception(e);
            LOGE("terminate: no exception");
        } catch (const std::exception& e) {
            LOGE("terminate: %s", e.what());
        } catch (...) {
            LOGE("terminate: an exception of another type");
        }
        logx::Flush();
        std::_Exit(3);
    });
    for (int i = 1; i < argc; i++)
        if (std::strchr(argv[i], '=')) putenv(argv[i]);

    std::error_code ec;
    fs::create_directories(kRoot, ec);
    chdir(kRoot);

    logx::Init((app::ExeDir() / "logs").string(), app::kGame.log);
    CrashLogInit("sdmc:/switch/psiops/logs/crash.log");
    legal::Init();  // the port's own credits over the title's legal film
    LOGI("psiops: headless Switch build, log %s", g_sockets ? "over nxlink" : "to the debug output");

    if (auto disc = MountIsoIfPresent()) kernel::MountDisc(std::move(disc));
    input::Init();
    app::Load();
    if (app::kGame.init) app::kGame.init();
    if (app::kGame.window) app::kGame.window(nullptr);

    std::vector<uint8_t> xbe = LoadXbe();
    if (xbe.empty()) {
        LOGE("no %s in %s and no readable disc image", IMAGE_XBE, kRoot);
        logx::Flush();
        return 1;
    }
    LOGI("psiops: xbe %zu bytes", xbe.size());
    if (!kernel::Boot(std::move(xbe), IMAGE_XBE, kRoot, (app::ExeDir() / "hdd").string())) {
        logx::Flush();
        return 1;
    }

    // A stalled title is silent: with the settings asking for a verbose log, its live threads are reported every five
    // seconds so the log shows which wait holds it
    if (cfg::Get().verbose) {
        std::thread([] {
            kernel::PlaceHostThread("watchdog");
            LOGI("watchdog: thread started");
            for (;;) {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                kernel::LogThreadStates();
                logx::Flush();
            }
        }).detach();
    }

    const char* run = std::getenv("PSIOPS_RUN_SECONDS");
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(run ? std::max(1, std::atoi(run)) : 0);
    auto next_flush = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    while (appletMainLoop()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        if (std::chrono::steady_clock::now() >= next_flush) {
            logx::Flush();
            next_flush = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        }
        if (run && std::chrono::steady_clock::now() >= end) {
            LOGI("psiops: PSIOPS_RUN_SECONDS reached");
            logx::Flush();
            std::_Exit(0);
        }
    }
    LOGI("psiops: exit requested");
    logx::Flush();
    std::_Exit(0);
}

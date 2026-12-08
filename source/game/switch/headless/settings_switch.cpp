#include "settings_switch.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cfg {

namespace {

constexpr const char* kPath = "sdmc:/switch/psiops/psiops.toml";

Values g_values;
bool g_loaded = false;
unsigned g_generation = 1;  // 1: never applied, so the first frame picks the file's values up

// "key = value" on its own line, the leading spaces allowed, the value read as text
bool Line(const char* line, const char* key, const char** value) {
    const char* p = line;
    while (*p == ' ' || *p == '\t') p++;
    const size_t n = std::strlen(key);
    if (std::strncmp(p, key, n) != 0) return false;
    p += n;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '=') return false;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    *value = p;
    return true;
}

float Number(const char* value, float fallback) {
    char* end = nullptr;
    const double v = std::strtod(value, &end);
    return end == value ? fallback : float(v);
}

bool Flag(const char* value, bool fallback) {
    if (!*value) return fallback;
    if (*value == '1' || *value == 't' || *value == 'T' || *value == 'y' || *value == 'Y') return true;
    if (*value == '0' || *value == 'f' || *value == 'F' || *value == 'n' || *value == 'N') return false;
    return fallback;
}

}  // namespace

Values& Get() { return g_values; }

unsigned Generation() { return g_generation; }

void Touch() { g_generation++; }

void Load() {
    if (g_loaded) return;
    g_loaded = true;
    FILE* f = std::fopen(kPath, "r");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        const char* v = nullptr;
        if (Line(line, "gamma", &v)) {
            const float x = Number(v, g_values.gamma);
            if (x >= 0.5f && x <= 3.0f) g_values.gamma = x;
        } else if (Line(line, "aura", &v)) {
            g_values.aura = Flag(v, g_values.aura);
        } else if (Line(line, "gyro", &v)) {
            g_values.gyro = Flag(v, g_values.gyro);
        } else if (Line(line, "gyro_sens", &v)) {
            const float x = Number(v, float(g_values.gyro_sens));
            if (x >= 1.0f && x <= 10.0f) g_values.gyro_sens = int(x + 0.5f);
        } else if (Line(line, "resolution_floor", &v)) {
            const float x = Number(v, g_values.res_floor);
            if (x >= 0.4f && x <= 1.0f) g_values.res_floor = x;
        } else if (Line(line, "gpu_target", &v)) {
            const float x = Number(v, g_values.gpu_target);
            if (x >= 8.0f && x <= 20.0f) g_values.gpu_target = x;
        } else if (Line(line, "verbose", &v)) {
            g_values.verbose = Flag(v, g_values.verbose);
        } else if (Line(line, "aniso", &v)) {
            const float x = Number(v, float(g_values.aniso));
            if (x >= 1.0f && x <= 16.0f) g_values.aniso = int(x + 0.5f);
        }
    }
    std::fclose(f);
    Touch();
}

void Save() {
    FILE* f = std::fopen(kPath, "w");
    if (!f) return;
    std::fprintf(f,
                 "# Psi-Ops on the Switch. Written by the in-game menu (hold L + R + ZL + ZR).\n"
                 "# Restart the game after editing this by hand.\n"
                 "\n"
                 "# output brightness: 1.0 is the console's own look, above 1 brightens\n"
                 "gamma = %.2f\n"
                 "\n"
                 "# the glow of a telekinetically held object: off is 10 to 30 ms a frame faster\n"
                 "aura = %d\n"
                 "\n"
                 "# the right stick follows the console's rotation\n"
                 "gyro = %d\n"
                 "gyro_sens = %d\n"
                 "\n"
                 "# how far the picture may shrink when the GPU cannot hold the budget, and the budget in ms\n"
                 "resolution_floor = %.2f\n"
                 "gpu_target = %.1f\n"
                 "aniso = %d\n"
                 "\n"
                 "# per-frame performance report and thread dumps in the log\n"
                 "verbose = %d\n",
                 double(g_values.gamma), g_values.aura ? 1 : 0, g_values.gyro ? 1 : 0, g_values.gyro_sens,
                 double(g_values.res_floor), double(g_values.gpu_target), g_values.aniso,
                 g_values.verbose ? 1 : 0);
    std::fclose(f);
    Touch();
}

}  // namespace cfg

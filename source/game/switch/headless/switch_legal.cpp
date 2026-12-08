#include "switch_legal.h"

#include <cstdio>
#include <cstring>

#include "core/log.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

namespace legal {

namespace {

constexpr const char* kPath = "sdmc:/switch/psiops/legal.txt";

// what the file holds when the port has to make one: the credits the film itself shows, ready to be edited
constexpr const char* kTemplate =
    "PSI-OPS: ВРАТА РАЗУМА\n"
    "\n"
    "Midway Amusement Games ©, 2004\n"
    "«Вектор» ©, 2004 — локализация\n"
    "«Новый Диск» ©, 2005 — озвучка\n"
    "ModSeS ©, 2026 — порт под Nintendo Switch\n"
    "\n"
    "Композиция «With me mind» — Cold, продюсер Говард Бенсон\n";

std::vector<std::string> g_lines;
bool g_loaded = false;
bool g_legal_movie = false;  // the last movie the title opened is the legal one

bool EndsWithIgnoreCase(const char* s, const char* tail) {
    const size_t n = std::strlen(s), m = std::strlen(tail);
    if (n < m) return false;
    for (size_t i = 0; i < m; i++) {
        char a = s[n - m + i], b = tail[i];
        if (a >= 'A' && a <= 'Z') a = char(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = char(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

// every file the title opens passes here: the legal movie turns the panel on, any other movie turns it off
void NoteOpen(const char* name) {
    if (!name) return;
    if (EndsWithIgnoreCase(name, "legal.sfd")) g_legal_movie = true;
    else if (EndsWithIgnoreCase(name, ".sfd")) g_legal_movie = false;
}

void Load() {
    if (g_loaded) return;
    g_loaded = true;
    g_lines.clear();
    FILE* f = std::fopen(kPath, "r");
    if (!f) {
        // nothing there yet: leave a copy of the film's own credits so there is something to edit
        if (FILE* w = std::fopen(kPath, "w")) {
            std::fputs(kTemplate, w);
            std::fclose(w);
            LOGI("legal: wrote a template to %s", kPath);
        }
        f = std::fopen(kPath, "r");
        if (!f) return;
    }
    char line[512];
    bool migrated = false;
    while (std::fgets(line, sizeof(line), f)) {
        size_t n = std::strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        // an earlier build wrote its own author line: keep the file's own edits and only swap that line
        if (std::strstr(line, "Smith1395")) {
            g_lines.emplace_back("ModSeS ©, 2026 — порт под Nintendo Switch");
            migrated = true;
            continue;
        }
        g_lines.emplace_back(line);
    }
    std::fclose(f);
    if (migrated) {
        FILE* w = std::fopen(kPath, "w");
        if (w) {
            for (const std::string& l : g_lines) std::fprintf(w, "%s\n", l.c_str());
            std::fclose(w);
            LOGI("legal: replaced the old author line in %s", kPath);
        }
    }
    LOGI("legal: %zu line(s) from %s", g_lines.size(), kPath);
}

}  // namespace

void Init() {
    kernel::g_on_open = &NoteOpen;
    kernel::g_on_disc_open = &NoteOpen;  // films come from the disc image
    Load();
}

const std::vector<std::string>& Lines() { return g_lines; }

bool Active() {
    if (!g_legal_movie || g_lines.empty()) return false;
    // the film player's own flags, as the PC build reads them: a film is up between them
    uint32_t playing = 0, done = 1;
    if (!mem::TryRead(0x005C4198u, &playing, 4) || !mem::TryRead(0x005C4250u, &done, 4)) return false;
    const bool up = playing != 0 && done == 0;
    if (up) LOG_FIRST(2, "legal: credits over the legal film");
    return up;
}

}  // namespace legal

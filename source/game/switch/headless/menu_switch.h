// The in-game settings overlay: what the pad does while it is open, and what the renderer draws.
// Input comes in as plain intents, so this stays free of Switch specifics (switch_input.cpp reads the console's
// buttons, including the L + R + ZL + ZR combination that opens it).
#pragma once

#include <cstddef>
#include <cstdint>

namespace menu {

enum Row : int {
    kRowGamma = 0,
    kRowAura,
    kRowGyro,
    kRowGyroSens,
    kRowResFloor,
    kRowVerbose,
    kRowCount,
};

struct Input {
    bool up = false, down = false, left = false, right = false;
    bool confirm = false, back = false;
    bool open_request = false;  // a single button, offered while the title's own menus are up
};

struct State {
    bool open = false;
    int cursor = kRowGamma;
    int repeat_ms = 0;  // how long a direction has been held, for the repeat
    int dirty_ms = 0;   // since the last edit, so a slider settles before the file is written
};

State& Get();

// Reads the intents, edits cfg::Get() and the file; returns true while the overlay holds the screen, in which case
// the game must see a neutral pad.
bool Update(const Input& in, uint32_t dt_ms);

// whether the title's options screen is the one on top: read from its UI stack, where the screen's own name is kept
bool GameOptionsOpen();

// For the renderer: a row's caption, its value, and whether left/right change it
const char* Label(int row);
void Value(int row, char* out, size_t size);
bool Adjustable(int row);

}  // namespace menu

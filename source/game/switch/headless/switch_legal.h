// The port's own text for the title's legal movie: the film is pre-rendered, so the credits it shows cannot be
// edited, but the port can cover them with a panel of its own text, read from sdmc:/switch/psiops/legal.txt.
#pragma once

#include <string>
#include <vector>

namespace legal {

void Init();  // watches the title's file opens, loads the text (and writes a template when there is none)

const std::vector<std::string>& Lines();

// the legal movie is the one playing right now, and there is text to show
bool Active();

}  // namespace legal

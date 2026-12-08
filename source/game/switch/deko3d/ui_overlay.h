// The overlay's geometry: a panel, a row per setting with its value, and the selection bar, as one triangle list the
// renderer uploads and draws with the font atlas. Positions come out in display pixels.
#pragma once

#include <cstdint>
#include <vector>

namespace ui {

constexpr uint32_t kVertexFloats = 8;  // x, y, u, v, r, g, b, a
constexpr uint32_t kMaxVertices = 4096;

// Appends the overlay for the current menu state; returns the vertices added.
uint32_t Build(std::vector<float>& verts, uint32_t disp_w, uint32_t disp_h);

// Appends the one-line hint shown while the title's own menu is on screen; returns the vertices added.
uint32_t BuildHint(std::vector<float>& verts, uint32_t disp_w, uint32_t disp_h);

// Appends the port's credits over the title's legal movie, inside the picture rectangle the film is drawn in.
uint32_t BuildLegalText(std::vector<float>& verts, float pic_x, float pic_y, float pic_w, float pic_h);

}  // namespace ui

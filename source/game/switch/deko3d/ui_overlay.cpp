#include "ui_overlay.h"

#include <cstdio>
#include <cstring>

#include "menu_switch.h"
#include "switch_legal.h"
#include "settings_switch.h"
#include "ui_font.h"

namespace ui {

namespace {

// the overlay is laid out in a 960x540 space and scaled to whatever the display is
constexpr float kSpaceW = 960.0f, kSpaceH = 540.0f;
constexpr float kPanelX0 = 180.0f, kPanelX1 = 780.0f;
constexpr float kHeaderH = 46.0f, kRowH = 34.0f, kFooterH = 42.0f;

struct Rgba {
    float r, g, b, a;
};

constexpr Rgba kPanel{0.045f, 0.055f, 0.075f, 0.90f};
constexpr Rgba kBorder{0.30f, 0.42f, 0.62f, 0.95f};
constexpr Rgba kTitle{0.98f, 0.98f, 1.00f, 1.0f};
constexpr Rgba kLabel{0.72f, 0.76f, 0.84f, 1.0f};
constexpr Rgba kValue{1.00f, 1.00f, 1.00f, 1.0f};
constexpr Rgba kSelected{0.22f, 0.44f, 0.86f, 0.55f};
constexpr Rgba kAccent{0.62f, 0.82f, 1.00f, 1.0f};
constexpr Rgba kHint{0.55f, 0.60f, 0.70f, 1.0f};

// one UTF-8 code point, the pointer moved past it: the labels carry ASCII and a few multi-byte punctuation marks
static uint32_t Utf8Next(const uint8_t*& p) {
    const uint32_t b0 = *p++;
    if (b0 < 0x80) return b0;
    if ((b0 & 0xE0) == 0xC0) return ((b0 & 0x1F) << 6) | (*p++ & 0x3F);
    if ((b0 & 0xF0) == 0xE0) {
        const uint32_t cp = ((b0 & 0x0F) << 12) | ((uint32_t(p[0]) & 0x3F) << 6) | (uint32_t(p[1]) & 0x3F);
        p += 2;
        return cp;
    }
    if ((b0 & 0xF8) == 0xF0) {
        const uint32_t cp = ((b0 & 0x07) << 18) | ((uint32_t(p[0]) & 0x3F) << 12) | ((uint32_t(p[1]) & 0x3F) << 6) |
                            (uint32_t(p[2]) & 0x3F);
        p += 3;
        return cp;
    }
    return b0;
}

class List {
public:
    List(std::vector<float>& v, float sx, float sy, float ox = 0.0f, float oy = 0.0f)
        : v_(v), sx_(sx), sy_(sy), ox_(ox), oy_(oy) {}

    void Quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, Rgba c) {
        if (v_.size() + 6 * kVertexFloats > kMaxVertices * kVertexFloats) return;
        const float x1 = x + w, y1 = y + h;
        const float px[4] = {x, x1, x1, x}, py[4] = {y, y, y1, y1};
        const float pu[4] = {u0, u1, u1, u0}, pv[4] = {v0, v0, v1, v1};
        const int order[6] = {0, 1, 2, 0, 2, 3};
        for (int i = 0; i < 6; i++) {
            const int k = order[i];
            v_.push_back(px[k] * sx_ + ox_);
            v_.push_back(py[k] * sy_ + oy_);
            v_.push_back(pu[k]);
            v_.push_back(pv[k]);
            v_.push_back(c.r);
            v_.push_back(c.g);
            v_.push_back(c.b);
            v_.push_back(c.a);
        }
    }

    // a solid rectangle, through the atlas' fully covered cell
    void Rect(float x, float y, float w, float h, Rgba c) {
        const float u = (float(kFontSolidCell % kFontCols) + 0.5f) * float(kFontCellW) / float(kFontAtlasW);
        const float v = (float(kFontSolidCell / kFontCols) + 0.5f) * float(kFontCellH) / float(kFontAtlasH);
        Quad(x, y, w, h, u, v, u, v, c);
    }

    void Text(float x, float y, const char* utf8, Rgba c) {
        const float du = float(kFontCellW) / float(kFontAtlasW);
        const float dv = float(kFontCellH) / float(kFontAtlasH);
        for (const uint8_t* p = reinterpret_cast<const uint8_t*>(utf8); *p;) {
            const uint32_t cp = Utf8Next(p);
            const int cell = FontGlyph(cp);
            if (cell < 0) {
                x += kFontCellW;
                continue;
            }
            const float u0 = float(cell % kFontCols) * du;
            const float v0 = float(cell / kFontCols) * dv;
            Quad(x, y, float(kFontCellW), float(kFontCellH), u0, v0, u0 + du, v0 + dv, c);
            x += kFontCellW;
        }
    }

    // the port's logo, square, from the same texture
    void Logo(float x, float y, float size, Rgba c) {
        Quad(x, y, size, size, kLogoU0, kLogoV0, kLogoU1, kLogoV1, c);
    }

    float TextWidth(const char* utf8) const {
        float n = 0;
        for (const uint8_t* p = reinterpret_cast<const uint8_t*>(utf8); *p;) {
            Utf8Next(p);
            n += kFontCellW;
        }
        return n;
    }

private:
    std::vector<float>& v_;
    float sx_, sy_, ox_, oy_;
};

}  // namespace

uint32_t Build(std::vector<float>& verts, uint32_t disp_w, uint32_t disp_h) {
    const menu::State& st = menu::Get();
    if (!st.open) return 0;
    const uint32_t before = uint32_t(verts.size() / kVertexFloats);
    const float scale = float(disp_w) / kSpaceW;
    List l(verts, scale, scale);

    const float content = kHeaderH + kRowH * float(menu::kRowCount) + kFooterH;
    const float y0 = (kSpaceH - content) * 0.5f, y1 = y0 + content;

    // the panel, its border, then a bar behind the row the cursor is on
    l.Rect(kPanelX0, y0, kPanelX1 - kPanelX0, content, kPanel);
    l.Rect(kPanelX0, y0, kPanelX1 - kPanelX0, 1.5f, kBorder);
    l.Rect(kPanelX0, y1 - 1.5f, kPanelX1 - kPanelX0, 1.5f, kBorder);
    l.Rect(kPanelX0, y0, 1.5f, content, kBorder);
    l.Rect(kPanelX1 - 1.5f, y0, 1.5f, content, kBorder);
    l.Rect(kPanelX0 + 12.0f, y0 + kHeaderH + kRowH * float(st.cursor) + 2.0f, kPanelX1 - kPanelX0 - 24.0f, kRowH - 4.0f,
           kSelected);

    l.Text(kPanelX0 + 22.0f, y0 + 12.0f, "PORT SETTINGS", kTitle);

    char value[32];
    for (int i = 0; i < menu::kRowCount; i++) {
        const float y = y0 + kHeaderH + kRowH * float(i) + 6.0f;
        const bool on = i == st.cursor;
        l.Text(kPanelX0 + 30.0f, y, menu::Label(i), on ? kAccent : kLabel);
        menu::Value(i, value, sizeof(value));
        char shown[48];
        if (menu::Adjustable(i)) std::snprintf(shown, sizeof(shown), "< %s >", value);
        else std::snprintf(shown, sizeof(shown), "[ %s ]", value);
        l.Text(kPanelX1 - 30.0f - l.TextWidth(shown), y, shown, on ? kValue : kLabel);
    }

    l.Text(kPanelX0 + 22.0f, y1 - kFooterH + 12.0f, "A/B - CLOSE", kHint);
    return uint32_t(verts.size() / kVertexFloats) - before;
}

// one line at the bottom of the screen while the title's own menu is up: the overlay is one press away from it
uint32_t BuildHint(std::vector<float>& verts, uint32_t disp_w, uint32_t disp_h) {
    const uint32_t before = uint32_t(verts.size() / kVertexFloats);
    List l(verts, float(disp_w) / kSpaceW, float(disp_h) / kSpaceH);
    (void)disp_h;
    const char* text = "Y - PORT SETTINGS";
    const float w = l.TextWidth(text) + 28.0f, h = 26.0f;
    const float x = (kSpaceW - w) * 0.5f, y = kSpaceH - h - 14.0f;
    l.Rect(x, y, w, h, kPanel);
    l.Rect(x, y, w, 1.5f, kBorder);
    l.Text(x + 14.0f, y + 3.0f, text, kAccent);
    return uint32_t(verts.size() / kVertexFloats) - before;
}

// The port's credits over the title's legal movie. The film is pre-rendered, so its own text cannot be edited: a black
// panel covers the lower part of the picture, where that text sits, and the lines from legal.txt are drawn there. The
// panel works in the picture's own 640x480 space, so the text keeps the film's proportions at any display size.
uint32_t BuildLegalText(std::vector<float>& verts, float pic_x, float pic_y, float pic_w, float pic_h) {
    const uint32_t before = uint32_t(verts.size() / kVertexFloats);
    const std::vector<std::string>& lines = legal::Lines();
    if (lines.empty() || pic_w <= 0 || pic_h <= 0) return 0;
    List l(verts, pic_w / 640.0f, pic_h / 480.0f, pic_x, pic_y);

    // the film's credits start about a fifth of the way down; everything below is covered
    const float cover_y = 480.0f * 0.17f;
    l.Rect(0.0f, cover_y, 640.0f, 480.0f - cover_y, Rgba{0.0f, 0.0f, 0.0f, 1.0f});

    // a line wider than the picture is broken at its spaces, so nothing runs off the panel
    const float max_w = 640.0f - 20.0f;
    std::vector<std::string> shown;
    shown.reserve(lines.size() + 4);
    for (const std::string& line : lines) {
        if (line.empty()) {
            shown.emplace_back();
            continue;
        }
        std::string cur;
        size_t i = 0;
        while (i < line.size()) {
            size_t j = line.find(' ', i);
            if (j == std::string::npos) j = line.size();
            const std::string word = line.substr(i, j - i);
            const std::string next = cur.empty() ? word : cur + " " + word;
            if (!cur.empty() && l.TextWidth(next.c_str()) > max_w) {
                shown.push_back(cur);
                cur = word;
            } else {
                cur = next;
            }
            i = j;
            while (i < line.size() && line[i] == ' ') i++;
        }
        if (!cur.empty()) shown.push_back(cur);
    }

    // the port's logo sits right above the lines, and the pair is centred in the panel
    const float logo = 72.0f;
    const float line_h = 21.0f;
    const float gap = 4.0f;
    const float total = float(shown.size()) * line_h;
    const float block = logo + gap + total;
    float top = cover_y + (480.0f - cover_y - block) * 0.5f;
    if (top < cover_y + 4.0f) top = cover_y + 4.0f;
    l.Logo((640.0f - logo) * 0.5f, top, logo, Rgba{0.91f, 0.0f, 0.0f, 1.0f});

    float y = top + logo + gap;
    for (const std::string& line : shown) {
        if (!line.empty()) {
            const float w = l.TextWidth(line.c_str());
            l.Text((640.0f - w) * 0.5f, y, line.c_str(), line[0] == 'P' ? kTitle : kValue);
        }
        y += line_h;
    }
    return uint32_t(verts.size() / kVertexFloats) - before;
}

}  // namespace ui

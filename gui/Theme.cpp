// Theme.cpp - fonts, shapes and small widgets in SOAR's visual style.
#include "Theme.h"

#include <cmath>
#include <cstddef>

namespace ui {

namespace {

// ---- fonts ----------------------------------------------------------------

constexpr int kSizes[] = {11, 12, 13, 14, 15, 16, 17, 18, 20, 24, 30};
constexpr int kSizeCount = static_cast<int>(sizeof(kSizes) / sizeof(kSizes[0]));
constexpr int kFaceCount = 4;

struct FontSlot {
    Font font{};
    bool loaded = false;
};

FontSlot gFonts[kFaceCount][kSizeCount];
bool gSystemFont = false;
bool gWantHand = false;

const char* faceFile(Face face) {
    switch (face) {
        case Face::Regular: return "segoeui.ttf";
        case Face::Semibold: return "seguisb.ttf";
        case Face::Bold: return "segoeuib.ttf";
        case Face::Mono: return "consola.ttf";
    }
    return "segoeui.ttf";
}

// Windows keeps its fonts in C:\Windows\Fonts. Under WSL the same folder is
// /mnt/c/Windows/Fonts. If neither exists, the built-in font is used.
std::string findFontFile(Face face) {
    const char* folders[] = {"C:/Windows/Fonts/", "/mnt/c/Windows/Fonts/"};
    for (const char* folder : folders) {
        std::string path = std::string(folder) + faceFile(face);
        if (FileExists(path.c_str())) return path;
    }
    return "";
}

int sizeIndex(float size) {
    int best = 0;
    float bestGap = 1e9f;
    for (int i = 0; i < kSizeCount; ++i) {
        float gap = std::fabs(static_cast<float>(kSizes[i]) - size);
        if (gap < bestGap) {
            bestGap = gap;
            best = i;
        }
    }
    return best;
}

const Font* fontFor(Face face, float size) {
    if (!gSystemFont) return nullptr;
    FontSlot& slot = gFonts[static_cast<int>(face)][sizeIndex(size)];
    return slot.loaded ? &slot.font : nullptr;
}

float roundness(Rectangle r, float radius) {
    float shortSide = r.width < r.height ? r.width : r.height;
    if (shortSide <= 0.0f) return 0.0f;
    float value = 2.0f * radius / shortSide;
    return value > 1.0f ? 1.0f : value;
}

Color lerp(Color a, Color b, float t) {
    auto mix = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return Color{mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a)};
}

// SOAR's brand gradient: cyan, pink, warm yellow.
Color brandAt(float t) {
    const Color cyan{111, 211, 238, 255}, pink{246, 169, 198, 255}, yellow{255, 217, 121, 255};
    if (t < 0.52f) return lerp(cyan, pink, t / 0.52f);
    return lerp(pink, yellow, (t - 0.52f) / 0.48f);
}

bool hovered(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }

}  // namespace

Pair agentColors(int agent) {
    static const Pair pairs[] = {
        {Color{147, 56, 26, 255}, Color{253, 238, 230, 255}},   // warm (SOAR agent 1)
        {Color{7, 94, 82, 255}, Color{223, 245, 239, 255}},     // teal (SOAR agent 2)
        {Color{31, 95, 191, 255}, Color{233, 242, 254, 255}},   // blue
        {Color{91, 48, 192, 255}, Color{241, 235, 254, 255}},   // violet
        {Color{77, 85, 115, 255}, Color{238, 240, 247, 255}},   // slate
    };
    const int n = static_cast<int>(sizeof(pairs) / sizeof(pairs[0]));
    return pairs[(agent % n + n) % n];
}

void loadFonts() {
    // ASCII plus the few symbols the window uses.
    int codepoints[95 + 4];
    int count = 0;
    for (int c = 32; c < 127; ++c) codepoints[count++] = c;
    codepoints[count++] = 0x00B7;  // middle dot
    codepoints[count++] = 0x2192;  // right arrow
    codepoints[count++] = 0x2190;  // left arrow
    codepoints[count++] = 0x2026;  // ellipsis

    gSystemFont = true;
    for (int f = 0; f < kFaceCount && gSystemFont; ++f) {
        std::string path = findFontFile(static_cast<Face>(f));
        if (path.empty()) {
            gSystemFont = false;
            break;
        }
        for (int s = 0; s < kSizeCount; ++s) {
            Font font = LoadFontEx(path.c_str(), kSizes[s], codepoints, count);
            if (!IsFontValid(font)) {
                gSystemFont = false;
                break;
            }
            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
            gFonts[f][s].font = font;
            gFonts[f][s].loaded = true;
        }
    }
    if (!gSystemFont) unloadFonts();
}

void unloadFonts() {
    for (int f = 0; f < kFaceCount; ++f) {
        for (int s = 0; s < kSizeCount; ++s) {
            if (gFonts[f][s].loaded) UnloadFont(gFonts[f][s].font);
            gFonts[f][s].loaded = false;
        }
    }
    gSystemFont = false;
}

bool usingSystemFont() { return gSystemFont; }

const char* arrow() { return gSystemFont ? "\xE2\x86\x92" : "->"; }
const char* backArrow() { return gSystemFont ? "\xE2\x86\x90" : "<-"; }
const char* dot() { return gSystemFont ? "\xC2\xB7" : "|"; }

void text(const std::string& s, float x, float y, float size, Color color, Face face) {
    const Font* font = fontFor(face, size);
    if (font != nullptr) {
        DrawTextEx(*font, s.c_str(), Vector2{std::round(x), std::round(y)}, size, 0.0f, color);
    } else {
        // Built-in pixel font: a little larger so it stays readable.
        float big = std::round(size * 1.1f);
        DrawTextEx(GetFontDefault(), s.c_str(), Vector2{std::round(x), std::round(y)}, big, big / 10.0f, color);
    }
}

float textWidth(const std::string& s, float size, Face face) {
    const Font* font = fontFor(face, size);
    if (font != nullptr) return MeasureTextEx(*font, s.c_str(), size, 0.0f).x;
    float big = std::round(size * 1.1f);
    return MeasureTextEx(GetFontDefault(), s.c_str(), big, big / 10.0f).x;
}

std::string fit(const std::string& s, float maxWidth, float size, Face face) {
    if (textWidth(s, size, face) <= maxWidth) return s;
    std::string cut = s;
    while (!cut.empty() && textWidth(cut + "...", size, face) > maxWidth) cut.pop_back();
    return cut + "...";
}

void roundedRect(Rectangle r, float radius, Color color) {
    DrawRectangleRounded(r, roundness(r, radius), 12, color);
}

void roundedOutline(Rectangle r, float radius, float thick, Color color) {
    DrawRectangleRoundedLinesEx(r, roundness(r, radius), 12, thick, color);
}

void card(Rectangle r) {
    // A soft shadow made of a few faint, growing layers (SOAR --shadow-2).
    for (int i = 7; i >= 1; --i) {
        float f = static_cast<float>(i);
        Rectangle s{r.x - f * 0.6f, r.y + 1.0f + f * 0.9f, r.width + f * 1.2f, r.height};
        roundedRect(s, kRadiusCard + f * 0.6f, Color{27, 33, 64, 5});
    }
    roundedRect(r, kRadiusCard, Color{255, 255, 255, 245});
}

float cardHeader(Rectangle r, const std::string& title, const std::string& tag, const std::string& note) {
    const float x = r.x + kSpace4 + 2.0f;
    const float y = r.y + kSpace3 + 2.0f;
    text(title, x, y, 17, kText, Face::Semibold);
    float tagX = r.x + r.width - kSpace4;
    if (!tag.empty()) {
        float w = pill(0, 0, tag, 12, kLead, kLeadBg, Face::Semibold, false);
        tagX -= w;
        pill(tagX, y, tag, 12, kLead, kLeadBg, Face::Semibold);
    }
    if (!note.empty()) {
        float noteX = x + textWidth(title, 17, Face::Semibold) + kSpace3;
        float room = tagX - kSpace3 - noteX;
        if (room > 40.0f) text(fit(note, room, 13), noteX, y + 3.0f, 13, kMuted);
    }
    float lineY = y + 26.0f;
    DrawRectangle(static_cast<int>(r.x + kSpace4), static_cast<int>(lineY), static_cast<int>(r.width - 2 * kSpace4), 1,
                  kLine);
    return lineY + kSpace2;
}

float pillHeight(float size) { return std::round(size + 9.0f); }

float pill(float x, float y, const std::string& label, float size, Color fg, Color bg, Face face, bool draw) {
    const float padX = std::round(size * 0.75f);
    const float w = textWidth(label, size, face) + 2 * padX;
    if (draw) {
        const float h = pillHeight(size);
        roundedRect(Rectangle{x, y, w, h}, h / 2, bg);
        text(label, x + padX, y + (h - size) / 2 - 1.0f, size, fg, face);
    }
    return w;
}

bool button(Rectangle r, const std::string& label, bool primary, bool enabled) {
    const bool over = enabled && hovered(r);
    if (over) gWantHand = true;
    if (primary) {
        if (enabled) roundedRect(Rectangle{r.x, r.y + 3, r.width, r.height}, r.height / 2, Color{79, 70, 229, 50});
        roundedRect(r, r.height / 2, enabled ? (over ? kAccentHover : kAccent) : kTrack);
    } else {
        roundedRect(Rectangle{r.x, r.y + 1, r.width, r.height}, r.height / 2, Color{27, 33, 64, 12});
        roundedRect(r, r.height / 2, kSurface);
        roundedOutline(r, r.height / 2, 1.0f, over ? Color{79, 70, 229, 110} : kLineStrong);
    }
    Color fg = primary ? kSurface : kText;
    if (!enabled) fg = Color{77, 85, 115, 120};
    const float size = 14;
    text(label, r.x + (r.width - textWidth(label, size, Face::Semibold)) / 2, r.y + (r.height - size) / 2 - 1, size, fg,
         Face::Semibold);
    return over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

bool iconButton(Rectangle r, int icon, bool primary, bool enabled, const std::string& label) {
    // Draw the button without its label, then the icon and label together.
    bool clicked = button(r, "", primary, enabled);
    Color fg = primary ? kSurface : kText;
    if (!enabled) fg = Color{77, 85, 115, 120};
    const float size = 14;
    const float labelW = textWidth(label, size, Face::Semibold);
    const float iconW = 12.0f;
    const float gap = label.empty() ? 0.0f : 7.0f;
    float x = r.x + (r.width - (iconW + gap + labelW)) / 2;
    const float cy = r.y + r.height / 2;
    switch (icon) {
        case kIconBack:
            DrawTriangle(Vector2{x + 10, cy - 6}, Vector2{x + 2, cy}, Vector2{x + 10, cy + 6}, fg);
            DrawRectangle(static_cast<int>(x), static_cast<int>(cy - 6), 2, 12, fg);
            break;
        case kIconStep:
            DrawTriangle(Vector2{x + 2, cy - 6}, Vector2{x + 2, cy + 6}, Vector2{x + 10, cy}, fg);
            DrawRectangle(static_cast<int>(x + 10), static_cast<int>(cy - 6), 2, 12, fg);
            break;
        case kIconPlay:
            DrawTriangle(Vector2{x + 1, cy - 7}, Vector2{x + 1, cy + 7}, Vector2{x + 12, cy}, fg);
            break;
        case kIconPause:
            DrawRectangle(static_cast<int>(x + 1), static_cast<int>(cy - 6), 4, 12, fg);
            DrawRectangle(static_cast<int>(x + 8), static_cast<int>(cy - 6), 4, 12, fg);
            break;
        default:
            break;
    }
    if (!label.empty()) text(label, x + iconW + gap, r.y + (r.height - size) / 2 - 1, size, fg, Face::Semibold);
    return clicked;
}

void arrowHead(Vector2 tip, Vector2 from, float size, Color color) {
    float dx = tip.x - from.x, dy = tip.y - from.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;
    dx /= len;
    dy /= len;
    Vector2 base{tip.x - dx * size, tip.y - dy * size};
    Vector2 a{base.x - dy * size * 0.55f, base.y + dx * size * 0.55f};
    Vector2 b{base.x + dy * size * 0.55f, base.y - dx * size * 0.55f};
    // raylib wants counter-clockwise order on screen.
    float cross = (a.x - tip.x) * (b.y - tip.y) - (a.y - tip.y) * (b.x - tip.x);
    if (cross > 0) DrawTriangle(tip, b, a, color);
    else DrawTriangle(tip, a, b, color);
}

void backdrop(int width, int height) {
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    ClearBackground(kBg);
    DrawCircleGradient(Vector2{0, 0}, w * 0.55f, Color{125, 215, 240, 120}, Color{125, 215, 240, 0});
    DrawCircleGradient(Vector2{0, h}, w * 0.40f, Color{248, 176, 200, 100}, Color{248, 176, 200, 0});
    DrawCircleGradient(Vector2{w, h * 0.55f}, w * 0.45f, Color{255, 226, 140, 105}, Color{255, 226, 140, 0});
    DrawCircleGradient(Vector2{w * 0.5f, h * 0.45f}, w * 0.30f, Color{255, 255, 255, 160}, Color{255, 255, 255, 0});
}

void brandMark(float x, float y, float size) {
    DrawCircleGradient(Vector2{x + size / 2, y + size / 2 + 2}, size * 0.9f, Color{239, 143, 182, 70},
                       Color{239, 143, 182, 0});
    const float r = 7.0f;
    const int rows = static_cast<int>(size);
    for (int row = 0; row < rows; ++row) {
        float cy = static_cast<float>(row) + 0.5f;
        float inset = 0.0f;
        float d = 0.0f;
        if (cy < r) d = r - cy;
        else if (cy > size - r) d = cy - (size - r);
        if (d > 0.0f) inset = r - std::sqrt(r * r - d * d);
        float t0 = cy / (2 * size), t1 = (size + cy) / (2 * size);
        DrawRectangleGradientH(static_cast<int>(std::round(x + inset)), static_cast<int>(y) + row,
                               static_cast<int>(std::round(size - 2 * inset)), 1, brandAt(t0), brandAt(t1));
    }
}

void beginFrame() { gWantHand = false; }

void endFrame() { SetMouseCursor(gWantHand ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT); }

void wantHand() { gWantHand = true; }

}  // namespace ui

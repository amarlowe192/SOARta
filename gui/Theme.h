// Theme.h - the look of the SOARta demo window.
// ---------------------------------------------------------------------------
// The colours, spacing and shapes follow the light "Daybreak" style of the
// author's SOAR project: a soft pastel backdrop, white rounded cards, pill
// shaped tabs and buttons, muted secondary text and an indigo accent.
// Only drawing lives here. Nothing in gui/ schedules anything: the window
// shows the WorkflowResult that SOARta's own code produced.
// ---------------------------------------------------------------------------
#pragma once

#include <string>

#include "raylib.h"

namespace ui {

// ---- colour tokens (SOAR Daybreak, light) --------------------------------
constexpr Color kBg{248, 249, 253, 255};
constexpr Color kSurface{255, 255, 255, 255};
constexpr Color kSurface2{238, 240, 247, 255};
constexpr Color kText{27, 33, 64, 255};
constexpr Color kMuted{77, 85, 115, 255};
constexpr Color kLine{27, 33, 64, 22};
constexpr Color kLineStrong{27, 33, 64, 44};
constexpr Color kHover{27, 33, 64, 14};
constexpr Color kTrack{231, 233, 243, 255};
constexpr Color kCodeBg{240, 242, 249, 255};

constexpr Color kAccent{79, 70, 229, 255};
constexpr Color kAccentHover{74, 66, 221, 255};
constexpr Color kLead{91, 48, 192, 255};
constexpr Color kLeadBg{241, 235, 254, 255};
constexpr Color kLeadRing{91, 48, 192, 60};

constexpr Color kOk{18, 122, 62, 255};
constexpr Color kOkBg{230, 247, 236, 255};
constexpr Color kWarn{138, 74, 0, 255};
constexpr Color kWarnBg{255, 243, 220, 255};
constexpr Color kErr{180, 35, 47, 255};
constexpr Color kErrBg{253, 236, 238, 255};
constexpr Color kInfo{31, 95, 191, 255};
constexpr Color kInfoBg{233, 242, 254, 255};

// Agent identity colours (text colour on a tinted background), in the order
// agents appear in the scenario file.
struct Pair {
    Color fg;
    Color bg;
};
Pair agentColors(int agent);

// ---- shape tokens --------------------------------------------------------
constexpr float kRadiusCard = 22.0f;
constexpr float kRadiusMd = 14.0f;
constexpr float kRadiusSm = 10.0f;
constexpr float kSpace1 = 4.0f, kSpace2 = 8.0f, kSpace3 = 12.0f, kSpace4 = 16.0f, kSpace5 = 24.0f;

// ---- text ----------------------------------------------------------------
enum class Face { Regular, Semibold, Bold, Mono };

// Loads Segoe UI and Consolas from the Windows font folder when they are
// there (they are not copied into this repository); otherwise falls back to
// raylib's built-in font. Call after InitWindow().
void loadFonts();
void unloadFonts();
bool usingSystemFont();

void text(const std::string& s, float x, float y, float size, Color color, Face face = Face::Regular);
float textWidth(const std::string& s, float size, Face face = Face::Regular);
// Shortens `s` with "..." so it fits in `maxWidth`.
std::string fit(const std::string& s, float maxWidth, float size, Face face = Face::Regular);

// Symbols that need the TTF font; ASCII stand-ins with the built-in font.
const char* arrow();      // right arrow
const char* backArrow();  // left arrow
const char* dot();        // middle dot separator

// ---- shapes and widgets ---------------------------------------------------
void roundedRect(Rectangle r, float radius, Color color);
void roundedOutline(Rectangle r, float radius, float thick, Color color);
// A white card with SOAR's soft layered shadow.
void card(Rectangle r);
// Card heading: title, then an optional data-structure tag on the right.
// Returns the y where the card body starts.
float cardHeader(Rectangle r, const std::string& title, const std::string& tag, const std::string& note = "");
// A pill with text; returns its width. Draws nothing if `draw` is false.
float pill(float x, float y, const std::string& label, float size, Color fg, Color bg, Face face = Face::Semibold,
           bool draw = true);
float pillHeight(float size);

// Buttons return true when clicked this frame.
bool button(Rectangle r, const std::string& label, bool primary, bool enabled);
bool iconButton(Rectangle r, int icon, bool primary, bool enabled, const std::string& label);
enum Icon { kIconBack = 0, kIconStep = 1, kIconPlay = 2, kIconPause = 3 };

// Call once per frame around drawing: shows a hand cursor over clickable things.
void beginFrame();
void endFrame();
void wantHand();

void arrowHead(Vector2 tip, Vector2 from, float size, Color color);
void backdrop(int width, int height);
void brandMark(float x, float y, float size);

}  // namespace ui

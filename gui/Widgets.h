#pragma once

#include "raylib.h"

#include <string>
using namespace std;

// ---------- Colors (dark theme) ----------
const Color COL_BG          = {15, 23, 42, 255};
const Color COL_SIDEBAR     = {11, 17, 32, 255};
const Color COL_CARD        = {30, 41, 59, 255};
const Color COL_CARD_LIGHT  = {39, 52, 73, 255};
const Color COL_BORDER      = {51, 65, 85, 255};
const Color COL_TEXT        = {226, 232, 240, 255};
const Color COL_MUTED       = {148, 163, 184, 255};
const Color COL_ACCENT      = {99, 102, 241, 255};
const Color COL_GOOD        = {74, 222, 128, 255};
const Color COL_BAD         = {248, 113, 113, 255};

// One color per data structure, used everywhere in the dashboard.
const Color COL_ARRAY = {56, 189, 248, 255};   // sky blue
const Color COL_AVL   = {52, 211, 153, 255};   // green
const Color COL_HASH  = {251, 191, 36, 255};   // amber

// ---------- Fonts and text ----------
void loadFonts();
void unloadFonts();

// Draws text with its top-left corner at (x, y).
void drawText(string text, float x, float y, int size, Color color, bool bold = false);
void drawTextCentered(string text, Rectangle area, int size, Color color, bool bold = false);
void drawTextRight(string text, float rightX, float y, int size, Color color, bool bold = false);
float textWidth(string text, int size, bool bold = false);

// Cuts the text and adds "..." so it is not wider than maxWidth.
string fitText(string text, int size, float maxWidth);

// ---------- Number formatting ----------
string toFixed(double value, int decimals);    // 3.14159, 2 -> "3.14"
string withCommas(long long value);            // 100000 -> "100,000"
string formatMoney(double value);              // 1234.5 -> "$1,234.50"
string formatShortMoney(double value);         // 1234567 -> "$1.2M"
string formatTime(double ms);                  // 0.0042 -> "4.2 us", 1532 -> "1.53 s"

// ---------- Widgets ----------
// Call beginFrame() after BeginDrawing() and endFrame() just before EndDrawing().
void beginFrame();
void endFrame();

bool isHovered(Rectangle r);
void drawCard(Rectangle r);
void drawPill(Rectangle r, Color color);

// A clickable button. Returns true on the frame it is clicked.
bool button(Rectangle r, string label, Color color, bool enabled = true);

// A one-line text input box.
struct TextBox {
    string text;
};

// Draws the box and handles typing when it is selected.
// numbersOnly allows only digits, '.' and '-'. Returns true when Enter is pressed.
bool textBox(Rectangle r, TextBox& box, string placeholder, bool numbersOnly);

// Shows the hand cursor this frame (for things that can be clicked).
void setHandCursor();

// Shows a tooltip next to the mouse this frame. Use '\n' for more lines.
void showTooltip(string text);

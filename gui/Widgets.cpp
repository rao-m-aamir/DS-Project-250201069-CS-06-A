#include "Widgets.h"

#include <iomanip>
#include <sstream>

// ---------- Fonts ----------
// Text looks sharpest when it is drawn at the exact size the font was loaded at,
// so we load each font at the 5 sizes the dashboard uses.

const int FONT_COUNT = 5;
const int FONT_SIZES[FONT_COUNT] = {14, 16, 20, 26, 36};
Font regularFonts[FONT_COUNT];
Font boldFonts[FONT_COUNT];
bool customFonts = false;

void loadFonts() {
    const char* regularPath = "C:/Windows/Fonts/segoeui.ttf";
    const char* boldPath = "C:/Windows/Fonts/segoeuib.ttf";

    // Segoe UI comes with Windows. On other systems use raylib's built-in font.
    customFonts = FileExists(regularPath) && FileExists(boldPath);

    for (int i = 0; i < FONT_COUNT; i++) {
        if (customFonts) {
            regularFonts[i] = LoadFontEx(regularPath, FONT_SIZES[i], NULL, 0);
            boldFonts[i] = LoadFontEx(boldPath, FONT_SIZES[i], NULL, 0);
            SetTextureFilter(regularFonts[i].texture, TEXTURE_FILTER_BILINEAR);
            SetTextureFilter(boldFonts[i].texture, TEXTURE_FILTER_BILINEAR);
        } else {
            regularFonts[i] = GetFontDefault();
            boldFonts[i] = GetFontDefault();
        }
    }
}

void unloadFonts() {
    if (!customFonts) {
        return;
    }
    for (int i = 0; i < FONT_COUNT; i++) {
        UnloadFont(regularFonts[i]);
        UnloadFont(boldFonts[i]);
    }
}

// Picks the loaded font closest to the size we want.
Font pickFont(int size, bool bold) {
    int best = 0;
    for (int i = 1; i < FONT_COUNT; i++) {
        int diffBest = FONT_SIZES[best] - size;
        int diffThis = FONT_SIZES[i] - size;
        if (diffBest < 0) diffBest = -diffBest;
        if (diffThis < 0) diffThis = -diffThis;
        if (diffThis < diffBest) {
            best = i;
        }
    }
    if (bold) {
        return boldFonts[best];
    }
    return regularFonts[best];
}

// raylib's built-in font needs a little space between letters to be readable.
float letterSpacing() {
    if (customFonts) {
        return 0.0f;
    }
    return 1.0f;
}

void drawText(string text, float x, float y, int size, Color color, bool bold) {
    DrawTextEx(pickFont(size, bold), text.c_str(), {x, y}, (float)size, letterSpacing(), color);
}

float textWidth(string text, int size, bool bold) {
    return MeasureTextEx(pickFont(size, bold), text.c_str(), (float)size, letterSpacing()).x;
}

void drawTextCentered(string text, Rectangle area, int size, Color color, bool bold) {
    float x = area.x + (area.width - textWidth(text, size, bold)) / 2;
    float y = area.y + (area.height - size) / 2;
    drawText(text, x, y, size, color, bold);
}

void drawTextRight(string text, float rightX, float y, int size, Color color, bool bold) {
    drawText(text, rightX - textWidth(text, size, bold), y, size, color, bold);
}

string fitText(string text, int size, float maxWidth) {
    if (textWidth(text, size) <= maxWidth) {
        return text;
    }
    while (text.length() > 0 && textWidth(text + "...", size) > maxWidth) {
        text.pop_back();
    }
    return text + "...";
}

// ---------- Number formatting ----------

string toFixed(double value, int decimals) {
    stringstream ss;
    ss << fixed << setprecision(decimals) << value;
    return ss.str();
}

string withCommas(long long value) {
    bool negative = value < 0;
    if (negative) {
        value = -value;
    }
    string digits = to_string(value);
    string result = "";
    int count = 0;
    for (int i = (int)digits.length() - 1; i >= 0; i--) {
        result = digits[i] + result;
        count++;
        if (count % 3 == 0 && i > 0) {
            result = "," + result;
        }
    }
    if (negative) {
        result = "-" + result;
    }
    return result;
}

string formatMoney(double value) {
    string sign = "";
    if (value < 0) {
        sign = "-";
        value = -value;
    }
    long long dollars = (long long)value;
    int cents = (int)((value - dollars) * 100 + 0.5);
    if (cents == 100) {
        dollars++;
        cents = 0;
    }
    string centText = to_string(cents);
    if (cents < 10) {
        centText = "0" + centText;
    }
    return sign + "$" + withCommas(dollars) + "." + centText;
}

string formatShortMoney(double value) {
    string sign = "";
    if (value < 0) {
        sign = "-";
        value = -value;
    }
    if (value >= 1000000) return sign + "$" + toFixed(value / 1000000, 1) + "M";
    if (value >= 1000)    return sign + "$" + toFixed(value / 1000, 0) + "k";
    return sign + "$" + toFixed(value, 0);
}

string formatTime(double ms) {
    if (ms < 1.0)     return toFixed(ms * 1000, 1) + " us";
    if (ms < 1000.0)  return toFixed(ms, 2) + " ms";
    return toFixed(ms / 1000, 2) + " s";
}

// ---------- Widget state ----------

TextBox* focusedBox = NULL;   // The text box the user is typing into.
bool handCursor = false;      // Show a hand cursor this frame?
bool beamCursor = false;      // Show a text cursor this frame?
string tooltipText = "";

void beginFrame() {
    handCursor = false;
    beamCursor = false;
    tooltipText = "";

    // A click anywhere removes focus. If the click was on a text box,
    // that box takes focus again when it is drawn.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        focusedBox = NULL;
    }
}

// Splits text at '\n' into lines. Returns how many lines (max 6).
int splitLines(string text, string lines[6]) {
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] == '\n') {
            if (count < 6) lines[count++] = current;
            current = "";
        } else {
            current += text[i];
        }
    }
    if (count < 6) lines[count++] = current;
    return count;
}

void drawTooltipNow() {
    string lines[6];
    int count = splitLines(tooltipText, lines);

    float width = 0;
    for (int i = 0; i < count; i++) {
        float w = textWidth(lines[i], 14);
        if (w > width) width = w;
    }
    float height = count * 19.0f + 14;
    width += 24;

    Vector2 mouse = GetMousePosition();
    float x = mouse.x + 16;
    float y = mouse.y + 16;
    if (x + width > GetScreenWidth() - 8) x = mouse.x - width - 12;
    if (y + height > GetScreenHeight() - 8) y = mouse.y - height - 12;

    Rectangle r = {x, y, width, height};
    DrawRectangleRounded({x + 2, y + 3, width, height}, 0.2f, 8, Fade(BLACK, 0.35f));
    DrawRectangleRounded(r, 0.2f, 8, {17, 24, 39, 250});
    DrawRectangleRoundedLinesEx(r, 0.2f, 8, 1.0f, COL_BORDER);
    for (int i = 0; i < count; i++) {
        drawText(lines[i], x + 12, y + 7 + i * 19.0f, 14, COL_TEXT, i == 0);
    }
}

void endFrame() {
    if (tooltipText != "") {
        drawTooltipNow();
    }

    if (handCursor) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else if (beamCursor) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }
}

void setHandCursor() {
    handCursor = true;
}

void showTooltip(string text) {
    tooltipText = text;
}

// ---------- Widgets ----------

bool isHovered(Rectangle r) {
    return CheckCollisionPointRec(GetMousePosition(), r);
}

void drawCard(Rectangle r) {
    DrawRectangleRounded(r, 0.04f, 8, COL_CARD);
    DrawRectangleRoundedLinesEx(r, 0.04f, 8, 1.0f, COL_BORDER);
}

void drawPill(Rectangle r, Color color) {
    DrawRectangleRounded(r, 1.0f, 12, color);
}

bool button(Rectangle r, string label, Color color, bool enabled) {
    bool hovered = enabled && isHovered(r);
    Color fill = color;
    if (!enabled) {
        fill = Fade(color, 0.35f);
    } else if (hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        fill = ColorLerp(color, BLACK, 0.2f);
    } else if (hovered) {
        fill = ColorLerp(color, WHITE, 0.15f);
    }

    DrawRectangleRounded(r, 0.3f, 8, fill);

    Color textColor = WHITE;
    // Dark text on light buttons (like amber) is easier to read.
    if (color.r + color.g + color.b > 500) {
        textColor = {15, 23, 42, 255};
    }
    drawTextCentered(label, r, 16, textColor, true);

    if (hovered) {
        handCursor = true;
    }
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool allowedChar(int c, bool numbersOnly) {
    if (c < 32 || c > 126) {
        return false; // Only normal printable characters.
    }
    if (!numbersOnly) {
        return true;
    }
    return (c >= '0' && c <= '9') || c == '.' || c == '-';
}

bool textBox(Rectangle r, TextBox& box, string placeholder, bool numbersOnly) {
    bool hovered = isHovered(r);
    if (hovered) {
        beamCursor = true;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            focusedBox = &box;
        }
    }
    bool focused = (focusedBox == &box);
    bool enterPressed = false;

    if (focused) {
        // Typed characters (several can arrive in one frame).
        int c = GetCharPressed();
        while (c > 0) {
            if (allowedChar(c, numbersOnly) && box.text.length() < 300) {
                box.text += (char)c;
            }
            c = GetCharPressed();
        }

        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && box.text.length() > 0) {
            box.text.pop_back();
        }

        // Ctrl+V pastes from the clipboard.
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V)) {
            const char* clip = GetClipboardText();
            if (clip != NULL) {
                string pasted = clip;
                for (int i = 0; i < (int)pasted.length(); i++) {
                    if (allowedChar(pasted[i], numbersOnly)) {
                        box.text += pasted[i];
                    }
                }
            }
        }

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
            enterPressed = true;
        }
    }

    // Draw the box.
    Color border = COL_BORDER;
    if (focused) {
        border = COL_ACCENT;
    } else if (hovered) {
        border = COL_MUTED;
    }
    DrawRectangleRounded(r, 0.3f, 8, COL_BG);
    float thickness = 1.0f;
    if (focused) {
        thickness = 2.0f;
    }
    DrawRectangleRoundedLinesEx(r, 0.3f, 8, thickness, border);

    float textY = r.y + (r.height - 16) / 2;
    float maxWidth = r.width - 24;
    if (box.text == "" && !focused) {
        drawText(fitText(placeholder, 16, maxWidth), r.x + 12, textY, 16, Fade(COL_MUTED, 0.8f));
    } else {
        // If the text is too long, show its end (the part being typed).
        string shown = box.text;
        while (shown.length() > 0 && textWidth(shown, 16) > maxWidth) {
            shown.erase(0, 1);
        }
        drawText(shown, r.x + 12, textY, 16, COL_TEXT);

        // Blinking cursor.
        if (focused && ((int)(GetTime() * 2) % 2 == 0)) {
            float cursorX = r.x + 13 + textWidth(shown, 16);
            DrawRectangle((int)cursorX, (int)textY, 2, 17, COL_TEXT);
        }
    }

    return enterPressed;
}

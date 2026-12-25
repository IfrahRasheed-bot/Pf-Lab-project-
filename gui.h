#ifndef GUI_H
#define GUI_H

// ============================================================================
//  gui.h
//  Reusable 2D GUI primitives, dark analytics palette, and widget structs
//  for OpenGL/FreeGLUT. Pure procedural C++ (no classes, no OOP).
// ============================================================================

// Logical window size (coordinates stay crisp even if resized)
const int WINDOW_W = 1120;
const int WINDOW_H = 700;

// RGBA color struct (values from 0.0 to 1.0)
struct Color {
    float r;
    float g;
    float b;
    float a;
};

// Simple rectangle struct
struct Rect {
    float x;
    float y;
    float w;
    float h;
};

// Button visual styles
const int BTN_PRIMARY   = 0;
const int BTN_SECONDARY = 1;
const int BTN_SUCCESS   = 2;
const int BTN_DANGER    = 3;
const int BTN_CHIP      = 4;
const int BTN_NAV       = 5;

// Reusable clickable button struct
struct Button {
    Rect rect;
    char label[48];
    int style;
    bool hovered;
    bool active;
};

// Reusable single-line text input box struct
struct TextBox {
    Rect rect;
    char label[48];
    char placeholder[64];
    char text[128];
    int maxLen;
    bool focused;
    bool digitsOnly;
};

// Shared helper functions
Color makeColor(int r, int g, int b, float a = 1.0f);
bool pointInRect(float px, float py, const Rect& r);

// Dark analytics color palette initialized in gui.cpp
extern const Color COL_BG;
extern const Color COL_SIDEBAR;
extern const Color COL_SIDEBAR_HOVER;
extern const Color COL_SIDEBAR_ACTIVE;
extern const Color COL_HEADER;
extern const Color COL_CARD;
extern const Color COL_CARD_ALT;
extern const Color COL_CARD_HOVER;
extern const Color COL_BORDER;
extern const Color COL_BORDER_BRIGHT;
extern const Color COL_TEXT_DARK;
extern const Color COL_TEXT_MUTED;
extern const Color COL_TEXT_LIGHT;
extern const Color COL_PRIMARY;
extern const Color COL_PRIMARY_HOVER;
extern const Color COL_PRIMARY_SOFT;
extern const Color COL_LAVENDER;
extern const Color COL_INDIGO;
extern const Color COL_CYAN;
extern const Color COL_CYAN_BG;
extern const Color COL_GREEN;
extern const Color COL_GREEN_BG;
extern const Color COL_GREEN_HOVER;
extern const Color COL_RED;
extern const Color COL_RED_BG;
extern const Color COL_RED_HOVER;
extern const Color COL_AMBER;
extern const Color COL_AMBER_BG;
extern const Color COL_ROW_ALT;
extern const Color COL_ROW_HOVER;
extern const Color COL_ROW_SELECT;

// Basic drawing helpers
void drawRect(float x, float y, float w, float h, const Color& col);
void drawRectBorder(float x, float y, float w, float h, const Color& col, float lineWidth = 1.0f);
void drawGradientQuadV(float x, float y, float w, float h,
                       const Color& topCol, float topA,
                       const Color& botCol, float botA);
void drawGradientQuadH(float x, float y, float w, float h,
                       const Color& leftCol, float leftA,
                       const Color& rightCol, float rightA);
void drawRoundedRect(float x, float y, float w, float h, float radius, const Color& col);
void drawRoundedRectAlpha(float x, float y, float w, float h, float radius, const Color& col, float alpha);
void drawRoundedBorder(float x, float y, float w, float h, float radius, const Color& col, float lineWidth = 1.0f);
void drawCircleFilled(float cx, float cy, float r, const Color& col, float alpha = 1.0f, int segs = 28);
void drawArcRing(float cx, float cy, float innerR, float outerR,
                 float startDeg, float endDeg, const Color& col, float alpha = 1.0f, int segs = 36);
void drawCard(float x, float y, float w, float h, float radius = 10.0f);
void drawProgressBar(float x, float y, float w, float h, float ratio,
                     const Color& fillStart, const Color& fillEnd);

// Mini vector icons
void drawBookIcon(float x, float y, float size, const Color& col);
void drawMiniBarsIcon(float x, float y, float size, const Color& col);
void drawMiniSearchIcon(float cx, float cy, float r, const Color& col);
void drawMiniCheckIcon(float x, float y, float size, const Color& col);
void drawMiniClockIcon(float cx, float cy, float r, const Color& col);

// Text drawing helpers
int getTextWidth(const char* text, void* font);
void drawText(float x, float y, const char* text, void* font, const Color& col);
void drawTextCentered(const Rect& r, const char* text, void* font, const Color& col);
void drawTextClipped(float x, float y, const char* text, void* font, const Color& col, float maxWidth);

// Widget helpers
void drawButton(const Button& btn);
void drawBadge(float x, float y, float w, float h, const char* text, const Color& bg, const Color& fg);
void drawBanner(float x, float y, float w, float h, const char* message, bool isSuccess);
void initTextBox(TextBox& tb, float x, float y, float w, float h,
                 const char* label, const char* placeholder,
                 int maxLen, bool digitsOnly = false);
void drawTextBox(const TextBox& tb, bool showCursor);
void handleTextBoxKey(TextBox& tb, unsigned char key);

#endif // GUI_H

// ============================================================================
//  gui.cpp
//  OpenGL / FreeGLUT 2D drawing routines for the Dark Analytics theme:
//  glass-styled cards, gradients, donut rings, progress bars, rounded buttons,
//  text input boxes, status badges, and clipped table text.
// ============================================================================

#include "gui.h"

#include <GL/freeglut.h>
#include <cctype>
#include <cmath>
#include <cstring>

static const float PI = 3.14159265f;

Color makeColor(int r, int g, int b, float a) {
    Color c;
    c.r = r / 255.0f;
    c.g = g / 255.0f;
    c.b = b / 255.0f;
    c.a = a;
    return c;
}

bool pointInRect(float px, float py, const Rect& r) {
    return (px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h);
}

// Dark Analytics Palette (Midnight Navy + Violet / Lavender / Cyan / Emerald / Rose)
const Color COL_BG             = {  10/255.0f,  14/255.0f,  24/255.0f, 1.0f }; // #0A0E18
const Color COL_SIDEBAR        = {  13/255.0f,  17/255.0f,  30/255.0f, 1.0f }; // #0D111E
const Color COL_SIDEBAR_HOVER  = {  25/255.0f,  33/255.0f,  55/255.0f, 1.0f }; // #192137
const Color COL_SIDEBAR_ACTIVE = {  38/255.0f,  36/255.0f,  78/255.0f, 1.0f }; // #26244E
const Color COL_HEADER         = {  14/255.0f,  19/255.0f,  34/255.0f, 1.0f }; // #0E1322
const Color COL_CARD           = {  19/255.0f,  25/255.0f,  43/255.0f, 1.0f }; // #13192B
const Color COL_CARD_ALT       = {  25/255.0f,  33/255.0f,  55/255.0f, 1.0f }; // #192137
const Color COL_CARD_HOVER     = {  31/255.0f,  41/255.0f,  68/255.0f, 1.0f }; // #1F2944
const Color COL_BORDER         = {  38/255.0f,  49/255.0f,  79/255.0f, 1.0f }; // #26314F
const Color COL_BORDER_BRIGHT  = {  74/255.0f,  88/255.0f, 138/255.0f, 1.0f }; // #4A588A
const Color COL_TEXT_DARK      = { 241/255.0f, 245/255.0f, 249/255.0f, 1.0f }; // #F1F5F9 primary light text on dark
const Color COL_TEXT_MUTED     = { 148/255.0f, 163/255.0f, 184/255.0f, 1.0f }; // #94A3B8 secondary slate text
const Color COL_TEXT_LIGHT     = { 203/255.0f, 213/255.0f, 225/255.0f, 1.0f }; // #CBD5E1 sidebar text
const Color COL_PRIMARY        = { 139/255.0f,  92/255.0f, 246/255.0f, 1.0f }; // #8B5CF6 electric violet
const Color COL_PRIMARY_HOVER  = { 154/255.0f, 110/255.0f, 252/255.0f, 1.0f }; // #9A6EFC hover violet
const Color COL_PRIMARY_SOFT   = {  44/255.0f,  31/255.0f,  78/255.0f, 1.0f }; // #2C1F4E dark violet tint
const Color COL_LAVENDER       = { 178/255.0f, 152/255.0f, 252/255.0f, 1.0f }; // #B298FC bright lavender
const Color COL_INDIGO         = {  99/255.0f, 102/255.0f, 241/255.0f, 1.0f }; // #6366F1 royal indigo
const Color COL_CYAN           = {  56/255.0f, 189/255.0f, 248/255.0f, 1.0f }; // #38BDF8 sky cyan
const Color COL_CYAN_BG        = {  18/255.0f,  49/255.0f,  74/255.0f, 1.0f }; // #12314A dark cyan tint
const Color COL_GREEN          = {  52/255.0f, 211/255.0f, 153/255.0f, 1.0f }; // #34D399 mint emerald
const Color COL_GREEN_BG       = {  16/255.0f,  52/255.0f,  47/255.0f, 1.0f }; // #10342F dark emerald tint
const Color COL_GREEN_HOVER    = {  34/255.0f, 184/255.0f, 134/255.0f, 1.0f }; // #22B886 emerald hover
const Color COL_RED            = { 244/255.0f, 114/255.0f, 182/255.0f, 1.0f }; // #F472B6 rose / coral pink
const Color COL_RED_BG         = {  66/255.0f,  26/255.0f,  48/255.0f, 1.0f }; // #421A30 dark rose tint
const Color COL_RED_HOVER      = { 225/255.0f,  92/255.0f, 152/255.0f, 1.0f }; // #E15C98 rose hover
const Color COL_AMBER          = { 251/255.0f, 191/255.0f,  36/255.0f, 1.0f }; // #FBBF24 warm amber
const Color COL_AMBER_BG       = {  64/255.0f,  48/255.0f,  18/255.0f, 1.0f }; // #403012 dark amber tint
const Color COL_ROW_ALT        = {  23/255.0f,  30/255.0f,  50/255.0f, 1.0f }; // #171E32 subtle stripe
const Color COL_ROW_HOVER      = {  32/255.0f,  42/255.0f,  70/255.0f, 1.0f }; // #202A46 hover row
const Color COL_ROW_SELECT     = {  44/255.0f,  42/255.0f,  92/255.0f, 1.0f }; // #2C2A5C selected row

// ----------------------------------------------------------------------------
// Primitive Drawing Helpers
// ----------------------------------------------------------------------------

void drawRect(float x, float y, float w, float h, const Color& col) {
    glColor4f(col.r, col.g, col.b, col.a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawRectBorder(float x, float y, float w, float h, const Color& col, float lineWidth) {
    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x + 0.5f, y + 0.5f);
    glVertex2f(x + w - 0.5f, y + 0.5f);
    glVertex2f(x + w - 0.5f, y + h - 0.5f);
    glVertex2f(x + 0.5f, y + h - 0.5f);
    glEnd();
    glLineWidth(1.0f);
}

void drawGradientQuadV(float x, float y, float w, float h,
                       const Color& topCol, float topA,
                       const Color& botCol, float botA) {
    glBegin(GL_QUADS);
    glColor4f(topCol.r, topCol.g, topCol.b, topA);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor4f(botCol.r, botCol.g, botCol.b, botA);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawGradientQuadH(float x, float y, float w, float h,
                       const Color& leftCol, float leftA,
                       const Color& rightCol, float rightA) {
    glBegin(GL_QUADS);
    glColor4f(leftCol.r, leftCol.g, leftCol.b, leftA);
    glVertex2f(x, y);
    glVertex2f(x, y + h);
    glColor4f(rightCol.r, rightCol.g, rightCol.b, rightA);
    glVertex2f(x + w, y + h);
    glVertex2f(x + w, y);
    glEnd();
}

// Traces vertices around a rounded rectangle (shared by fill and border).
static void emitRoundedVertices(float x, float y, float w, float h, float radius) {
    if (radius > w * 0.5f) radius = w * 0.5f;
    if (radius > h * 0.5f) radius = h * 0.5f;

    const int segs = 8;
    float cx[4] = { x + w - radius, x + w - radius, x + radius,     x + radius };
    float cy[4] = { y + radius,     y + h - radius, y + h - radius, y + radius };
    float startAngle[4] = { -PI * 0.5f, 0.0f, PI * 0.5f, PI };

    for (int corner = 0; corner < 4; corner++) {
        for (int i = 0; i <= segs; i++) {
            float angle = startAngle[corner] + (PI * 0.5f) * ((float)i / segs);
            glVertex2f(cx[corner] + cosf(angle) * radius,
                       cy[corner] + sinf(angle) * radius);
        }
    }
}

void drawRoundedRect(float x, float y, float w, float h, float radius, const Color& col) {
    if (w <= 0.0f || h <= 0.0f) return;
    glColor4f(col.r, col.g, col.b, col.a);
    glBegin(GL_POLYGON);
    emitRoundedVertices(x, y, w, h, radius);
    glEnd();
}

void drawRoundedRectAlpha(float x, float y, float w, float h, float radius, const Color& col, float alpha) {
    if (w <= 0.0f || h <= 0.0f) return;
    glColor4f(col.r, col.g, col.b, alpha);
    glBegin(GL_POLYGON);
    emitRoundedVertices(x, y, w, h, radius);
    glEnd();
}

void drawRoundedBorder(float x, float y, float w, float h, float radius, const Color& col, float lineWidth) {
    if (w <= 0.0f || h <= 0.0f) return;
    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    emitRoundedVertices(x, y, w, h, radius);
    glEnd();
    glLineWidth(1.0f);
}

void drawCircleFilled(float cx, float cy, float r, const Color& col, float alpha, int segs) {
    glColor4f(col.r, col.g, col.b, alpha);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segs; i++) {
        float ang = (2.0f * PI * i) / segs;
        glVertex2f(cx + cosf(ang) * r, cy + sinf(ang) * r);
    }
    glEnd();
}

void drawArcRing(float cx, float cy, float innerR, float outerR,
                 float startDeg, float endDeg, const Color& col, float alpha, int segs) {
    if (endDeg <= startDeg) return;
    glColor4f(col.r, col.g, col.b, alpha);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= segs; i++) {
        float t = (float)i / (float)segs;
        float rad = (startDeg + t * (endDeg - startDeg)) * (PI / 180.0f);
        float cs = cosf(rad);
        float sn = sinf(rad);
        glVertex2f(cx + cs * outerR, cy + sn * outerR);
        glVertex2f(cx + cs * innerR, cy + sn * innerR);
    }
    glEnd();
}

// Draws an elevated dark analytics card with ambient shadow and subtle top sheen.
void drawCard(float x, float y, float w, float h, float radius) {
    Color shadow = makeColor(3, 5, 12, 0.42f);
    drawRoundedRect(x + 1.0f, y + 3.0f, w, h, radius + 1.0f, shadow);
    drawRoundedRect(x, y, w, h, radius, COL_CARD);
    drawGradientQuadV(x + radius, y + 1.0f, w - 2.0f * radius, 22.0f,
                      makeColor(255, 255, 255), 0.03f,
                      makeColor(255, 255, 255), 0.0f);
    drawRoundedBorder(x, y, w, h, radius, COL_BORDER, 1.0f);
}

void drawProgressBar(float x, float y, float w, float h, float ratio,
                     const Color& fillStart, const Color& fillEnd) {
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    drawRoundedRect(x, y, w, h, h * 0.5f, COL_CARD_ALT);
    float fw = w * ratio;
    if (fw > 2.0f) {
        drawRoundedRect(x, y, fw, h, h * 0.5f, fillStart);
        if (fw > 10.0f) {
            drawGradientQuadH(x + h * 0.3f, y, fw - h * 0.6f, h, fillStart, 0.9f, fillEnd, 0.95f);
        }
    }
}

// ----------------------------------------------------------------------------
// Mini Vector Icons
// ----------------------------------------------------------------------------

void drawBookIcon(float x, float y, float size, const Color& col) {
    float halfW = size * 0.5f;
    float h = size * 0.72f;

    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(2.0f);
    // Left page
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y + 4);
    glVertex2f(x + halfW - 1, y + 7);
    glVertex2f(x + halfW - 1, y + h);
    glVertex2f(x, y + h - 3);
    glEnd();
    // Right page
    glBegin(GL_LINE_LOOP);
    glVertex2f(x + halfW + 1, y + 7);
    glVertex2f(x + size, y + 4);
    glVertex2f(x + size, y + h - 3);
    glVertex2f(x + halfW + 1, y + h);
    glEnd();
    glLineWidth(1.0f);
}

void drawMiniBarsIcon(float x, float y, float size, const Color& col) {
    drawRoundedRect(x,                y + size * 0.52f, size * 0.24f, size * 0.48f, 2.0f, col);
    drawRoundedRect(x + size * 0.38f, y + size * 0.16f, size * 0.24f, size * 0.84f, 2.0f, col);
    drawRoundedRect(x + size * 0.76f, y + size * 0.36f, size * 0.24f, size * 0.64f, 2.0f, col);
}

void drawMiniSearchIcon(float cx, float cy, float r, const Color& col) {
    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(1.6f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 18; i++) {
        float a = (2.0f * PI * i) / 18.0f;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(cx + r * 0.7f, cy + r * 0.7f);
    glVertex2f(cx + r * 1.55f, cy + r * 1.55f);
    glEnd();
    glLineWidth(1.0f);
}

void drawMiniCheckIcon(float x, float y, float size, const Color& col) {
    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(x,                y + size * 0.55f);
    glVertex2f(x + size * 0.38f, y + size * 0.90f);
    glVertex2f(x + size,         y + size * 0.15f);
    glEnd();
    glLineWidth(1.0f);
}

void drawMiniClockIcon(float cx, float cy, float r, const Color& col) {
    glColor4f(col.r, col.g, col.b, col.a);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 20; i++) {
        float a = (2.0f * PI * i) / 20.0f;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(cx, cy);
    glVertex2f(cx, cy - r * 0.58f);
    glVertex2f(cx, cy);
    glVertex2f(cx + r * 0.50f, cy + r * 0.15f);
    glEnd();
    glLineWidth(1.0f);
}

// ----------------------------------------------------------------------------
// Text Helpers
// ----------------------------------------------------------------------------

int getTextWidth(const char* text, void* font) {
    int width = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        width += glutBitmapWidth(font, (unsigned char)text[i]);
    }
    return width;
}

static int getApproxFontHeight(void* font) {
    if (font == GLUT_BITMAP_TIMES_ROMAN_24) return 18;
    if (font == GLUT_BITMAP_HELVETICA_18)   return 13;
    if (font == GLUT_BITMAP_9_BY_15)        return 11;
    if (font == GLUT_BITMAP_HELVETICA_12)   return 9;
    return 10;
}

void drawText(float x, float y, const char* text, void* font, const Color& col) {
    glColor4f(col.r, col.g, col.b, col.a);
    glRasterPos2f(x, y);
    for (int i = 0; text[i] != '\0'; i++) {
        glutBitmapCharacter(font, (unsigned char)text[i]);
    }
}

void drawTextCentered(const Rect& r, const char* text, void* font, const Color& col) {
    int tw = getTextWidth(text, font);
    int th = getApproxFontHeight(font);
    float tx = r.x + (r.w - tw) * 0.5f;
    float ty = r.y + (r.h + th) * 0.5f;
    drawText(tx, ty, text, font, col);
}

void drawTextClipped(float x, float y, const char* text, void* font, const Color& col, float maxWidth) {
    int fullWidth = getTextWidth(text, font);
    if (fullWidth <= maxWidth) {
        drawText(x, y, text, font, col);
        return;
    }

    char clipped[128];
    int dotsW = getTextWidth("...", font);
    int used = 0;
    int len = 0;

    while (text[len] != '\0' && len < (int)sizeof(clipped) - 4) {
        int cw = glutBitmapWidth(font, (unsigned char)text[len]);
        if (used + cw + dotsW > maxWidth) break;
        clipped[len] = text[len];
        used += cw;
        len++;
    }
    clipped[len++] = '.';
    clipped[len++] = '.';
    clipped[len++] = '.';
    clipped[len] = '\0';

    drawText(x, y, clipped, font, col);
}

// ----------------------------------------------------------------------------
// Widget Helpers
// ----------------------------------------------------------------------------

void drawButton(const Button& btn) {
    if (btn.style == BTN_NAV) {
        Color fg = COL_TEXT_MUTED;
        if (btn.active) {
            drawRoundedRect(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, 8.0f, COL_SIDEBAR_ACTIVE);
            drawRoundedBorder(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, 8.0f, COL_PRIMARY, 0.9f);
            drawRoundedRect(btn.rect.x, btn.rect.y + 8.0f, 3.5f, btn.rect.h - 16.0f, 2.0f, COL_LAVENDER);
            fg = COL_TEXT_DARK;
        } else if (btn.hovered) {
            drawRoundedRect(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, 8.0f, COL_SIDEBAR_HOVER);
            fg = COL_TEXT_DARK;
        } else {
            fg = COL_TEXT_MUTED;
        }
        drawCircleFilled(btn.rect.x + 18.0f, btn.rect.y + btn.rect.h * 0.5f, 3.2f,
                         btn.active ? COL_LAVENDER : (btn.hovered ? COL_CYAN : COL_TEXT_MUTED));
        drawText(btn.rect.x + 30.0f, btn.rect.y + btn.rect.h * 0.5f + 4.5f,
                 btn.label, GLUT_BITMAP_HELVETICA_12, fg);
        return;
    }

    Color bg = COL_CARD_ALT;
    Color fg = COL_TEXT_DARK;
    Color border = COL_BORDER;
    float radius = 8.0f;

    if (btn.style == BTN_PRIMARY) {
        bg = btn.hovered ? COL_PRIMARY_HOVER : COL_PRIMARY;
        border = COL_LAVENDER;
        fg = makeColor(255, 255, 255);
    } else if (btn.style == BTN_SUCCESS) {
        bg = btn.hovered ? COL_GREEN_HOVER : makeColor(20, 148, 108);
        border = COL_GREEN;
        fg = makeColor(255, 255, 255);
    } else if (btn.style == BTN_DANGER) {
        bg = btn.hovered ? COL_RED_HOVER : makeColor(186, 62, 118);
        border = COL_RED;
        fg = makeColor(255, 255, 255);
    } else if (btn.style == BTN_SECONDARY) {
        bg = btn.hovered ? COL_CARD_HOVER : COL_CARD_ALT;
        border = btn.hovered ? COL_BORDER_BRIGHT : COL_BORDER;
        fg = COL_TEXT_DARK;
    } else if (btn.style == BTN_CHIP) {
        radius = btn.rect.h * 0.5f;
        if (btn.active) {
            bg = COL_PRIMARY_SOFT;
            border = COL_PRIMARY;
            fg = COL_LAVENDER;
        } else {
            bg = btn.hovered ? COL_CARD_HOVER : COL_CARD_ALT;
            border = btn.hovered ? COL_BORDER_BRIGHT : COL_BORDER;
            fg = COL_TEXT_MUTED;
        }
    }

    drawRoundedRect(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, radius, bg);
    if (btn.style == BTN_PRIMARY) {
        drawGradientQuadV(btn.rect.x + 6.0f, btn.rect.y + 1.0f, btn.rect.w - 12.0f, btn.rect.h * 0.45f,
                          makeColor(255, 255, 255), 0.14f, makeColor(255, 255, 255), 0.0f);
    }
    drawRoundedBorder(btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, radius, border, btn.active ? 1.2f : 0.9f);
    drawTextCentered(btn.rect, btn.label, GLUT_BITMAP_HELVETICA_12, fg);
}

void drawBadge(float x, float y, float w, float h, const char* text, const Color& bg, const Color& fg) {
    Rect r = { x, y, w, h };
    Color borderCol = { fg.r, fg.g, fg.b, 0.7f };
    drawRoundedRect(x, y, w, h, h * 0.5f, bg);
    drawRoundedBorder(x, y, w, h, h * 0.5f, borderCol, 0.8f);
    drawTextCentered(r, text, GLUT_BITMAP_HELVETICA_12, fg);
}

void drawBanner(float x, float y, float w, float h, const char* message, bool isSuccess) {
    if (message[0] == '\0') return;
    Color bg = isSuccess ? COL_GREEN_BG : COL_RED_BG;
    Color fg = isSuccess ? COL_GREEN    : COL_RED;
    drawRoundedRect(x, y, w, h, 8.0f, bg);
    drawRoundedBorder(x, y, w, h, 8.0f, fg, 1.0f);
    drawTextClipped(x + 14.0f, y + h * 0.5f + 4.0f, message, GLUT_BITMAP_HELVETICA_12, fg, w - 28.0f);
}

void initTextBox(TextBox& tb, float x, float y, float w, float h,
                 const char* label, const char* placeholder,
                 int maxLen, bool digitsOnly) {
    tb.rect.x = x;
    tb.rect.y = y;
    tb.rect.w = w;
    tb.rect.h = h;
    tb.text[0] = '\0';
    tb.maxLen = (maxLen < 127) ? maxLen : 127;
    tb.focused = false;
    tb.digitsOnly = digitsOnly;

    int i = 0;
    while (label[i] != '\0' && i < 47) { tb.label[i] = label[i]; i++; }
    tb.label[i] = '\0';

    i = 0;
    while (placeholder[i] != '\0' && i < 63) { tb.placeholder[i] = placeholder[i]; i++; }
    tb.placeholder[i] = '\0';
}

void drawTextBox(const TextBox& tb, bool showCursor) {
    if (tb.label[0] != '\0') {
        drawText(tb.rect.x, tb.rect.y - 8.0f, tb.label, GLUT_BITMAP_HELVETICA_12,
                 tb.focused ? COL_LAVENDER : COL_TEXT_MUTED);
    }

    Color bg = tb.focused ? makeColor(23, 30, 52) : COL_CARD_ALT;
    Color border = tb.focused ? COL_PRIMARY : COL_BORDER;

    drawRoundedRect(tb.rect.x, tb.rect.y, tb.rect.w, tb.rect.h, 8.0f, bg);
    if (tb.focused) {
        drawRoundedBorder(tb.rect.x - 1.0f, tb.rect.y - 1.0f, tb.rect.w + 2.0f, tb.rect.h + 2.0f,
                          9.0f, border, 1.3f);
    } else {
        drawRoundedBorder(tb.rect.x, tb.rect.y, tb.rect.w, tb.rect.h, 8.0f, border, 1.0f);
    }

    float textX = tb.rect.x + 13.0f;
    float textY = tb.rect.y + tb.rect.h * 0.5f + 4.5f;

    if (tb.text[0] == '\0' && !tb.focused) {
        drawTextClipped(textX, textY, tb.placeholder, GLUT_BITMAP_HELVETICA_12,
                        makeColor(104, 119, 148), tb.rect.w - 26.0f);
    } else {
        const char* display = tb.text;
        int availW = (int)(tb.rect.w - 28.0f);
        while (*display != '\0' && getTextWidth(display, GLUT_BITMAP_HELVETICA_12) > availW) {
            display++;
        }
        drawText(textX, textY, display, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

        if (tb.focused && showCursor) {
            float cursorX = textX + getTextWidth(display, GLUT_BITMAP_HELVETICA_12) + 2.0f;
            drawRect(cursorX, tb.rect.y + 10.0f, 2.0f, tb.rect.h - 20.0f, COL_CYAN);
        }
    }
}

void handleTextBoxKey(TextBox& tb, unsigned char key) {
    int len = (int)strlen(tb.text);

    if (key == 8) {
        if (len > 0) {
            tb.text[len - 1] = '\0';
        }
        return;
    }

    // Ignore pipe '|' because books.txt uses '|' as the field separator
    if (key == '|') return;

    if (key < 32 || key > 126) return;
    if (tb.digitsOnly && !isdigit(key)) return;

    if (len < tb.maxLen) {
        tb.text[len] = (char)key;
        tb.text[len + 1] = '\0';
    }
}

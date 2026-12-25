// ============================================================================
//  main.cpp
//  Smart Library Management System - Dark Analytics OpenGL / FreeGLUT GUI
//  First-Semester Programming Fundamentals Lab Project (Pure Procedural C++)
//
//  Compile (MSYS2 UCRT64 / VS Code):
//    g++ -Wall -Wextra -std=c++17 main.cpp library.cpp gui.cpp -o SmartLibrary.exe -lfreeglut -lopengl32 -lglu32
// ============================================================================

#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "gui.h"
#include "library.h"

// ----------------------------------------------------------------------------
// Screen & Layout Constants
// ----------------------------------------------------------------------------
const int SCREEN_DASHBOARD    = 0;
const int SCREEN_ADD_BOOK     = 1;
const int SCREEN_VIEW_BOOKS   = 2;
const int SCREEN_SEARCH       = 3;
const int SCREEN_ISSUE_RETURN = 4;
const int SCREEN_FINE_CALC    = 5;

const int SIDEBAR_W = 230;
const int HEADER_H  = 68;
const int CONTENT_X = SIDEBAR_W + 24;
const int CONTENT_W = WINDOW_W - SIDEBAR_W - 48; // 842 px

const int VIEW_ROWS_PER_PAGE  = 7;
const int SEARCH_VISIBLE_ROWS = 5;
const int ISSUED_VISIBLE_ROWS = 5;

// Quick category presets & chart buckets
const int NUM_CATEGORIES  = 5;
const int NUM_CAT_BUCKETS = 6; // 5 known categories + "Other"

const char* CATEGORY_LIST[NUM_CATEGORIES] = {
    "Programming", "Science", "Math", "History", "Literature"
};
const char* CATEGORY_SHORT[NUM_CAT_BUCKETS] = {
    "Prog", "Sci", "Math", "Hist", "Lit", "Other"
};
const char* CATEGORY_FULL[NUM_CAT_BUCKETS] = {
    "Programming", "Science", "Math", "History", "Literature", "Other"
};

// ----------------------------------------------------------------------------
// Global Application State (procedural - no classes)
// ----------------------------------------------------------------------------
Book gBooks[MAX_BOOKS];
int  gBookCount = 0;

int   gCurrentScreen = SCREEN_DASHBOARD;
int   gWindowW = WINDOW_W;
int   gWindowH = WINDOW_H;
float gMouseX = 0.0f;
float gMouseY = 0.0f;

// Sidebar navigation & category quick-filters
const int NUM_NAV_BTNS = 6;
Button gNavButtons[NUM_NAV_BTNS];
Rect   gSidebarCatRects[NUM_CATEGORIES];
Rect   gHeaderSearchRect;

// Add Book screen state
TextBox gAddIdBox;
TextBox gAddTitleBox;
TextBox gAddAuthorBox;
TextBox gAddCategoryBox;
Button  gAddSaveBtn;
Button  gAddClearBtn;
Button  gCategoryChips[NUM_CATEGORIES];
char    gAddMsg[128] = "";
bool    gAddMsgOk = true;

// View All Books screen state
const int FILTER_ALL       = 0;
const int FILTER_AVAILABLE = 1;
const int FILTER_ISSUED    = 2;
int     gViewFilter = FILTER_ALL;
char    gViewCategoryFilter[CATEGORY_LEN] = "";
int     gViewPage = 0;
int     gViewSelectedIdx = 0;
Button  gFilterBtns[3];
Button  gPrevPageBtn;
Button  gNextPageBtn;
Button  gViewActionBtn;

// Search screen state
TextBox gSearchBox;
int     gSearchMode = SEARCH_BOTH;
int     gSearchResults[MAX_BOOKS];
int     gSearchCount = 0;
int     gSearchScroll = 0;
int     gSearchSelectedIdx = -1;
Button  gSearchModeBtns[3];
Button  gSearchBtn;
Button  gSearchClearBtn;
Button  gSearchActionBtn;

// Issue / Return screen state
int     gIssueTab = 0; // 0 = Issue Book, 1 = Return Book
TextBox gIssueIdBox;
TextBox gIssueStudentBox;
TextBox gIssueDateBox;
Button  gTabIssueBtn;
Button  gTabReturnBtn;
Button  gConfirmIssueBtn;
Button  gConfirmReturnBtn;
int     gIssuedScroll = 0;
char    gIssueMsg[128] = "";
bool    gIssueMsgOk = true;

// Fine Calculator screen state
TextBox    gFineDaysBox;
Button     gFineCalcBtn;
Button     gFineClearBtn;
Button     gFinePresets[5];
const int  PRESET_DAYS[5] = { 7, 14, 18, 25, 30 };
bool       gHasFineResult = false;
FineResult gFineResult;
char       gFineMsg[128] = "";

// Dashboard quick action buttons & data banner
Button gDashQuickBtns[6];
char   gDataBanner[128] = "";

// ----------------------------------------------------------------------------
// Analytics Helpers (live data computed from gBooks[])
// ----------------------------------------------------------------------------
static Color getCategoryColor(int bucketIdx) {
    switch (bucketIdx) {
        case 0: return COL_PRIMARY;
        case 1: return COL_CYAN;
        case 2: return COL_GREEN;
        case 3: return COL_RED;
        case 4: return COL_AMBER;
        default: return COL_LAVENDER;
    }
}

static Color getCategoryBgColor(int bucketIdx) {
    switch (bucketIdx) {
        case 0: return COL_PRIMARY_SOFT;
        case 1: return COL_CYAN_BG;
        case 2: return COL_GREEN_BG;
        case 3: return COL_RED_BG;
        case 4: return COL_AMBER_BG;
        default: return makeColor(38, 36, 72);
    }
}

static int getCategoryBucket(const char* category) {
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        if (equalsIgnoreCase(category, CATEGORY_LIST[i])) {
            return i;
        }
    }
    return NUM_CATEGORIES; // "Other"
}

static void computeCategoryCounts(int counts[NUM_CAT_BUCKETS]) {
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) counts[i] = 0;
    for (int i = 0; i < gBookCount; i++) {
        counts[getCategoryBucket(gBooks[i].category)]++;
    }
}

static void computeCategoryIssuedCounts(int issued[NUM_CAT_BUCKETS]) {
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) issued[i] = 0;
    for (int i = 0; i < gBookCount; i++) {
        if (gBooks[i].isIssued) {
            issued[getCategoryBucket(gBooks[i].category)]++;
        }
    }
}

static int buildTrendSeries(float availPts[6], float totalPts[6]) {
    const int n = 6;
    if (gBookCount == 0) {
        for (int i = 0; i < n; i++) {
            availPts[i] = 0.0f;
            totalPts[i] = 0.0f;
        }
        return n;
    }
    for (int i = 0; i < n; i++) {
        int endCount = ((i + 1) * gBookCount + n - 1) / n;
        if (endCount > gBookCount) endCount = gBookCount;
        int avail = 0;
        for (int j = 0; j < endCount; j++) {
            if (!gBooks[j].isIssued) avail++;
        }
        totalPts[i] = (float)endCount;
        availPts[i] = (float)avail;
    }
    return n;
}

// ----------------------------------------------------------------------------
// Data Visualization / Chart Widgets
// ----------------------------------------------------------------------------

// 1. Vertical Rounded Bar Chart ("Books by Category")
static void drawCategoryBarChart(float x, float y, float w, float h) {
    drawCard(x, y, w, h, 10.0f);
    drawText(x + 16.0f, y + 24.0f, "Books by Category", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
    drawText(x + w - 68.0f, y + 24.0f, "Live data", GLUT_BITMAP_HELVETICA_12, COL_CYAN);

    int counts[NUM_CAT_BUCKETS];
    computeCategoryCounts(counts);

    int maxVal = 1;
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
        if (counts[i] > maxVal) maxVal = counts[i];
    }

    float plotX = x + 16.0f;
    float plotY = y + 48.0f;
    float plotW = w - 32.0f;
    float plotH = h - 94.0f;

    // Horizontal subtle guide lines
    for (int g = 0; g <= 3; g++) {
        float gy = plotY + (plotH * g) / 3.0f;
        glColor4f(COL_BORDER.r, COL_BORDER.g, COL_BORDER.b, 0.55f);
        glBegin(GL_LINES);
        glVertex2f(plotX, gy);
        glVertex2f(plotX + plotW, gy);
        glEnd();
    }

    float slotW = plotW / NUM_CAT_BUCKETS;
    float barW  = slotW * 0.56f;

    for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
        float bx = plotX + i * slotW + (slotW - barW) * 0.5f;
        float ratio = (float)counts[i] / (float)maxVal;
        float bh = (counts[i] > 0) ? (plotH * (0.14f + 0.86f * ratio)) : 4.0f;
        float by = plotY + plotH - bh;

        // Faint background bar track
        drawRoundedRectAlpha(bx, plotY, barW, plotH, 5.0f, COL_CARD_ALT, 0.6f);

        Color topC = (i % 2 == 0) ? COL_LAVENDER : COL_CYAN;
        Color botC = (i % 2 == 0) ? COL_PRIMARY  : COL_INDIGO;
        if (counts[i] == 0) {
            topC = COL_BORDER;
            botC = COL_BORDER;
        } else if (bh > 8.0f) {
            drawRoundedRectAlpha(bx - 2.0f, by - 2.0f, barW + 4.0f, bh + 4.0f, 6.0f, topC, 0.16f);
        }

        drawRoundedRect(bx, by, barW, bh, 5.0f, botC);
        if (bh > 8.0f && counts[i] > 0) {
            drawGradientQuadV(bx + 1.0f, by + 1.0f, barW - 2.0f, bh - 3.0f, topC, 0.95f, botC, 0.85f);
            drawRoundedRectAlpha(bx + 1.5f, by + 1.0f, barW - 3.0f, 3.0f, 1.5f, makeColor(255, 255, 255), 0.35f);
        }

        // Count above bar
        char numTxt[12];
        snprintf(numTxt, sizeof(numTxt), "%d", counts[i]);
        Rect numR = { bx - 4.0f, by - 17.0f, barW + 8.0f, 14.0f };
        drawTextCentered(numR, numTxt, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

        // Short category label below bar
        Rect lblR = { plotX + i * slotW, plotY + plotH + 6.0f, slotW, 16.0f };
        drawTextCentered(lblR, CATEGORY_SHORT[i], GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    }

    float ly = y + h - 18.0f;
    drawCircleFilled(x + 20.0f, ly + 2.0f, 3.5f, COL_PRIMARY);
    drawText(x + 28.0f, ly + 5.0f, "Primary", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawCircleFilled(x + 92.0f, ly + 2.0f, 3.5f, COL_CYAN);
    drawText(x + 100.0f, ly + 5.0f, "Alternate", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
}

// 2. Smooth Line / Area Trend Chart ("Catalog & Availability Trend")
static void drawCatalogTrendChart(float x, float y, float w, float h) {
    drawCard(x, y, w, h, 10.0f);
    drawText(x + 16.0f, y + 21.0f, "Catalog & Availability Trend", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

    float availPts[6], totalPts[6];
    int n = buildTrendSeries(availPts, totalPts);
    float maxY = (totalPts[n - 1] > 1.0f) ? totalPts[n - 1] : 1.0f;

    float px = x + 18.0f;
    float py = y + 34.0f;
    float pw = w - 36.0f;
    float ph = h - 54.0f;

    for (int g = 0; g <= 2; g++) {
        float gy = py + (ph * g) / 2.0f;
        glColor4f(COL_BORDER.r, COL_BORDER.g, COL_BORDER.b, 0.55f);
        glBegin(GL_LINES);
        glVertex2f(px, gy);
        glVertex2f(px + pw, gy);
        glEnd();
    }

    float stepX = pw / (float)(n - 1);

    // Translucent violet area fill under total curve
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i < n; i++) {
        float vx = px + i * stepX;
        float vy = py + ph - (totalPts[i] / maxY) * (ph - 6.0f);
        glColor4f(COL_PRIMARY.r, COL_PRIMARY.g, COL_PRIMARY.b, 0.28f);
        glVertex2f(vx, vy);
        glColor4f(COL_PRIMARY.r, COL_PRIMARY.g, COL_PRIMARY.b, 0.02f);
        glVertex2f(vx, py + ph);
    }
    glEnd();

    glEnable(GL_LINE_SMOOTH);
    glLineWidth(2.2f);
    glColor3f(COL_LAVENDER.r, COL_LAVENDER.g, COL_LAVENDER.b);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < n; i++) {
        float vx = px + i * stepX;
        float vy = py + ph - (totalPts[i] / maxY) * (ph - 6.0f);
        glVertex2f(vx, vy);
    }
    glEnd();

    glLineWidth(1.8f);
    glColor3f(COL_CYAN.r, COL_CYAN.g, COL_CYAN.b);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < n; i++) {
        float vx = px + i * stepX;
        float vy = py + ph - (availPts[i] / maxY) * (ph - 6.0f);
        glVertex2f(vx, vy);
    }
    glEnd();
    glLineWidth(1.0f);
    glDisable(GL_LINE_SMOOTH);

    const char* batchLbl[6] = { "B1", "B2", "B3", "B4", "B5", "Now" };
    for (int i = 0; i < n; i++) {
        float vx = px + i * stepX;
        float vyT = py + ph - (totalPts[i] / maxY) * (ph - 6.0f);
        float vyA = py + ph - (availPts[i] / maxY) * (ph - 6.0f);
        drawCircleFilled(vx, vyT, 3.2f, COL_LAVENDER);
        drawCircleFilled(vx, vyA, 2.8f, COL_CYAN);
        Rect lblR = { vx - 14.0f, py + ph + 3.0f, 28.0f, 12.0f };
        drawTextCentered(lblR, batchLbl[i], GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    }
}

// 3. Multi-Segment Donut Chart ("Collection Share")
static void drawCategoryDonutCard(float x, float y, float w, float h, const LibraryStats& stats) {
    drawCard(x, y, w, h, 10.0f);
    drawText(x + 16.0f, y + 24.0f, "Collection Share", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

    int counts[NUM_CAT_BUCKETS];
    computeCategoryCounts(counts);

    float cx = x + w * 0.5f;
    float cy = y + 84.0f;
    float outerR = 46.0f;
    float innerR = 30.0f;

    drawArcRing(cx, cy, innerR, outerR, 0.0f, 360.0f, COL_CARD_ALT, 1.0f, 48);

    if (stats.totalBooks > 0) {
        float curDeg = -90.0f;
        for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
            if (counts[i] == 0) continue;
            float sweep = (360.0f * counts[i]) / (float)stats.totalBooks;
            float gap = (sweep > 10.0f) ? 3.0f : 0.0f;
            drawArcRing(cx, cy, innerR, outerR, curDeg + gap * 0.5f, curDeg + sweep - gap * 0.5f,
                        getCategoryColor(i), 0.96f, 28);
            curDeg += sweep;
        }
    }

    char totalStr[16];
    snprintf(totalStr, sizeof(totalStr), "%d", stats.totalBooks);
    Rect tLblR = { cx - 28.0f, cy - 16.0f, 56.0f, 12.0f };
    Rect tValR = { cx - 28.0f, cy - 4.0f,  56.0f, 24.0f };
    drawTextCentered(tLblR, "TOTAL", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawTextCentered(tValR, totalStr, GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);

    float legStartY = y + 144.0f;
    float colW = (w - 28.0f) * 0.5f;
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
        int col = i % 2;
        int row = i / 2;
        float lx = x + 16.0f + col * colW;
        float ly = legStartY + row * 21.0f;

        drawCircleFilled(lx + 4.0f, ly + 4.0f, 4.0f, getCategoryColor(i));
        int pct = (stats.totalBooks > 0) ? (counts[i] * 100 / stats.totalBooks) : 0;
        char txt[32];
        snprintf(txt, sizeof(txt), "%s %d%%", CATEGORY_SHORT[i], pct);
        drawText(lx + 13.0f, ly + 8.0f, txt, GLUT_BITMAP_HELVETICA_12,
                 counts[i] > 0 ? COL_TEXT_LIGHT : COL_TEXT_MUTED);
    }
}

// 4. Horizontal Progress Bars Card ("Category Breakdown" + Availability split)
static void drawCategoryHorizontalBars(float x, float y, float w, float h, const LibraryStats& stats) {
    drawCard(x, y, w, h, 10.0f);
    drawText(x + 16.0f, y + 24.0f, "Category Breakdown", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
    drawText(x + w - 92.0f, y + 24.0f, "Issued / Total", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    int counts[NUM_CAT_BUCKETS];
    int issued[NUM_CAT_BUCKETS];
    computeCategoryCounts(counts);
    computeCategoryIssuedCounts(issued);

    int maxVal = 1;
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
        if (counts[i] > maxVal) maxVal = counts[i];
    }

    float barX = x + 108.0f;
    float barW = w - 168.0f;
    for (int i = 0; i < NUM_CAT_BUCKETS; i++) {
        float ry = y + 42.0f + i * 24.0f;
        Color c = getCategoryColor(i);
        drawCircleFilled(x + 20.0f, ry + 6.0f, 3.6f, c);
        drawTextClipped(x + 30.0f, ry + 10.0f, CATEGORY_FULL[i], GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT, 74.0f);

        float ratio = (float)counts[i] / (float)maxVal;
        drawProgressBar(barX, ry + 2.0f, barW, 8.0f, ratio, c, COL_LAVENDER);

        char stat[20];
        snprintf(stat, sizeof(stat), "%d/%d", issued[i], counts[i]);
        drawText(barX + barW + 10.0f, ry + 10.0f, stat, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
    }

    // Bottom Availability Split Bar
    float splitY = y + h - 52.0f;
    drawRect(x + 16.0f, splitY - 6.0f, w - 32.0f, 1.0f, COL_BORDER);

    int availPct  = (stats.totalBooks > 0) ? (stats.availableBooks * 100 / stats.totalBooks) : 0;
    int issuedPct = (stats.totalBooks > 0) ? (100 - availPct) : 0;

    char leftTxt[32], rightTxt[32];
    snprintf(leftTxt,  sizeof(leftTxt),  "Available %d%%", availPct);
    snprintf(rightTxt, sizeof(rightTxt), "Issued %d%%", issuedPct);
    drawText(x + 16.0f, splitY + 14.0f, leftTxt,  GLUT_BITMAP_HELVETICA_12, COL_GREEN);
    drawText(x + w - 84.0f, splitY + 14.0f, rightTxt, GLUT_BITMAP_HELVETICA_12, COL_RED);

    float fullW = w - 32.0f;
    drawRoundedRect(x + 16.0f, splitY + 24.0f, fullW, 10.0f, 5.0f, COL_RED_BG);
    float availW = (stats.totalBooks > 0) ? (fullW * stats.availableBooks / (float)stats.totalBooks) : 0.0f;
    if (availW > 2.0f) {
        drawRoundedRect(x + 16.0f, splitY + 24.0f, availW, 10.0f, 5.0f, COL_GREEN);
    }
    if (fullW - availW > 2.0f) {
        drawRoundedRect(x + 16.0f + availW, splitY + 24.0f, fullW - availW, 10.0f, 5.0f, COL_RED);
    }
}

// 5. BookOrbit-style subtle luminous wave across background (Librarian feel)
static void drawAmbientGlowWave() {
    const int steps = 40;
    float startX = (float)SIDEBAR_W;
    float spanW  = (float)(WINDOW_W - SIDEBAR_W);

    // Upper-right soft radial-like glow wash
    drawGradientQuadV(startX, (float)HEADER_H, spanW, 210.0f,
                      COL_PRIMARY, 0.11f, COL_BG, 0.0f);

    // Sweeping translucent violet/indigo ribbon wave across lower canvas
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float x = startX + t * spanW;
        float centerY = 585.0f - 105.0f * sinf(t * 2.4f + 0.35f);
        float halfH = 52.0f + 22.0f * sinf(t * 3.14159f);
        glColor4f(COL_PRIMARY.r, COL_PRIMARY.g, COL_PRIMARY.b, 0.0f);
        glVertex2f(x, centerY - halfH);
        glColor4f(COL_LAVENDER.r, COL_LAVENDER.g, COL_LAVENDER.b, 0.085f);
        glVertex2f(x, centerY);
    }
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float x = startX + t * spanW;
        float centerY = 585.0f - 105.0f * sinf(t * 2.4f + 0.35f);
        float halfH = 52.0f + 22.0f * sinf(t * 3.14159f);
        glColor4f(COL_LAVENDER.r, COL_LAVENDER.g, COL_LAVENDER.b, 0.085f);
        glVertex2f(x, centerY);
        glColor4f(COL_INDIGO.r, COL_INDIGO.g, COL_INDIGO.b, 0.0f);
        glVertex2f(x, centerY + halfH);
    }
    glEnd();
}

// Helper: splits a title neatly into 2 lines for miniature book covers
static void drawCoverTitle2Lines(float x, float y, const char* title, float maxW) {
    char line1[64] = "";
    char line2[64] = "";
    int len = (int)strlen(title);

    if (getTextWidth(title, GLUT_BITMAP_HELVETICA_12) <= maxW) {
        drawText(x, y, title, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
        return;
    }

    int split = 0;
    int lastSpace = -1;
    int usedW = 0;
    while (split < len && split < 60) {
        if (title[split] == ' ') lastSpace = split;
        int cw = glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, (unsigned char)title[split]);
        if (usedW + cw > maxW) break;
        usedW += cw;
        split++;
    }
    int cut = (lastSpace > 0) ? lastSpace : split;
    if (cut <= 0) cut = 1;

    int i = 0;
    while (i < cut && i < 63) { line1[i] = title[i]; i++; }
    line1[i] = '\0';

    const char* rest = title + cut;
    while (*rest == ' ') rest++;
    safeCopy(line2, rest, (int)sizeof(line2));

    drawTextClipped(x, y,        line1, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, maxW);
    if (line2[0] != '\0') {
        drawTextClipped(x, y + 15.0f, line2, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, maxW);
    }
}

// 6. BookOrbit-style procedural Book Cover Cards Shelf ("Recently Added")
static void drawRecentlyAddedShelf(float x, float y, float w, float h) {
    drawCard(x, y, w, h, 10.0f);
    drawText(x + 16.0f, y + 23.0f, "Recently Added", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

    // Count pill next to heading (BookOrbit style)
    char cntTxt[12];
    snprintf(cntTxt, sizeof(cntTxt), "%d", gBookCount);
    drawRoundedRect(x + 114.0f, y + 10.0f, 26.0f, 17.0f, 8.5f, COL_CARD_ALT);
    Rect cntR = { x + 114.0f, y + 10.0f, 26.0f, 17.0f };
    drawTextCentered(cntR, cntTxt, GLUT_BITMAP_HELVETICA_12, COL_LAVENDER);

    drawText(x + w - 138.0f, y + 23.0f, "Click cover to inspect", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawRect(x + 14.0f, y + 34.0f, w - 28.0f, 1.0f, COL_BORDER);

    int showCount = (gBookCount < 4) ? gBookCount : 4;
    if (showCount == 0) {
        drawText(x + 20.0f, y + 90.0f, "No books in catalog yet. Click '+ Add Book' to get started!",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        return;
    }

    float padX = 14.0f;
    float gap  = 12.0f;
    float cw   = (w - 2.0f * padX - 3.0f * gap) / 4.0f; // ~105.5 px
    float cy   = y + 46.0f;
    float ch   = 158.0f;

    Color topGrad[6] = {
        makeColor(68, 52, 168),   // Programming: indigo-violet
        makeColor(24, 98, 152),   // Science: ocean-cyan
        makeColor(20, 118, 96),   // Math: emerald-teal
        makeColor(142, 42, 92),   // History: plum-rose
        makeColor(146, 88, 26),   // Literature: warm amber
        makeColor(92, 54, 150)    // Other: lavender-purple
    };
    Color botGrad[6] = {
        makeColor(22, 18, 58),
        makeColor(12, 34, 62),
        makeColor(10, 40, 42),
        makeColor(44, 16, 36),
        makeColor(48, 28, 12),
        makeColor(28, 18, 52)
    };

    for (int r = 0; r < showCount; r++) {
        int idx = gBookCount - 1 - r;
        const Book& b = gBooks[idx];
        int bkt = getCategoryBucket(b.category);
        Color accent = getCategoryColor(bkt);

        float cx = x + padX + r * (cw + gap);
        Rect hitRect = { cx, cy, cw, ch + 26.0f };
        bool hov = pointInRect(gMouseX, gMouseY, hitRect);

        // Cover drop shadow
        drawRoundedRectAlpha(cx + 2.0f, cy + 4.0f, cw, ch, 8.0f, makeColor(2, 4, 10), 0.55f);

        // Base rounded cover with rich category vertical gradient
        drawRoundedRect(cx, cy, cw, ch, 8.0f, botGrad[bkt]);
        drawGradientQuadV(cx + 2.0f, cy + 2.0f, cw - 4.0f, ch - 4.0f,
                          topGrad[bkt], 0.96f, botGrad[bkt], 0.96f);

        // Subtle left spine strip + crease line
        drawRoundedRectAlpha(cx, cy + 2.0f, 5.5f, ch - 4.0f, 3.0f, makeColor(255, 255, 255), 0.14f);
        drawRect(cx + 6.5f, cy + 3.0f, 1.0f, ch - 6.0f, makeColor(0, 0, 0, 0.25f));

        // Decorative geometric orbit ring on cover art
        drawArcRing(cx + cw - 20.0f, cy + 44.0f, 13.0f, 18.0f, 0.0f, 360.0f, accent, 0.22f, 24);
        drawCircleFilled(cx + cw - 12.0f, cy + 31.0f, 2.5f, makeColor(255, 255, 255), 0.55f, 14);

        // Top ID pill + live status dot
        drawRoundedRectAlpha(cx + 11.0f, cy + 9.0f, 44.0f, 16.0f, 5.0f, makeColor(8, 12, 22), 0.62f);
        Rect idR = { cx + 11.0f, cy + 9.0f, 44.0f, 16.0f };
        drawTextCentered(idR, b.id, GLUT_BITMAP_HELVETICA_12, COL_CYAN);
        drawCircleFilled(cx + cw - 13.0f, cy + 17.0f, 4.0f, b.isIssued ? COL_RED : COL_GREEN, 1.0f, 16);

        // Wrapped Title + Author
        drawCoverTitle2Lines(cx + 12.0f, cy + 68.0f, b.title, cw - 20.0f);
        drawTextClipped(cx + 12.0f, cy + 106.0f, b.author, GLUT_BITMAP_HELVETICA_12,
                        makeColor(203, 213, 225, 0.85f), cw - 20.0f);

        // Bottom category chip on cover
        drawRoundedRectAlpha(cx + 10.0f, cy + ch - 26.0f, cw - 18.0f, 17.0f, 4.5f,
                             makeColor(8, 12, 22), 0.65f);
        Rect catR = { cx + 10.0f, cy + ch - 26.0f, cw - 18.0f, 17.0f };
        drawTextCentered(catR, CATEGORY_SHORT[bkt], GLUT_BITMAP_HELVETICA_12, accent);

        // Outer border (bright luminous highlight on hover)
        if (hov) {
            drawRoundedRectAlpha(cx, cy, cw, ch, 8.0f, makeColor(255, 255, 255), 0.08f);
            drawRoundedBorder(cx - 0.5f, cy - 0.5f, cw + 1.0f, ch + 1.0f, 8.5f, COL_LAVENDER, 1.6f);
        } else {
            drawRoundedBorder(cx, cy, cw, ch, 8.0f, makeColor(255, 255, 255, 0.16f), 1.0f);
        }

        // Status badge neatly underneath each cover
        drawBadge(cx + 14.0f, cy + ch + 7.0f, cw - 28.0f, 18.0f,
                  b.isIssued ? "Issued" : "Avail",
                  b.isIssued ? COL_RED_BG : COL_GREEN_BG,
                  b.isIssued ? COL_RED : COL_GREEN);
    }

    if (gDataBanner[0] != '\0') {
        drawTextClipped(x + 16.0f, y + h - 9.0f, gDataBanner,
                        GLUT_BITMAP_HELVETICA_12, makeColor(104, 119, 148), w - 32.0f);
    }
}

// ----------------------------------------------------------------------------
// App State Helper Functions
// ----------------------------------------------------------------------------
static void makeBtn(Button& b, float x, float y, float w, float h, const char* label, int style) {
    b.rect.x = x;
    b.rect.y = y;
    b.rect.w = w;
    b.rect.h = h;
    safeCopy(b.label, label, (int)sizeof(b.label));
    b.style = style;
    b.hovered = false;
    b.active = false;
}

static void unfocusAllInputs() {
    gAddIdBox.focused = false;
    gAddTitleBox.focused = false;
    gAddAuthorBox.focused = false;
    gAddCategoryBox.focused = false;
    gSearchBox.focused = false;
    gIssueIdBox.focused = false;
    gIssueStudentBox.focused = false;
    gIssueDateBox.focused = false;
    gFineDaysBox.focused = false;
}

static void switchScreen(int newScreen) {
    gCurrentScreen = newScreen;
    unfocusAllInputs();

    if (newScreen == SCREEN_SEARCH) {
        gSearchBox.focused = true;
        gSearchCount = searchBooks(gBooks, gBookCount, gSearchBox.text, gSearchMode, gSearchResults, MAX_BOOKS);
        if (gSearchCount > 0 && gSearchSelectedIdx < 0) {
            gSearchSelectedIdx = gSearchResults[0];
        }
    } else if (newScreen == SCREEN_ADD_BOOK) {
        gAddIdBox.focused = true;
    } else if (newScreen == SCREEN_ISSUE_RETURN) {
        gIssueIdBox.focused = true;
        if (isBlankText(gIssueDateBox.text)) {
            getTodayDate(gIssueDateBox.text, DATE_LEN);
        }
    } else if (newScreen == SCREEN_FINE_CALC) {
        gFineDaysBox.focused = true;
    } else if (newScreen == SCREEN_VIEW_BOOKS) {
        if (gBookCount > 0 && (gViewSelectedIdx < 0 || gViewSelectedIdx >= gBookCount)) {
            gViewSelectedIdx = 0;
        }
    }
}

static void jumpToIssueOrReturn(int bookIdx) {
    if (bookIdx < 0 || bookIdx >= gBookCount) return;
    safeCopy(gIssueIdBox.text, gBooks[bookIdx].id, ID_LEN);
    gIssueTab = gBooks[bookIdx].isIssued ? 1 : 0;
    gIssueMsg[0] = '\0';
    getTodayDate(gIssueDateBox.text, DATE_LEN);
    switchScreen(SCREEN_ISSUE_RETURN);
    if (gIssueTab == 0) {
        gIssueIdBox.focused = false;
        gIssueStudentBox.focused = true;
    }
}

static int buildFilteredBookList(int indices[], int maxCount) {
    int count = 0;
    for (int i = 0; i < gBookCount && count < maxCount; i++) {
        bool keep = true;
        if (gViewFilter == FILTER_AVAILABLE && gBooks[i].isIssued) keep = false;
        if (gViewFilter == FILTER_ISSUED && !gBooks[i].isIssued) keep = false;
        if (gViewCategoryFilter[0] != '\0' && !equalsIgnoreCase(gBooks[i].category, gViewCategoryFilter)) {
            keep = false;
        }
        if (keep) indices[count++] = i;
    }
    return count;
}

static int buildIssuedBookList(int indices[], int maxCount) {
    int count = 0;
    for (int i = 0; i < gBookCount && count < maxCount; i++) {
        if (gBooks[i].isIssued) indices[count++] = i;
    }
    return count;
}

static void runSearchRefresh() {
    gSearchCount = searchBooks(gBooks, gBookCount, gSearchBox.text, gSearchMode, gSearchResults, MAX_BOOKS);
    gSearchScroll = 0;
    gSearchSelectedIdx = (gSearchCount > 0) ? gSearchResults[0] : -1;
}

static void submitAddBook() {
    gAddMsgOk = addBook(gBooks, gBookCount,
                        gAddIdBox.text, gAddTitleBox.text,
                        gAddAuthorBox.text, gAddCategoryBox.text,
                        gAddMsg, (int)sizeof(gAddMsg));
    if (gAddMsgOk) {
        gAddIdBox.text[0] = '\0';
        gAddTitleBox.text[0] = '\0';
        gAddAuthorBox.text[0] = '\0';
        gAddCategoryBox.text[0] = '\0';
        gAddIdBox.focused = true;
        gAddTitleBox.focused = false;
        gAddAuthorBox.focused = false;
        gAddCategoryBox.focused = false;
        gViewSelectedIdx = gBookCount - 1;
    }
}

static void submitIssueOrReturn() {
    if (gIssueTab == 0) {
        gIssueMsgOk = issueBook(gBooks, gBookCount,
                                gIssueIdBox.text, gIssueStudentBox.text,
                                gIssueDateBox.text,
                                gIssueMsg, (int)sizeof(gIssueMsg));
        if (gIssueMsgOk) {
            gIssueStudentBox.text[0] = '\0';
        }
    } else {
        gIssueMsgOk = returnBook(gBooks, gBookCount,
                                 gIssueIdBox.text,
                                 gIssueMsg, (int)sizeof(gIssueMsg));
        if (gIssueMsgOk) {
            gIssueIdBox.text[0] = '\0';
        }
    }
}

static void submitFineCalc() {
    int days = 0;
    if (!parsePositiveInt(gFineDaysBox.text, days)) {
        gHasFineResult = false;
        safeCopy(gFineMsg, "Please enter a valid whole number of days (e.g. 18).", (int)sizeof(gFineMsg));
        return;
    }
    gFineMsg[0] = '\0';
    gFineResult = calculateLateFine(days);
    gHasFineResult = true;
}

// ----------------------------------------------------------------------------
// UI Layout Initialization
// ----------------------------------------------------------------------------
static void initUI() {
    const char* navLabels[NUM_NAV_BTNS] = {
        "Dashboard", "Add Book", "View All Books",
        "Search Book", "Issue / Return", "Fine Calculator"
    };
    for (int i = 0; i < NUM_NAV_BTNS; i++) {
        makeBtn(gNavButtons[i], 14.0f, 92.0f + i * 41.0f, SIDEBAR_W - 28.0f, 34.0f, navLabels[i], BTN_NAV);
    }

    for (int i = 0; i < NUM_CATEGORIES; i++) {
        gSidebarCatRects[i].x = 14.0f;
        gSidebarCatRects[i].y = 374.0f + i * 32.0f;
        gSidebarCatRects[i].w = SIDEBAR_W - 28.0f;
        gSidebarCatRects[i].h = 28.0f;
    }

    gHeaderSearchRect.x = WINDOW_W - 392.0f;
    gHeaderSearchRect.y = 18.0f;
    gHeaderSearchRect.w = 178.0f;
    gHeaderSearchRect.h = 32.0f;

    // Dashboard compact Quick Actions (inside center-bottom card: 2 cols x 3 rows)
    float qaX = CONTENT_X + 278.0f + 14.0f;
    float qaY = 300.0f;
    float qaW = 282.0f;
    float bw = (qaW - 34.0f) / 2.0f;
    const char* quickLabels[6] = {
        "+ Add Book", "View All",
        "Search",     "Issue Book",
        "Return",     "Fine Calc"
    };
    int quickStyles[6] = { BTN_PRIMARY, BTN_SECONDARY, BTN_SECONDARY, BTN_SUCCESS, BTN_DANGER, BTN_SECONDARY };
    for (int i = 0; i < 6; i++) {
        int col = i % 2;
        int row = i / 2;
        makeBtn(gDashQuickBtns[i],
                qaX + 12.0f + col * (bw + 10.0f),
                qaY + 26.0f + row * 24.0f,
                bw, 20.0f, quickLabels[i], quickStyles[i]);
    }

    // Add Book inputs
    float formX = CONTENT_X + 26.0f;
    initTextBox(gAddIdBox,       formX,          164.0f, 220.0f, 38.0f, "Book ID *", "e.g. B119", ID_LEN - 1);
    initTextBox(gAddTitleBox,    formX + 240.0f, 164.0f, CONTENT_W - 292.0f, 38.0f, "Book Title *", "e.g. The Pragmatic Programmer", TITLE_LEN - 1);
    initTextBox(gAddAuthorBox,   formX,          242.0f, 370.0f, 38.0f, "Author Name *", "e.g. Andrew Hunt", AUTHOR_LEN - 1);
    initTextBox(gAddCategoryBox, formX + 390.0f, 242.0f, CONTENT_W - 442.0f, 38.0f, "Category *", "Select below or type custom", CATEGORY_LEN - 1);

    float chipX = formX + 390.0f;
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        float cw = (i == 0) ? 94.0f : (i == 4 ? 82.0f : 66.0f);
        makeBtn(gCategoryChips[i], chipX, 290.0f, cw, 28.0f, CATEGORY_LIST[i], BTN_CHIP);
        chipX += cw + 8.0f;
        if (i == 3) chipX = formX + 390.0f;
    }
    gCategoryChips[4].rect.x = formX + 390.0f;
    gCategoryChips[4].rect.y = 326.0f;
    gCategoryChips[4].rect.w = 84.0f;

    makeBtn(gAddSaveBtn,  formX,          380.0f, 184.0f, 40.0f, "Save Book to File", BTN_PRIMARY);
    makeBtn(gAddClearBtn, formX + 198.0f, 380.0f, 128.0f, 40.0f, "Clear Form",        BTN_SECONDARY);

    // View All Books controls
    makeBtn(gFilterBtns[0], CONTENT_X,          92.0f,  74.0f, 30.0f, "All",       BTN_CHIP);
    makeBtn(gFilterBtns[1], CONTENT_X + 82.0f,  92.0f,  98.0f, 30.0f, "Available", BTN_CHIP);
    makeBtn(gFilterBtns[2], CONTENT_X + 188.0f, 92.0f,  82.0f, 30.0f, "Issued",    BTN_CHIP);

    makeBtn(gPrevPageBtn,   CONTENT_X,                   438.0f, 110.0f, 32.0f, "< Previous", BTN_SECONDARY);
    makeBtn(gNextPageBtn,   CONTENT_X + CONTENT_W - 96.0f, 438.0f, 96.0f, 32.0f, "Next >",    BTN_SECONDARY);
    makeBtn(gViewActionBtn, CONTENT_X + 20.0f,           624.0f, 158.0f, 32.0f, "Issue Book", BTN_PRIMARY);

    // Search screen controls
    initTextBox(gSearchBox, CONTENT_X + 20.0f, 126.0f, CONTENT_W - 252.0f, 38.0f,
                "Search by Book ID or Title", "Type ID (e.g. B105) or keyword...", TITLE_LEN - 1);
    makeBtn(gSearchBtn,      CONTENT_X + CONTENT_W - 218.0f, 126.0f, 102.0f, 38.0f, "Search", BTN_PRIMARY);
    makeBtn(gSearchClearBtn, CONTENT_X + CONTENT_W - 108.0f, 126.0f, 88.0f,  38.0f, "Clear",  BTN_SECONDARY);

    makeBtn(gSearchModeBtns[0], CONTENT_X + 20.0f,  174.0f, 106.0f, 28.0f, "ID or Title", BTN_CHIP);
    makeBtn(gSearchModeBtns[1], CONTENT_X + 134.0f, 174.0f, 82.0f,  28.0f, "ID Only",     BTN_CHIP);
    makeBtn(gSearchModeBtns[2], CONTENT_X + 224.0f, 174.0f, 92.0f,  28.0f, "Title Only",  BTN_CHIP);
    makeBtn(gSearchActionBtn,   CONTENT_X + 20.0f,  624.0f, 158.0f, 32.0f, "Issue Book",  BTN_PRIMARY);

    // Issue / Return controls
    makeBtn(gTabIssueBtn,  CONTENT_X,          92.0f, 158.0f, 34.0f, "Issue Book",  BTN_CHIP);
    makeBtn(gTabReturnBtn, CONTENT_X + 170.0f, 92.0f, 158.0f, 34.0f, "Return Book", BTN_CHIP);

    initTextBox(gIssueIdBox,      CONTENT_X + 26.0f, 194.0f, 220.0f, 38.0f, "Book ID *", "e.g. B101", ID_LEN - 1);
    initTextBox(gIssueStudentBox, CONTENT_X + 26.0f, 270.0f, 360.0f, 38.0f, "Student Name *", "e.g. Hamza Raza", STUDENT_LEN - 1);
    initTextBox(gIssueDateBox,    CONTENT_X + 26.0f, 346.0f, 220.0f, 38.0f, "Issue Date (YYYY-MM-DD)", "YYYY-MM-DD", DATE_LEN - 1);
    getTodayDate(gIssueDateBox.text, DATE_LEN);

    makeBtn(gConfirmIssueBtn,  CONTENT_X + 26.0f, 410.0f, 188.0f, 40.0f, "Confirm Issue",  BTN_SUCCESS);
    makeBtn(gConfirmReturnBtn, CONTENT_X + 26.0f, 260.0f, 188.0f, 40.0f, "Confirm Return", BTN_DANGER);

    // Fine Calculator controls
    initTextBox(gFineDaysBox, CONTENT_X + 26.0f, 224.0f, 240.0f, 40.0f,
                "Number of Days Book Was Kept", "e.g. 20", 5, true);
    makeBtn(gFineCalcBtn,  CONTENT_X + 282.0f, 224.0f, 160.0f, 40.0f, "Calculate Fine", BTN_PRIMARY);
    makeBtn(gFineClearBtn, CONTENT_X + 454.0f, 224.0f, 110.0f, 40.0f, "Clear",          BTN_SECONDARY);

    for (int i = 0; i < 5; i++) {
        char plabel[16];
        snprintf(plabel, sizeof(plabel), "%d days", PRESET_DAYS[i]);
        makeBtn(gFinePresets[i], CONTENT_X + 26.0f + i * 86.0f, 282.0f, 76.0f, 28.0f, plabel, BTN_CHIP);
    }

    gSearchCount = searchBooks(gBooks, gBookCount, "", SEARCH_BOTH, gSearchResults, MAX_BOOKS);
    if (gSearchCount > 0) gSearchSelectedIdx = gSearchResults[0];
}

// ----------------------------------------------------------------------------
// Shared Dark Chrome (Sidebar + Header + Details/Recommendations)
// ----------------------------------------------------------------------------
static void drawSidebar(const LibraryStats& stats) {
    drawRect(0.0f, 0.0f, SIDEBAR_W, WINDOW_H, COL_SIDEBAR);
    drawGradientQuadV(0.0f, 0.0f, SIDEBAR_W, 130.0f, COL_PRIMARY, 0.12f, COL_SIDEBAR, 0.0f);
    drawRect(SIDEBAR_W - 1.0f, 0.0f, 1.0f, WINDOW_H, COL_BORDER);

    // Logo Badge
    drawRoundedRect(18.0f, 18.0f, 38.0f, 38.0f, 10.0f, COL_PRIMARY);
    drawGradientQuadV(24.0f, 19.0f, 26.0f, 16.0f, COL_LAVENDER, 0.35f, COL_PRIMARY, 0.0f);
    drawBookIcon(26.5f, 26.0f, 21.0f, makeColor(255, 255, 255));
    drawText(66.0f, 34.0f, "SmartLib", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    drawText(66.0f, 50.0f, "LIBRARY ANALYTICS", GLUT_BITMAP_HELVETICA_12, COL_LAVENDER);

    drawText(20.0f, 80.0f, "MENU", GLUT_BITMAP_HELVETICA_12, makeColor(104, 119, 148));

    for (int i = 0; i < NUM_NAV_BTNS; i++) {
        gNavButtons[i].active = (gCurrentScreen == i);
        drawButton(gNavButtons[i]);
    }

    drawRect(18.0f, 346.0f, SIDEBAR_W - 36.0f, 1.0f, COL_BORDER);
    drawText(20.0f, 366.0f, "CATEGORIES", GLUT_BITMAP_HELVETICA_12, makeColor(104, 119, 148));

    int counts[NUM_CAT_BUCKETS];
    computeCategoryCounts(counts);

    for (int i = 0; i < NUM_CATEGORIES; i++) {
        Rect r = gSidebarCatRects[i];
        bool activeCat = (gCurrentScreen == SCREEN_VIEW_BOOKS) &&
                         (gViewCategoryFilter[0] != '\0') &&
                         equalsIgnoreCase(gViewCategoryFilter, CATEGORY_LIST[i]);
        bool hov = pointInRect(gMouseX, gMouseY, r);

        if (activeCat) {
            drawRoundedRect(r.x, r.y, r.w, r.h, 7.0f, COL_PRIMARY_SOFT);
            drawRoundedBorder(r.x, r.y, r.w, r.h, 7.0f, COL_PRIMARY, 0.8f);
        } else if (hov) {
            drawRoundedRect(r.x, r.y, r.w, r.h, 7.0f, COL_CARD_ALT);
        }

        drawCircleFilled(r.x + 14.0f, r.y + r.h * 0.5f, 4.0f, getCategoryColor(i));
        drawText(r.x + 26.0f, r.y + r.h * 0.5f + 4.0f, CATEGORY_LIST[i],
                 GLUT_BITMAP_HELVETICA_12, activeCat ? COL_TEXT_DARK : COL_TEXT_LIGHT);

        char cStr[12];
        snprintf(cStr, sizeof(cStr), "%d", counts[i]);
        Rect pillR = { r.x + r.w - 34.0f, r.y + 5.0f, 28.0f, 18.0f };
        drawRoundedRect(pillR.x, pillR.y, pillR.w, pillR.h, 9.0f, COL_CARD_ALT);
        drawTextCentered(pillR, cStr, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    }

    // Bottom storage capacity card
    float cardY = WINDOW_H - 94.0f;
    drawRoundedRect(14.0f, cardY, SIDEBAR_W - 28.0f, 76.0f, 9.0f, COL_CARD);
    drawRoundedBorder(14.0f, cardY, SIDEBAR_W - 28.0f, 76.0f, 9.0f, COL_BORDER, 1.0f);

    char line1[48];
    snprintf(line1, sizeof(line1), "Catalog: %d / %d", stats.totalBooks, MAX_BOOKS);
    drawText(26.0f, cardY + 22.0f, line1, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);

    float capRatio = (MAX_BOOKS > 0) ? ((float)stats.totalBooks / (float)MAX_BOOKS) : 0.0f;
    drawProgressBar(26.0f, cardY + 32.0f, SIDEBAR_W - 52.0f, 7.0f, capRatio, COL_PRIMARY, COL_CYAN);

    drawCircleFilled(30.0f, cardY + 56.0f, 3.2f, COL_GREEN);
    drawText(39.0f, cardY + 60.0f, "books.txt synced", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
}

static void drawHeader(const LibraryStats& stats) {
    drawRect(SIDEBAR_W, 0.0f, WINDOW_W - SIDEBAR_W, HEADER_H, COL_HEADER);
    drawRect(SIDEBAR_W, HEADER_H - 1.0f, WINDOW_W - SIDEBAR_W, 1.0f, COL_BORDER);

    const char* titles[6] = {
        "Library Analytics Dashboard", "Add New Book", "Book Catalog",
        "Search Catalog", "Issue & Return Books", "Late Fine Calculator"
    };
    const char* subtitles[6] = {
        "Real-time collection overview, graphs & quick controls",
        "Register a new book and save directly to books.txt",
        "Browse catalog, filter categories & view smart suggestions",
        "Instant search across Book IDs and Titles",
        "Issue available books to students or process returns",
        "Compute overdue fines under the 14-day borrowing policy"
    };

    drawText(CONTENT_X, 30.0f, titles[gCurrentScreen], GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    drawText(CONTENT_X, 49.0f, subtitles[gCurrentScreen], GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    // Search shortcut pill
    bool sHov = pointInRect(gMouseX, gMouseY, gHeaderSearchRect);
    drawRoundedRect(gHeaderSearchRect.x, gHeaderSearchRect.y, gHeaderSearchRect.w, gHeaderSearchRect.h,
                    16.0f, sHov ? COL_CARD_HOVER : COL_CARD_ALT);
    drawRoundedBorder(gHeaderSearchRect.x, gHeaderSearchRect.y, gHeaderSearchRect.w, gHeaderSearchRect.h,
                      16.0f, sHov ? COL_PRIMARY : COL_BORDER, 1.0f);
    drawMiniSearchIcon(gHeaderSearchRect.x + 17.0f, gHeaderSearchRect.y + 15.0f, 5.0f, COL_TEXT_MUTED);
    drawText(gHeaderSearchRect.x + 30.0f, gHeaderSearchRect.y + 20.0f, "Search books...",
             GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    char availTxt[32], issuedTxt[32];
    snprintf(availTxt, sizeof(availTxt), "Avail: %d", stats.availableBooks);
    snprintf(issuedTxt, sizeof(issuedTxt), "Issued: %d", stats.issuedBooks);
    drawBadge(WINDOW_W - 204.0f, 20.0f, 76.0f, 28.0f, availTxt, COL_GREEN_BG, COL_GREEN);
    drawBadge(WINDOW_W - 120.0f, 20.0f, 74.0f, 28.0f, issuedTxt, COL_RED_BG, COL_RED);

    drawCircleFilled(WINDOW_W - 28.0f, 34.0f, 15.0f, COL_PRIMARY);
    Rect avR = { WINDOW_W - 43.0f, 19.0f, 30.0f, 30.0f };
    drawTextCentered(avR, "SL", GLUT_BITMAP_HELVETICA_12, makeColor(255, 255, 255));
}

static void drawBookDetailsAndRecs(int bookIdx, Button& actionBtn, float topY) {
    float panelH = 186.0f;
    float leftW  = 436.0f;
    float rightX = CONTENT_X + leftW + 16.0f;
    float rightW = CONTENT_W - leftW - 16.0f;

    drawCard(CONTENT_X, topY, leftW, panelH, 10.0f);
    if (bookIdx < 0 || bookIdx >= gBookCount) {
        drawText(CONTENT_X + 20.0f, topY + 34.0f, "Selected Book Details", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
        drawText(CONTENT_X + 20.0f, topY + 66.0f, "Click any row in the table above to inspect details",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(CONTENT_X + 20.0f, topY + 86.0f, "and view Smart Recommendations.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    } else {
        const Book& b = gBooks[bookIdx];
        drawText(CONTENT_X + 20.0f, topY + 26.0f, "SELECTED BOOK", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawBadge(CONTENT_X + leftW - 102.0f, topY + 14.0f, 84.0f, 24.0f,
                  b.isIssued ? "Issued" : "Available",
                  b.isIssued ? COL_RED_BG : COL_GREEN_BG,
                  b.isIssued ? COL_RED : COL_GREEN);

        drawTextClipped(CONTENT_X + 20.0f, topY + 56.0f, b.title, GLUT_BITMAP_HELVETICA_18,
                        COL_TEXT_DARK, leftW - 40.0f);

        char meta[128];
        snprintf(meta, sizeof(meta), "ID: %s   |   Category: %s", b.id, b.category);
        drawTextClipped(CONTENT_X + 20.0f, topY + 82.0f, meta, GLUT_BITMAP_HELVETICA_12,
                        COL_CYAN, leftW - 40.0f);

        snprintf(meta, sizeof(meta), "Author: %s", b.author);
        drawTextClipped(CONTENT_X + 20.0f, topY + 104.0f, meta, GLUT_BITMAP_HELVETICA_12,
                        COL_TEXT_LIGHT, leftW - 40.0f);

        if (b.isIssued) {
            snprintf(meta, sizeof(meta), "Borrowed by: %s (%s)", b.studentName, b.issueDate);
            drawTextClipped(CONTENT_X + 20.0f, topY + 128.0f, meta, GLUT_BITMAP_HELVETICA_12,
                            COL_RED, leftW - 40.0f);
            safeCopy(actionBtn.label, "Return This Book", (int)sizeof(actionBtn.label));
            actionBtn.style = BTN_DANGER;
        } else {
            drawText(CONTENT_X + 20.0f, topY + 128.0f, "Ready to be issued to a student.",
                     GLUT_BITMAP_HELVETICA_12, COL_GREEN);
            safeCopy(actionBtn.label, "Issue This Book", (int)sizeof(actionBtn.label));
            actionBtn.style = BTN_SUCCESS;
        }

        actionBtn.rect.x = CONTENT_X + 20.0f;
        actionBtn.rect.y = topY + panelH - 44.0f;
        actionBtn.rect.w = 158.0f;
        actionBtn.rect.h = 32.0f;
        drawButton(actionBtn);
    }

    drawCard(rightX, topY, rightW, panelH, 10.0f);
    drawRoundedRect(rightX, topY + 12.0f, 4.0f, panelH - 24.0f, 2.0f, COL_PRIMARY);
    drawText(rightX + 18.0f, topY + 28.0f, "Smart Recommendations", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);

    if (bookIdx < 0 || bookIdx >= gBookCount) {
        drawText(rightX + 18.0f, topY + 62.0f, "Suggestions appear here based on",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(rightX + 18.0f, topY + 80.0f, "the selected book's category.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        return;
    }

    char sub[80];
    snprintf(sub, sizeof(sub), "Other available books in \"%s\":", gBooks[bookIdx].category);
    drawText(rightX + 18.0f, topY + 48.0f, sub, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    int recs[3];
    int recCount = getSmartRecommendations(gBooks, gBookCount, bookIdx, recs, 3);
    if (recCount == 0) {
        drawRoundedRect(rightX + 18.0f, topY + 66.0f, rightW - 36.0f, 42.0f, 7.0f, COL_CARD_ALT);
        drawText(rightX + 30.0f, topY + 91.0f, "No other available books in this category.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    } else {
        for (int i = 0; i < recCount; i++) {
            const Book& rb = gBooks[recs[i]];
            float ry = topY + 62.0f + i * 38.0f;
            drawRoundedRect(rightX + 18.0f, ry, rightW - 36.0f, 32.0f, 6.0f, COL_CARD_ALT);
            drawRoundedBorder(rightX + 18.0f, ry, rightW - 36.0f, 32.0f, 6.0f, COL_BORDER, 0.8f);
            char line[128];
            snprintf(line, sizeof(line), "[%s] %s", rb.id, rb.title);
            drawTextClipped(rightX + 28.0f, ry + 20.0f, line, GLUT_BITMAP_HELVETICA_12,
                            COL_TEXT_DARK, rightW - 138.0f);
            drawBadge(rightX + rightW - 94.0f, ry + 6.0f, 68.0f, 20.0f,
                      "Avail", COL_GREEN_BG, COL_GREEN);
        }
    }
}

// ----------------------------------------------------------------------------
// Screen Drawing Functions
// ----------------------------------------------------------------------------

static void drawDashboardScreen(const LibraryStats& stats) {
    // ── ROW 1: 4 KPI Stat Cards ──
    float gap = 14.0f;
    float kpiW = (CONTENT_W - 3.0f * gap) / 4.0f;
    float kpiY = 84.0f;
    float kpiH = 88.0f;

    int availRate = (stats.totalBooks > 0) ? (stats.availableBooks * 100 / stats.totalBooks) : 0;
    const char* kLabels[4] = { "Total Books", "Available", "Issued Books", "Availability Rate" };
    char kVals[4][16];
    snprintf(kVals[0], sizeof(kVals[0]), "%d", stats.totalBooks);
    snprintf(kVals[1], sizeof(kVals[1]), "%d", stats.availableBooks);
    snprintf(kVals[2], sizeof(kVals[2]), "%d", stats.issuedBooks);
    snprintf(kVals[3], sizeof(kVals[3]), "%d%%", availRate);
    const char* kSub[4] = { "Stored in catalog", "Ready to borrow", "With students", "In-stock health" };
    Color kAccent[4] = { COL_PRIMARY, COL_GREEN, COL_RED, COL_CYAN };
    Color kBg[4]     = { COL_PRIMARY_SOFT, COL_GREEN_BG, COL_RED_BG, COL_CYAN_BG };

    for (int i = 0; i < 4; i++) {
        float x = CONTENT_X + i * (kpiW + gap);
        drawCard(x, kpiY, kpiW, kpiH, 10.0f);
        drawRoundedRect(x + 12.0f, kpiY, kpiW - 24.0f, 3.0f, 2.0f, kAccent[i]);

        drawText(x + 16.0f, kpiY + 24.0f, kLabels[i], GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(x + 16.0f, kpiY + 56.0f, kVals[i],   GLUT_BITMAP_TIMES_ROMAN_24, COL_TEXT_DARK);

        if (i == 3) {
            drawProgressBar(x + 16.0f, kpiY + 69.0f, kpiW - 32.0f, 6.0f,
                            (float)availRate / 100.0f, COL_CYAN, COL_GREEN);
        } else {
            drawText(x + 16.0f, kpiY + 75.0f, kSub[i], GLUT_BITMAP_HELVETICA_12, kAccent[i]);
        }

        float ix = x + kpiW - 48.0f;
        float iy = kpiY + 18.0f;
        drawRoundedRect(ix, iy, 32.0f, 32.0f, 8.0f, kBg[i]);
        drawRoundedBorder(ix, iy, 32.0f, 32.0f, 8.0f, kAccent[i], 0.8f);
        if (i == 0)      drawBookIcon(ix + 7.5f, iy + 7.0f, 17.0f, kAccent[i]);
        else if (i == 1) drawMiniCheckIcon(ix + 8.5f, iy + 8.5f, 15.0f, kAccent[i]);
        else if (i == 2) drawMiniClockIcon(ix + 16.0f, iy + 16.0f, 8.5f, kAccent[i]);
        else             drawMiniBarsIcon(ix + 8.0f, iy + 8.0f, 16.0f, kAccent[i]);
    }

    // ── ROW 2: 3 Analytics & Quick Action Cards ──
    float row2Y = 188.0f;
    float row2H = 216.0f;
    float col1W = 278.0f;
    float col2W = 282.0f;
    float col3W = CONTENT_W - col1W - col2W - 2.0f * gap; // 254 px

    drawCategoryBarChart(CONTENT_X, row2Y, col1W, row2H);

    float col2X = CONTENT_X + col1W + gap;
    drawCatalogTrendChart(col2X, row2Y, col2W, 104.0f);

    float qaY = row2Y + 112.0f;
    drawCard(col2X, qaY, col2W, 104.0f, 10.0f);
    drawText(col2X + 14.0f, qaY + 19.0f, "Quick Actions", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
    for (int i = 0; i < 6; i++) {
        drawButton(gDashQuickBtns[i]);
    }

    drawCategoryDonutCard(col2X + col2W + gap, row2Y, col3W, row2H, stats);

    // ── ROW 3: Category Horizontal Bars + Recently Added Books ──
    float row3Y = 420.0f;
    float row3H = 250.0f;
    float left3W = 342.0f;
    float right3X = CONTENT_X + left3W + gap;
    float right3W = CONTENT_W - left3W - gap;

    drawCategoryHorizontalBars(CONTENT_X, row3Y, left3W, row3H, stats);
    drawRecentlyAddedShelf(right3X, row3Y, right3W, row3H);
}

static void drawAddBookScreen(bool showCursor) {
    drawCard(CONTENT_X, 92.0f, CONTENT_W, 416.0f, 10.0f);
    drawRoundedRect(CONTENT_X + 12.0f, 92.0f, CONTENT_W - 24.0f, 3.0f, 2.0f, COL_PRIMARY);
    drawText(CONTENT_X + 26.0f, 126.0f, "Book Information", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    drawText(CONTENT_X + 196.0f, 125.0f, "Fields marked * are required  (Tab moves between fields)",
             GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    drawTextBox(gAddIdBox, showCursor);
    drawTextBox(gAddTitleBox, showCursor);
    drawTextBox(gAddAuthorBox, showCursor);
    drawTextBox(gAddCategoryBox, showCursor);

    drawText(CONTENT_X + 26.0f, 310.0f, "Tip: Matching categories automatically", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 26.0f, 328.0f, "power Dashboard graphs & Recommendations.", GLUT_BITMAP_HELVETICA_12, COL_CYAN);
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        gCategoryChips[i].active = equalsIgnoreCase(gAddCategoryBox.text, CATEGORY_LIST[i]);
        drawButton(gCategoryChips[i]);
    }

    drawButton(gAddSaveBtn);
    drawButton(gAddClearBtn);
    drawBanner(CONTENT_X + 26.0f, 444.0f, CONTENT_W - 52.0f, 40.0f, gAddMsg, gAddMsgOk);

    drawCard(CONTENT_X, 530.0f, CONTENT_W, 122.0f, 10.0f);
    drawText(CONTENT_X + 26.0f, 560.0f, "How Data Is Saved (File Handling)", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    drawText(CONTENT_X + 26.0f, 586.0f, "Every book is persisted as a pipe-delimited record inside books.txt:",
             GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawRoundedRect(CONTENT_X + 26.0f, 600.0f, CONTENT_W - 52.0f, 34.0f, 7.0f, COL_CARD_ALT);
    drawRoundedBorder(CONTENT_X + 26.0f, 600.0f, CONTENT_W - 52.0f, 34.0f, 7.0f, COL_BORDER, 1.0f);
    drawText(CONTENT_X + 42.0f, 622.0f, "ID | Title | Author | Category | IsIssued(0/1) | StudentName | IssueDate",
             GLUT_BITMAP_9_BY_15, COL_CYAN);
}

static void drawViewBooksScreen() {
    for (int i = 0; i < 3; i++) {
        gFilterBtns[i].active = (gViewFilter == i && gViewCategoryFilter[0] == '\0');
        drawButton(gFilterBtns[i]);
    }

    int filtered[MAX_BOOKS];
    int total = buildFilteredBookList(filtered, MAX_BOOKS);
    int totalPages = (total == 0) ? 1 : ((total + VIEW_ROWS_PER_PAGE - 1) / VIEW_ROWS_PER_PAGE);
    if (gViewPage >= totalPages) gViewPage = totalPages - 1;
    if (gViewPage < 0) gViewPage = 0;

    char countInfo[96];
    if (gViewCategoryFilter[0] != '\0') {
        snprintf(countInfo, sizeof(countInfo), "Category: %s  |  Showing %d book(s)  (Click 'All' to clear)",
                 gViewCategoryFilter, total);
    } else {
        snprintf(countInfo, sizeof(countInfo), "Showing %d book(s)  |  Click any row for details & recommendations", total);
    }
    drawText(CONTENT_X + 286.0f, 111.0f, countInfo, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT);

    drawCard(CONTENT_X, 136.0f, CONTENT_W, 290.0f, 10.0f);
    drawRect(CONTENT_X + 1.0f, 137.0f, CONTENT_W - 2.0f, 36.0f, COL_CARD_ALT);
    drawRect(CONTENT_X + 1.0f, 173.0f, CONTENT_W - 2.0f, 1.0f, COL_BORDER);

    drawText(CONTENT_X + 18.0f,  160.0f, "ID",       GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 94.0f,  160.0f, "Title",    GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 394.0f, 160.0f, "Author",   GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 580.0f, 160.0f, "Category", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 722.0f, 160.0f, "Status",   GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    int start = gViewPage * VIEW_ROWS_PER_PAGE;
    if (total == 0) {
        drawText(CONTENT_X + 28.0f, 224.0f, "No books match this filter.", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    } else {
        for (int r = 0; r < VIEW_ROWS_PER_PAGE && (start + r) < total; r++) {
            int bookIdx = filtered[start + r];
            const Book& b = gBooks[bookIdx];
            float ry = 176.0f + r * 35.0f;
            Rect rowRect = { CONTENT_X + 4.0f, ry, CONTENT_W - 8.0f, 33.0f };

            if (bookIdx == gViewSelectedIdx) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_SELECT);
                drawRoundedBorder(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_PRIMARY, 0.9f);
            } else if (pointInRect(gMouseX, gMouseY, rowRect)) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_HOVER);
            } else if (r % 2 == 1) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_ALT);
            }

            int bkt = getCategoryBucket(b.category);
            drawText(CONTENT_X + 18.0f, ry + 21.0f, b.id, GLUT_BITMAP_HELVETICA_12, COL_CYAN);
            drawTextClipped(CONTENT_X + 94.0f,  ry + 21.0f, b.title,  GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, 286.0f);
            drawTextClipped(CONTENT_X + 394.0f, ry + 21.0f, b.author, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT, 174.0f);
            drawBadge(CONTENT_X + 576.0f, ry + 6.0f, 118.0f, 21.0f, b.category,
                      getCategoryBgColor(bkt), getCategoryColor(bkt));
            drawBadge(CONTENT_X + 716.0f, ry + 6.0f, 84.0f, 21.0f,
                      b.isIssued ? "Issued" : "Available",
                      b.isIssued ? COL_RED_BG : COL_GREEN_BG,
                      b.isIssued ? COL_RED : COL_GREEN);
        }
    }

    drawButton(gPrevPageBtn);
    drawButton(gNextPageBtn);
    char pageText[64];
    snprintf(pageText, sizeof(pageText), "Page %d of %d  (Mouse wheel scrolls)", gViewPage + 1, totalPages);
    Rect pageRect = { CONTENT_X + 120.0f, 438.0f, CONTENT_W - 226.0f, 32.0f };
    drawTextCentered(pageRect, pageText, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    drawBookDetailsAndRecs(gViewSelectedIdx, gViewActionBtn, 484.0f);
}

static void drawSearchScreen(bool showCursor) {
    drawCard(CONTENT_X, 92.0f, CONTENT_W, 124.0f, 10.0f);
    drawTextBox(gSearchBox, showCursor);
    drawButton(gSearchBtn);
    drawButton(gSearchClearBtn);

    for (int i = 0; i < 3; i++) {
        gSearchModeBtns[i].active = (gSearchMode == i);
        drawButton(gSearchModeBtns[i]);
    }
    char matchTxt[48];
    snprintf(matchTxt, sizeof(matchTxt), "%d match(es) found", gSearchCount);
    drawText(CONTENT_X + 336.0f, 192.0f, matchTxt, GLUT_BITMAP_HELVETICA_12,
             gSearchCount > 0 ? COL_GREEN : COL_RED);

    drawCard(CONTENT_X, 232.0f, CONTENT_W, 236.0f, 10.0f);
    drawRect(CONTENT_X + 1.0f, 233.0f, CONTENT_W - 2.0f, 34.0f, COL_CARD_ALT);
    drawRect(CONTENT_X + 1.0f, 267.0f, CONTENT_W - 2.0f, 1.0f, COL_BORDER);
    drawText(CONTENT_X + 18.0f,  255.0f, "ID",       GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 94.0f,  255.0f, "Title",    GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 394.0f, 255.0f, "Author",   GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 580.0f, 255.0f, "Category", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(CONTENT_X + 722.0f, 255.0f, "Status",   GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    if (gSearchCount == 0) {
        drawText(CONTENT_X + 26.0f, 322.0f, "No matching books found. Try a different ID or keyword.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    } else {
        int maxScroll = (gSearchCount > SEARCH_VISIBLE_ROWS) ? (gSearchCount - SEARCH_VISIBLE_ROWS) : 0;
        if (gSearchScroll > maxScroll) gSearchScroll = maxScroll;
        if (gSearchScroll < 0) gSearchScroll = 0;

        for (int r = 0; r < SEARCH_VISIBLE_ROWS && (gSearchScroll + r) < gSearchCount; r++) {
            int bookIdx = gSearchResults[gSearchScroll + r];
            const Book& b = gBooks[bookIdx];
            float ry = 272.0f + r * 36.0f;
            Rect rowRect = { CONTENT_X + 4.0f, ry, CONTENT_W - 8.0f, 34.0f };

            if (bookIdx == gSearchSelectedIdx) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_SELECT);
                drawRoundedBorder(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_PRIMARY, 0.9f);
            } else if (pointInRect(gMouseX, gMouseY, rowRect)) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_HOVER);
            } else if (r % 2 == 1) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 6.0f, COL_ROW_ALT);
            }

            int bkt = getCategoryBucket(b.category);
            drawText(CONTENT_X + 18.0f, ry + 21.0f, b.id, GLUT_BITMAP_HELVETICA_12, COL_CYAN);
            drawTextClipped(CONTENT_X + 94.0f,  ry + 21.0f, b.title,  GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, 286.0f);
            drawTextClipped(CONTENT_X + 394.0f, ry + 21.0f, b.author, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT, 174.0f);
            drawBadge(CONTENT_X + 576.0f, ry + 6.0f, 118.0f, 21.0f, b.category,
                      getCategoryBgColor(bkt), getCategoryColor(bkt));
            drawBadge(CONTENT_X + 716.0f, ry + 6.0f, 84.0f, 21.0f,
                      b.isIssued ? "Issued" : "Available",
                      b.isIssued ? COL_RED_BG : COL_GREEN_BG,
                      b.isIssued ? COL_RED : COL_GREEN);
        }
        if (gSearchCount > SEARCH_VISIBLE_ROWS) {
            char scrHint[48];
            snprintf(scrHint, sizeof(scrHint), "Scroll: rows %d-%d of %d",
                     gSearchScroll + 1, gSearchScroll + SEARCH_VISIBLE_ROWS, gSearchCount);
            drawText(CONTENT_X + CONTENT_W - 180.0f, 462.0f, scrHint, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        }
    }

    drawBookDetailsAndRecs(gSearchSelectedIdx, gSearchActionBtn, 484.0f);
}

static void drawIssueReturnScreen(bool showCursor) {
    gTabIssueBtn.active  = (gIssueTab == 0);
    gTabReturnBtn.active = (gIssueTab == 1);
    drawButton(gTabIssueBtn);
    drawButton(gTabReturnBtn);

    float leftW  = 416.0f;
    float rightX = CONTENT_X + leftW + 18.0f;
    float rightW = CONTENT_W - leftW - 18.0f;

    drawCard(CONTENT_X, 142.0f, leftW, 388.0f, 10.0f);
    if (gIssueTab == 0) {
        drawRoundedRect(CONTENT_X + 12.0f, 142.0f, leftW - 24.0f, 3.0f, 2.0f, COL_GREEN);
        drawText(CONTENT_X + 26.0f, 168.0f, "Issue an Available Book", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
        drawTextBox(gIssueIdBox, showCursor);
        drawTextBox(gIssueStudentBox, showCursor);
        drawTextBox(gIssueDateBox, showCursor);
        drawButton(gConfirmIssueBtn);
        drawBanner(CONTENT_X + 24.0f, 470.0f, leftW - 48.0f, 38.0f, gIssueMsg, gIssueMsgOk);
    } else {
        drawRoundedRect(CONTENT_X + 12.0f, 142.0f, leftW - 24.0f, 3.0f, 2.0f, COL_RED);
        drawText(CONTENT_X + 26.0f, 168.0f, "Return an Issued Book", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
        drawTextBox(gIssueIdBox, showCursor);
        drawButton(gConfirmReturnBtn);
        drawText(CONTENT_X + 26.0f, 336.0f, "Returning marks the book Available and clears",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(CONTENT_X + 26.0f, 354.0f, "borrower details in books.txt automatically.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawBanner(CONTENT_X + 24.0f, 470.0f, leftW - 48.0f, 38.0f, gIssueMsg, gIssueMsgOk);
    }

    drawCard(rightX, 142.0f, rightW, 180.0f, 10.0f);
    drawText(rightX + 20.0f, 172.0f, "Live Book Preview", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);

    int idx = findBookIndexById(gBooks, gBookCount, gIssueIdBox.text);
    if (isBlankText(gIssueIdBox.text)) {
        drawText(rightX + 20.0f, 214.0f, "Enter a Book ID on the left to inspect status.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    } else if (idx == -1) {
        drawRoundedRect(rightX + 20.0f, 198.0f, rightW - 40.0f, 42.0f, 7.0f, COL_RED_BG);
        drawText(rightX + 32.0f, 224.0f, "Book ID not found in catalog.", GLUT_BITMAP_HELVETICA_12, COL_RED);
    } else {
        const Book& b = gBooks[idx];
        drawBadge(rightX + rightW - 102.0f, 154.0f, 82.0f, 24.0f,
                  b.isIssued ? "Issued" : "Available",
                  b.isIssued ? COL_RED_BG : COL_GREEN_BG,
                  b.isIssued ? COL_RED : COL_GREEN);
        drawTextClipped(rightX + 20.0f, 208.0f, b.title, GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK, rightW - 40.0f);
        char info[128];
        snprintf(info, sizeof(info), "Author: %s  |  %s", b.author, b.category);
        drawTextClipped(rightX + 20.0f, 234.0f, info, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT, rightW - 40.0f);
        if (b.isIssued) {
            snprintf(info, sizeof(info), "Held by %s (since %s)", b.studentName, b.issueDate);
            drawTextClipped(rightX + 20.0f, 266.0f, info, GLUT_BITMAP_HELVETICA_12, COL_RED, rightW - 40.0f);
        } else {
            drawText(rightX + 20.0f, 266.0f, "Available and ready to issue.", GLUT_BITMAP_HELVETICA_12, COL_GREEN);
        }
    }

    drawCard(rightX, 338.0f, rightW, 192.0f, 10.0f);
    drawText(rightX + 20.0f, 366.0f, "Currently Issued Books", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK);
    drawText(rightX + 186.0f, 366.0f, "(Click to fill ID)", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    int issuedList[MAX_BOOKS];
    int issuedCount = buildIssuedBookList(issuedList, MAX_BOOKS);
    if (issuedCount == 0) {
        drawText(rightX + 20.0f, 408.0f, "All books are currently available!", GLUT_BITMAP_HELVETICA_12, COL_GREEN);
    } else {
        int maxScr = (issuedCount > ISSUED_VISIBLE_ROWS) ? (issuedCount - ISSUED_VISIBLE_ROWS) : 0;
        if (gIssuedScroll > maxScr) gIssuedScroll = maxScr;
        if (gIssuedScroll < 0) gIssuedScroll = 0;

        for (int r = 0; r < ISSUED_VISIBLE_ROWS && (gIssuedScroll + r) < issuedCount; r++) {
            const Book& b = gBooks[issuedList[gIssuedScroll + r]];
            float ry = 380.0f + r * 28.0f;
            Rect rowRect = { rightX + 14.0f, ry, rightW - 28.0f, 25.0f };
            if (pointInRect(gMouseX, gMouseY, rowRect)) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 5.0f, COL_ROW_HOVER);
            } else if (r % 2 == 1) {
                drawRoundedRect(rowRect.x, rowRect.y, rowRect.w, rowRect.h, 5.0f, COL_ROW_ALT);
            }
            char line[160];
            snprintf(line, sizeof(line), "%s  -  %s (%s)", b.id, b.title, b.studentName);
            drawTextClipped(rightX + 22.0f, ry + 17.0f, line, GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, rightW - 44.0f);
        }
    }

    drawCard(CONTENT_X, 550.0f, CONTENT_W, 86.0f, 10.0f);
    drawRoundedRect(CONTENT_X, 562.0f, 4.0f, 62.0f, 2.0f, COL_CYAN);
    drawText(CONTENT_X + 22.0f, 582.0f, "Quick Tip", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    drawText(CONTENT_X + 22.0f, 610.0f,
             "Click any book on 'View All Books' or 'Search Book' and press Issue/Return to pre-fill this form.",
             GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT);
}

static void drawFineCalculatorScreen(bool showCursor) {
    drawCard(CONTENT_X, 92.0f, CONTENT_W, 82.0f, 10.0f);
    drawRoundedRect(CONTENT_X, 104.0f, 4.0f, 58.0f, 2.0f, COL_PRIMARY);
    drawText(CONTENT_X + 24.0f, 124.0f, "Borrowing & Late Fine Policy", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
    char policy[128];
    snprintf(policy, sizeof(policy),
             "Standard Loan Period: %d days (Free)     |     Overdue Fine Rate: %s%d per extra day",
             MAX_BORROW_DAYS, CURRENCY_SYMBOL, FINE_PER_DAY);
    drawText(CONTENT_X + 24.0f, 150.0f, policy, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT);

    drawCard(CONTENT_X, 190.0f, CONTENT_W, 138.0f, 10.0f);
    drawTextBox(gFineDaysBox, showCursor);
    drawButton(gFineCalcBtn);
    drawButton(gFineClearBtn);

    for (int i = 0; i < 5; i++) {
        drawButton(gFinePresets[i]);
    }
    drawText(CONTENT_X + 468.0f, 300.0f, "Quick test presets", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    if (gFineMsg[0] != '\0') {
        drawBanner(CONTENT_X, 348.0f, CONTENT_W, 40.0f, gFineMsg, false);
        return;
    }

    drawCard(CONTENT_X, 348.0f, CONTENT_W, 306.0f, 10.0f);
    if (!gHasFineResult) {
        drawText(CONTENT_X + 26.0f, 392.0f, "Calculation Result", GLUT_BITMAP_HELVETICA_18, COL_TEXT_DARK);
        drawText(CONTENT_X + 26.0f, 424.0f, "Enter the number of days a book was kept (or click a preset above)",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(CONTENT_X + 26.0f, 444.0f, "to see the breakdown and visual overdue scale graph.",
                 GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        return;
    }

    Color statusBg = gFineResult.isOverdue ? COL_AMBER_BG : COL_GREEN_BG;
    Color statusFg = gFineResult.isOverdue ? COL_AMBER    : COL_GREEN;

    drawRoundedRect(CONTENT_X + 26.0f, 372.0f, CONTENT_W - 52.0f, 42.0f, 8.0f, statusBg);
    drawRoundedBorder(CONTENT_X + 26.0f, 372.0f, CONTENT_W - 52.0f, 42.0f, 8.0f, statusFg, 0.9f);
    drawText(CONTENT_X + 44.0f, 398.0f,
             gFineResult.isOverdue ? "OVERDUE: Late fine applies!" : "ON TIME: No late fine due!",
             GLUT_BITMAP_HELVETICA_18, statusFg);

    float boxW = (CONTENT_W - 88.0f) / 4.0f;
    const char* bLabels[4] = { "Days Kept", "Allowed Days", "Overdue Days", "Total Fine" };
    char bVals[4][32];
    snprintf(bVals[0], sizeof(bVals[0]), "%d", gFineResult.daysKept);
    snprintf(bVals[1], sizeof(bVals[1]), "%d", gFineResult.allowedDays);
    snprintf(bVals[2], sizeof(bVals[2]), "%d", gFineResult.overdueDays);
    snprintf(bVals[3], sizeof(bVals[3]), "%s%d", CURRENCY_SYMBOL, gFineResult.totalFine);
    Color bCols[4] = { COL_TEXT_DARK, COL_CYAN,
                       gFineResult.isOverdue ? COL_AMBER : COL_GREEN,
                       gFineResult.isOverdue ? COL_RED   : COL_GREEN };

    for (int i = 0; i < 4; i++) {
        float bx = CONTENT_X + 26.0f + i * (boxW + 12.0f);
        drawRoundedRect(bx, 434.0f, boxW, 88.0f, 8.0f, COL_CARD_ALT);
        drawRoundedBorder(bx, 434.0f, boxW, 88.0f, 8.0f, COL_BORDER, 1.0f);
        drawRoundedRect(bx + 12.0f, 434.0f, boxW - 24.0f, 2.5f, 1.0f, bCols[i]);
        drawText(bx + 16.0f, 460.0f, bLabels[i], GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
        drawText(bx + 16.0f, 498.0f, bVals[i],   GLUT_BITMAP_TIMES_ROMAN_24, bCols[i]);
    }

    // Visual Fine Scale Graph
    float gx = CONTENT_X + 26.0f;
    float gy = 548.0f;
    float gw = CONTENT_W - 52.0f;
    int scaleMax = (gFineResult.daysKept > 30) ? gFineResult.daysKept : 30;
    float freeW = gw * ((float)gFineResult.allowedDays / (float)scaleMax);
    float markerX = gx + gw * ((float)gFineResult.daysKept / (float)scaleMax);

    drawText(gx, gy - 8.0f, "Borrowing Timeline (Free vs Overdue Zone)", GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT);
    drawRoundedRect(gx, gy, gw, 18.0f, 9.0f, COL_RED_BG);
    drawRoundedRect(gx, gy, freeW, 18.0f, 9.0f, COL_GREEN_BG);
    drawRoundedRect(gx + 1.0f, gy + 1.0f, freeW - 2.0f, 16.0f, 8.0f, COL_GREEN);
    if (gFineResult.isOverdue) {
        drawRoundedRect(gx + freeW, gy + 1.0f, markerX - (gx + freeW), 16.0f, 4.0f, COL_RED);
    }
    drawCircleFilled(markerX, gy + 9.0f, 8.0f, makeColor(255, 255, 255));
    drawCircleFilled(markerX, gy + 9.0f, 5.0f, gFineResult.isOverdue ? COL_RED : COL_GREEN);

    char tMid[24], tRight[24];
    snprintf(tMid,   sizeof(tMid),   "Free limit (%dd)", gFineResult.allowedDays);
    snprintf(tRight, sizeof(tRight), "Day %d", scaleMax);
    drawText(gx, gy + 36.0f, "Day 0", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);
    drawText(gx + freeW - 44.0f, gy + 36.0f, tMid, GLUT_BITMAP_HELVETICA_12, COL_GREEN);
    drawText(gx + gw - 46.0f, gy + 36.0f, tRight, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED);

    char formula[128];
    if (gFineResult.isOverdue) {
        snprintf(formula, sizeof(formula), "Formula: (%d - %d) x %s%d/day = %s%d",
                 gFineResult.daysKept, gFineResult.allowedDays,
                 CURRENCY_SYMBOL, gFineResult.finePerDay,
                 CURRENCY_SYMBOL, gFineResult.totalFine);
    } else {
        snprintf(formula, sizeof(formula), "Returned within the %d-day free borrowing period.", gFineResult.allowedDays);
    }
    drawText(gx, 622.0f, formula, GLUT_BITMAP_HELVETICA_12, COL_TEXT_LIGHT);
}

// ----------------------------------------------------------------------------
// GLUT Callbacks
// ----------------------------------------------------------------------------
static void display() {
    glClearColor(COL_BG.r, COL_BG.g, COL_BG.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Subtle atmospheric purple/indigo glow & sweeping ribbon wave on main canvas
    drawAmbientGlowWave();

    LibraryStats stats = computeStats(gBooks, gBookCount);
    bool showCursor = ((glutGet(GLUT_ELAPSED_TIME) / 500) % 2) == 0;

    drawSidebar(stats);
    drawHeader(stats);

    switch (gCurrentScreen) {
        case SCREEN_DASHBOARD:    drawDashboardScreen(stats);         break;
        case SCREEN_ADD_BOOK:     drawAddBookScreen(showCursor);      break;
        case SCREEN_VIEW_BOOKS:   drawViewBooksScreen();              break;
        case SCREEN_SEARCH:       drawSearchScreen(showCursor);       break;
        case SCREEN_ISSUE_RETURN: drawIssueReturnScreen(showCursor);  break;
        case SCREEN_FINE_CALC:    drawFineCalculatorScreen(showCursor); break;
        default:                  drawDashboardScreen(stats);         break;
    }

    glutSwapBuffers();
}

static void reshape(int w, int h) {
    gWindowW = (w > 1) ? w : 1;
    gWindowH = (h > 1) ? h : 1;

    glViewport(0, 0, gWindowW, gWindowH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, WINDOW_W, WINDOW_H, 0.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void updateHoverStates() {
    for (int i = 0; i < NUM_NAV_BTNS; i++) {
        gNavButtons[i].hovered = pointInRect(gMouseX, gMouseY, gNavButtons[i].rect);
    }

    for (int i = 0; i < 6; i++) {
        gDashQuickBtns[i].hovered = (gCurrentScreen == SCREEN_DASHBOARD) &&
                                    pointInRect(gMouseX, gMouseY, gDashQuickBtns[i].rect);
    }

    gAddSaveBtn.hovered  = (gCurrentScreen == SCREEN_ADD_BOOK) && pointInRect(gMouseX, gMouseY, gAddSaveBtn.rect);
    gAddClearBtn.hovered = (gCurrentScreen == SCREEN_ADD_BOOK) && pointInRect(gMouseX, gMouseY, gAddClearBtn.rect);
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        gCategoryChips[i].hovered = (gCurrentScreen == SCREEN_ADD_BOOK) &&
                                    pointInRect(gMouseX, gMouseY, gCategoryChips[i].rect);
    }

    for (int i = 0; i < 3; i++) {
        gFilterBtns[i].hovered     = (gCurrentScreen == SCREEN_VIEW_BOOKS) && pointInRect(gMouseX, gMouseY, gFilterBtns[i].rect);
        gSearchModeBtns[i].hovered = (gCurrentScreen == SCREEN_SEARCH) && pointInRect(gMouseX, gMouseY, gSearchModeBtns[i].rect);
    }
    gPrevPageBtn.hovered   = (gCurrentScreen == SCREEN_VIEW_BOOKS) && pointInRect(gMouseX, gMouseY, gPrevPageBtn.rect);
    gNextPageBtn.hovered   = (gCurrentScreen == SCREEN_VIEW_BOOKS) && pointInRect(gMouseX, gMouseY, gNextPageBtn.rect);
    gViewActionBtn.hovered = (gCurrentScreen == SCREEN_VIEW_BOOKS) && pointInRect(gMouseX, gMouseY, gViewActionBtn.rect);

    gSearchBtn.hovered       = (gCurrentScreen == SCREEN_SEARCH) && pointInRect(gMouseX, gMouseY, gSearchBtn.rect);
    gSearchClearBtn.hovered  = (gCurrentScreen == SCREEN_SEARCH) && pointInRect(gMouseX, gMouseY, gSearchClearBtn.rect);
    gSearchActionBtn.hovered = (gCurrentScreen == SCREEN_SEARCH) && pointInRect(gMouseX, gMouseY, gSearchActionBtn.rect);

    gTabIssueBtn.hovered      = (gCurrentScreen == SCREEN_ISSUE_RETURN) && pointInRect(gMouseX, gMouseY, gTabIssueBtn.rect);
    gTabReturnBtn.hovered     = (gCurrentScreen == SCREEN_ISSUE_RETURN) && pointInRect(gMouseX, gMouseY, gTabReturnBtn.rect);
    gConfirmIssueBtn.hovered  = (gCurrentScreen == SCREEN_ISSUE_RETURN && gIssueTab == 0) &&
                                pointInRect(gMouseX, gMouseY, gConfirmIssueBtn.rect);
    gConfirmReturnBtn.hovered = (gCurrentScreen == SCREEN_ISSUE_RETURN && gIssueTab == 1) &&
                                pointInRect(gMouseX, gMouseY, gConfirmReturnBtn.rect);

    gFineCalcBtn.hovered  = (gCurrentScreen == SCREEN_FINE_CALC) && pointInRect(gMouseX, gMouseY, gFineCalcBtn.rect);
    gFineClearBtn.hovered = (gCurrentScreen == SCREEN_FINE_CALC) && pointInRect(gMouseX, gMouseY, gFineClearBtn.rect);
    for (int i = 0; i < 5; i++) {
        gFinePresets[i].hovered = (gCurrentScreen == SCREEN_FINE_CALC) &&
                                  pointInRect(gMouseX, gMouseY, gFinePresets[i].rect);
    }
}

static void passiveMotion(int x, int y) {
    gMouseX = (float)x * WINDOW_W / gWindowW;
    gMouseY = (float)y * WINDOW_H / gWindowH;
    updateHoverStates();
    glutPostRedisplay();
}

static void mouseClick(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    gMouseX = (float)x * WINDOW_W / gWindowW;
    gMouseY = (float)y * WINDOW_H / gWindowH;

    if (pointInRect(gMouseX, gMouseY, gHeaderSearchRect)) {
        switchScreen(SCREEN_SEARCH);
        updateHoverStates();
        glutPostRedisplay();
        return;
    }

    for (int i = 0; i < NUM_NAV_BTNS; i++) {
        if (pointInRect(gMouseX, gMouseY, gNavButtons[i].rect)) {
            if (i == SCREEN_VIEW_BOOKS) gViewCategoryFilter[0] = '\0';
            switchScreen(i);
            updateHoverStates();
            glutPostRedisplay();
            return;
        }
    }

    for (int i = 0; i < NUM_CATEGORIES; i++) {
        if (pointInRect(gMouseX, gMouseY, gSidebarCatRects[i])) {
            safeCopy(gViewCategoryFilter, CATEGORY_LIST[i], CATEGORY_LEN);
            gViewFilter = FILTER_ALL;
            gViewPage = 0;
            int filtered[MAX_BOOKS];
            int total = buildFilteredBookList(filtered, MAX_BOOKS);
            gViewSelectedIdx = (total > 0) ? filtered[0] : -1;
            switchScreen(SCREEN_VIEW_BOOKS);
            updateHoverStates();
            glutPostRedisplay();
            return;
        }
    }

    if (gCurrentScreen == SCREEN_DASHBOARD) {
        if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[0].rect))      { switchScreen(SCREEN_ADD_BOOK); }
        else if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[1].rect)) { gViewCategoryFilter[0] = '\0'; switchScreen(SCREEN_VIEW_BOOKS); }
        else if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[2].rect)) { switchScreen(SCREEN_SEARCH); }
        else if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[3].rect)) { gIssueTab = 0; switchScreen(SCREEN_ISSUE_RETURN); }
        else if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[4].rect)) { gIssueTab = 1; switchScreen(SCREEN_ISSUE_RETURN); }
        else if (pointInRect(gMouseX, gMouseY, gDashQuickBtns[5].rect)) { switchScreen(SCREEN_FINE_CALC); }
        else {
            float right3X = CONTENT_X + 342.0f + 14.0f;
            float right3W = CONTENT_W - 342.0f - 14.0f;
            float row3Y   = 420.0f;
            float padX    = 14.0f;
            float gap     = 12.0f;
            float cw      = (right3W - 2.0f * padX - 3.0f * gap) / 4.0f;
            float cy      = row3Y + 46.0f;
            int showCount = (gBookCount < 4) ? gBookCount : 4;
            for (int r = 0; r < showCount; r++) {
                float cx = right3X + padX + r * (cw + gap);
                Rect coverRect = { cx, cy, cw, 184.0f };
                if (pointInRect(gMouseX, gMouseY, coverRect)) {
                    gViewCategoryFilter[0] = '\0';
                    gViewSelectedIdx = gBookCount - 1 - r;
                    switchScreen(SCREEN_VIEW_BOOKS);
                    break;
                }
            }
        }
    } else if (gCurrentScreen == SCREEN_ADD_BOOK) {
        unfocusAllInputs();
        if (pointInRect(gMouseX, gMouseY, gAddIdBox.rect))       gAddIdBox.focused = true;
        if (pointInRect(gMouseX, gMouseY, gAddTitleBox.rect))    gAddTitleBox.focused = true;
        if (pointInRect(gMouseX, gMouseY, gAddAuthorBox.rect))   gAddAuthorBox.focused = true;
        if (pointInRect(gMouseX, gMouseY, gAddCategoryBox.rect)) gAddCategoryBox.focused = true;

        for (int i = 0; i < NUM_CATEGORIES; i++) {
            if (pointInRect(gMouseX, gMouseY, gCategoryChips[i].rect)) {
                safeCopy(gAddCategoryBox.text, CATEGORY_LIST[i], CATEGORY_LEN);
            }
        }
        if (pointInRect(gMouseX, gMouseY, gAddSaveBtn.rect)) {
            submitAddBook();
        } else if (pointInRect(gMouseX, gMouseY, gAddClearBtn.rect)) {
            gAddIdBox.text[0] = '\0';
            gAddTitleBox.text[0] = '\0';
            gAddAuthorBox.text[0] = '\0';
            gAddCategoryBox.text[0] = '\0';
            gAddMsg[0] = '\0';
            gAddIdBox.focused = true;
        }
    } else if (gCurrentScreen == SCREEN_VIEW_BOOKS) {
        for (int i = 0; i < 3; i++) {
            if (pointInRect(gMouseX, gMouseY, gFilterBtns[i].rect)) {
                gViewFilter = i;
                gViewCategoryFilter[0] = '\0';
                gViewPage = 0;
                int filtered[MAX_BOOKS];
                int total = buildFilteredBookList(filtered, MAX_BOOKS);
                gViewSelectedIdx = (total > 0) ? filtered[0] : -1;
            }
        }

        int filtered[MAX_BOOKS];
        int total = buildFilteredBookList(filtered, MAX_BOOKS);
        int totalPages = (total == 0) ? 1 : ((total + VIEW_ROWS_PER_PAGE - 1) / VIEW_ROWS_PER_PAGE);

        if (pointInRect(gMouseX, gMouseY, gPrevPageBtn.rect) && gViewPage > 0) {
            gViewPage--;
        } else if (pointInRect(gMouseX, gMouseY, gNextPageBtn.rect) && gViewPage < totalPages - 1) {
            gViewPage++;
        } else if (gViewSelectedIdx >= 0 && pointInRect(gMouseX, gMouseY, gViewActionBtn.rect)) {
            jumpToIssueOrReturn(gViewSelectedIdx);
        } else {
            int start = gViewPage * VIEW_ROWS_PER_PAGE;
            for (int r = 0; r < VIEW_ROWS_PER_PAGE && (start + r) < total; r++) {
                float ry = 176.0f + r * 35.0f;
                Rect rowRect = { CONTENT_X + 4.0f, ry, CONTENT_W - 8.0f, 33.0f };
                if (pointInRect(gMouseX, gMouseY, rowRect)) {
                    gViewSelectedIdx = filtered[start + r];
                    break;
                }
            }
        }
    } else if (gCurrentScreen == SCREEN_SEARCH) {
        unfocusAllInputs();
        if (pointInRect(gMouseX, gMouseY, gSearchBox.rect)) gSearchBox.focused = true;
        if (pointInRect(gMouseX, gMouseY, gSearchBtn.rect)) {
            runSearchRefresh();
        } else if (pointInRect(gMouseX, gMouseY, gSearchClearBtn.rect)) {
            gSearchBox.text[0] = '\0';
            gSearchBox.focused = true;
            runSearchRefresh();
        }
        for (int i = 0; i < 3; i++) {
            if (pointInRect(gMouseX, gMouseY, gSearchModeBtns[i].rect)) {
                gSearchMode = i;
                runSearchRefresh();
            }
        }
        if (gSearchSelectedIdx >= 0 && pointInRect(gMouseX, gMouseY, gSearchActionBtn.rect)) {
            jumpToIssueOrReturn(gSearchSelectedIdx);
        } else {
            for (int r = 0; r < SEARCH_VISIBLE_ROWS && (gSearchScroll + r) < gSearchCount; r++) {
                float ry = 272.0f + r * 36.0f;
                Rect rowRect = { CONTENT_X + 4.0f, ry, CONTENT_W - 8.0f, 34.0f };
                if (pointInRect(gMouseX, gMouseY, rowRect)) {
                    gSearchSelectedIdx = gSearchResults[gSearchScroll + r];
                    break;
                }
            }
        }
    } else if (gCurrentScreen == SCREEN_ISSUE_RETURN) {
        if (pointInRect(gMouseX, gMouseY, gTabIssueBtn.rect)) {
            gIssueTab = 0;
            gIssueMsg[0] = '\0';
        } else if (pointInRect(gMouseX, gMouseY, gTabReturnBtn.rect)) {
            gIssueTab = 1;
            gIssueMsg[0] = '\0';
        }

        unfocusAllInputs();
        if (pointInRect(gMouseX, gMouseY, gIssueIdBox.rect)) gIssueIdBox.focused = true;
        if (gIssueTab == 0) {
            if (pointInRect(gMouseX, gMouseY, gIssueStudentBox.rect)) gIssueStudentBox.focused = true;
            if (pointInRect(gMouseX, gMouseY, gIssueDateBox.rect))    gIssueDateBox.focused = true;
            if (pointInRect(gMouseX, gMouseY, gConfirmIssueBtn.rect)) submitIssueOrReturn();
        } else {
            if (pointInRect(gMouseX, gMouseY, gConfirmReturnBtn.rect)) submitIssueOrReturn();
        }

        float rightX = CONTENT_X + 416.0f + 18.0f;
        float rightW = CONTENT_W - 416.0f - 18.0f;
        int issuedList[MAX_BOOKS];
        int issuedCount = buildIssuedBookList(issuedList, MAX_BOOKS);
        for (int r = 0; r < ISSUED_VISIBLE_ROWS && (gIssuedScroll + r) < issuedCount; r++) {
            float ry = 380.0f + r * 28.0f;
            Rect rowRect = { rightX + 14.0f, ry, rightW - 28.0f, 25.0f };
            if (pointInRect(gMouseX, gMouseY, rowRect)) {
                safeCopy(gIssueIdBox.text, gBooks[issuedList[gIssuedScroll + r]].id, ID_LEN);
                gIssueTab = 1;
                gIssueMsg[0] = '\0';
                break;
            }
        }
    } else if (gCurrentScreen == SCREEN_FINE_CALC) {
        unfocusAllInputs();
        if (pointInRect(gMouseX, gMouseY, gFineDaysBox.rect)) gFineDaysBox.focused = true;
        if (pointInRect(gMouseX, gMouseY, gFineCalcBtn.rect)) {
            submitFineCalc();
        } else if (pointInRect(gMouseX, gMouseY, gFineClearBtn.rect)) {
            gFineDaysBox.text[0] = '\0';
            gHasFineResult = false;
            gFineMsg[0] = '\0';
            gFineDaysBox.focused = true;
        }
        for (int i = 0; i < 5; i++) {
            if (pointInRect(gMouseX, gMouseY, gFinePresets[i].rect)) {
                snprintf(gFineDaysBox.text, sizeof(gFineDaysBox.text), "%d", PRESET_DAYS[i]);
                submitFineCalc();
            }
        }
    }

    updateHoverStates();
    glutPostRedisplay();
}

static void mouseWheel(int wheel, int direction, int x, int y) {
    (void)wheel; (void)x; (void)y;

    if (gCurrentScreen == SCREEN_VIEW_BOOKS) {
        int filtered[MAX_BOOKS];
        int total = buildFilteredBookList(filtered, MAX_BOOKS);
        int totalPages = (total == 0) ? 1 : ((total + VIEW_ROWS_PER_PAGE - 1) / VIEW_ROWS_PER_PAGE);
        if (direction < 0 && gViewPage < totalPages - 1) gViewPage++;
        if (direction > 0 && gViewPage > 0) gViewPage--;
    } else if (gCurrentScreen == SCREEN_SEARCH) {
        int maxScroll = (gSearchCount > SEARCH_VISIBLE_ROWS) ? (gSearchCount - SEARCH_VISIBLE_ROWS) : 0;
        if (direction < 0 && gSearchScroll < maxScroll) gSearchScroll++;
        if (direction > 0 && gSearchScroll > 0) gSearchScroll--;
    } else if (gCurrentScreen == SCREEN_ISSUE_RETURN) {
        int issuedList[MAX_BOOKS];
        int issuedCount = buildIssuedBookList(issuedList, MAX_BOOKS);
        int maxScroll = (issuedCount > ISSUED_VISIBLE_ROWS) ? (issuedCount - ISSUED_VISIBLE_ROWS) : 0;
        if (direction < 0 && gIssuedScroll < maxScroll) gIssuedScroll++;
        if (direction > 0 && gIssuedScroll > 0) gIssuedScroll--;
    }
    glutPostRedisplay();
}

static void keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;

    if (key == 27) {
        switchScreen(SCREEN_DASHBOARD);
        updateHoverStates();
        glutPostRedisplay();
        return;
    }

    if (key == '\t') {
        if (gCurrentScreen == SCREEN_ADD_BOOK) {
            if (gAddIdBox.focused)            { gAddIdBox.focused = false; gAddTitleBox.focused = true; }
            else if (gAddTitleBox.focused)    { gAddTitleBox.focused = false; gAddAuthorBox.focused = true; }
            else if (gAddAuthorBox.focused)   { gAddAuthorBox.focused = false; gAddCategoryBox.focused = true; }
            else                              { unfocusAllInputs(); gAddIdBox.focused = true; }
        } else if (gCurrentScreen == SCREEN_ISSUE_RETURN && gIssueTab == 0) {
            if (gIssueIdBox.focused)           { gIssueIdBox.focused = false; gIssueStudentBox.focused = true; }
            else if (gIssueStudentBox.focused) { gIssueStudentBox.focused = false; gIssueDateBox.focused = true; }
            else                               { unfocusAllInputs(); gIssueIdBox.focused = true; }
        }
        glutPostRedisplay();
        return;
    }

    if (key == 13) {
        if (gCurrentScreen == SCREEN_ADD_BOOK)     submitAddBook();
        if (gCurrentScreen == SCREEN_SEARCH)       runSearchRefresh();
        if (gCurrentScreen == SCREEN_ISSUE_RETURN) submitIssueOrReturn();
        if (gCurrentScreen == SCREEN_FINE_CALC)    submitFineCalc();
        glutPostRedisplay();
        return;
    }

    if (gCurrentScreen == SCREEN_ADD_BOOK) {
        if (gAddIdBox.focused)            handleTextBoxKey(gAddIdBox, key);
        else if (gAddTitleBox.focused)    handleTextBoxKey(gAddTitleBox, key);
        else if (gAddAuthorBox.focused)   handleTextBoxKey(gAddAuthorBox, key);
        else if (gAddCategoryBox.focused) handleTextBoxKey(gAddCategoryBox, key);
    } else if (gCurrentScreen == SCREEN_SEARCH) {
        if (gSearchBox.focused) {
            handleTextBoxKey(gSearchBox, key);
            runSearchRefresh();
        }
    } else if (gCurrentScreen == SCREEN_ISSUE_RETURN) {
        if (gIssueIdBox.focused)                            handleTextBoxKey(gIssueIdBox, key);
        else if (gIssueTab == 0 && gIssueStudentBox.focused) handleTextBoxKey(gIssueStudentBox, key);
        else if (gIssueTab == 0 && gIssueDateBox.focused)    handleTextBoxKey(gIssueDateBox, key);
    } else if (gCurrentScreen == SCREEN_FINE_CALC) {
        if (gFineDaysBox.focused) handleTextBoxKey(gFineDaysBox, key);
    }

    glutPostRedisplay();
}

static void timerTick(int value) {
    (void)value;
    glutPostRedisplay();
    glutTimerFunc(250, timerTick, 0);
}

// ----------------------------------------------------------------------------
// Program Entry Point
// ----------------------------------------------------------------------------
int main(int argc, char** argv) {
    bool loadedExisting = loadBooksFromFile(gBooks, gBookCount, DATA_FILE);
    if (loadedExisting) {
        snprintf(gDataBanner, sizeof(gDataBanner),
                 "Loaded %d books from books.txt.", gBookCount);
    } else {
        snprintf(gDataBanner, sizeof(gDataBanner),
                 "Created starter catalog (%d books) in books.txt.", gBookCount);
    }

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_MULTISAMPLE);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 60);
    glutCreateWindow("Smart Library Management System");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    initUI();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutPassiveMotionFunc(passiveMotion);
    glutMouseFunc(mouseClick);
    glutMouseWheelFunc(mouseWheel);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(250, timerTick, 0);

    glutMainLoop();
    return 0;
}

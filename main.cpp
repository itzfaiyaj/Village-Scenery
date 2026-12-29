#include <windows.h>
#include <mmsystem.h>
#include <GL/glut.h>
#define PI 3.1416
#include <math.h>
#include <cmath>
#include <stdio.h>

// ============================================================================
// Global State & Variables (following demoCodeSir.txt structure)
// ============================================================================
int musicOpened = 0;         // 1 once music.mp3 is opened with MCI
int musicPaused = 0;         // 1 when paused with 'p'
GLfloat storyTime = 0.0f;    // Continuous story timer in seconds (smooth 60 FPS)
GLfloat tick = 0.0f;         // Continuous animation clock for waves/clouds/birds
GLfloat cloudx1 = -1.10f;
GLfloat cloudx2 = 0.25f;
GLfloat cloudx3 = 1.05f;
GLfloat birdx = -1.65f;
GLfloat suny = 0.0f;
GLfloat moony = -1.25f;
GLfloat wheelAngle = 0.0f;   // Ferris wheel rotation angle in degrees

int dcolor = 0;              // 0 = Day, 1 = Evening / Sunset, 2 = Dark Night
int animStart = 1;           // 1 = playing, 0 = paused
int lastElapsedMs = 0;

// Sky gradient colors (bottom sx1..sx3, top sy1..sy3)
int sx1 = 172, sx2 = 224, sx3 = 250;
int sy1 = 78,  sy2 = 172, sy3 = 238;

// Land and River colors
int lr = 71,  lg = 176, lb = 69;
int lr2 = 52, lg2 = 148, lb2 = 52;
int rr = 24,  rg = 122, rb = 218;
int rr2 = 12, rg2 = 78, rb2 = 168;

// Lighting tint multiplier for mountains, trees, house, characters
GLfloat shadeR = 1.0f, shadeG = 1.0f, shadeB = 1.0f;

// Camera state (world half width = 1.5, half height = 1.0 for 3:2 window)
GLfloat worldHalfW = 1.5f;
GLfloat camX = 0.0f;
GLfloat camY = 0.0f;
GLfloat camZoom = 1.0f;
GLfloat fadeAlpha = 0.0f;

// Story timeline checkpoints (in seconds)
const GLfloat T_SCENE1_END = 18.5f;   // Scene 1: Morning boat arrival + zoom-in nut/ice-cream selling
const GLfloat T_SCENE2_END = 38.5f;   // Scene 2: Separate dedicated farming scene
const GLfloat T_SCENE3_END = 58.0f;   // Scene 3: Evening nut selling & everyone returning home
const GLfloat T_SCENE4_END = 82.0f;   // Scene 4: Night village fair (loops back to 0)

// Human clothing style constants
const int STYLE_CHILD   = 0;
const int STYLE_FARMER  = 1;
const int STYLE_SELLER  = 2;
const int STYLE_BOATMAN = 3;
const int STYLE_WOMAN   = 4;
const int STYLE_MAN     = 5;

// ============================================================================
// Math & Color Helper Functions
// ============================================================================
int clampRGB(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

GLfloat clampF(GLfloat v, GLfloat lo, GLfloat hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int lerpInt(int a, int b, GLfloat t) {
    t = clampF(t, 0.0f, 1.0f);
    return clampRGB((int)(a + (b - a) * t));
}

GLfloat lerpF(GLfloat a, GLfloat b, GLfloat t) {
    t = clampF(t, 0.0f, 1.0f);
    return a + (b - a) * t;
}

GLfloat smoothStep(GLfloat t) {
    t = clampF(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

GLfloat phaseT(GLfloat t, GLfloat t0, GLfloat t1) {
    if (t1 <= t0) return 1.0f;
    return smoothStep((t - t0) / (t1 - t0));
}

GLfloat linearT(GLfloat t, GLfloat t0, GLfloat t1) {
    if (t1 <= t0) return 1.0f;
    return clampF((t - t0) / (t1 - t0), 0.0f, 1.0f);
}

void setTimeColor(int r, int g, int b) {
    glColor3ub(clampRGB((int)(r * shadeR)),
               clampRGB((int)(g * shadeG)),
               clampRGB((int)(b * shadeB)));
}

void setTimeColorA(int r, int g, int b, int a) {
    glColor4ub(clampRGB((int)(r * shadeR)),
               clampRGB((int)(g * shadeG)),
               clampRGB((int)(b * shadeB)),
               clampRGB(a));
}

// ============================================================================
// Basic Drawing Primitives (demoCodeSir.txt style)
// ============================================================================
void drawCircle(GLfloat p1, GLfloat q1, GLfloat r1, int r, int g, int b) {
    int i;
    int segments = 36;
    GLfloat tp2 = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
    glColor3ub(r, g, b);
    glVertex2f(p1, q1);
    for (i = 0; i <= segments; i++) {
        glVertex2f(p1 + r1 * cos(i * tp2 / segments),
                   q1 + r1 * sin(i * tp2 / segments));
    }
    glEnd();
}

void drawCircleA(GLfloat p1, GLfloat q1, GLfloat r1, int r, int g, int b, int a) {
    int i;
    int segments = 32;
    GLfloat tp2 = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
    glColor4ub(r, g, b, a);
    glVertex2f(p1, q1);
    for (i = 0; i <= segments; i++) {
        glVertex2f(p1 + r1 * cos(i * tp2 / segments),
                   q1 + r1 * sin(i * tp2 / segments));
    }
    glEnd();
}

void drawCircleShaded(GLfloat p1, GLfloat q1, GLfloat r1, int r, int g, int b) {
    drawCircle(p1, q1, r1,
               clampRGB((int)(r * shadeR)),
               clampRGB((int)(g * shadeG)),
               clampRGB((int)(b * shadeB)));
}

void drawEllipse(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, int r, int g, int b) {
    int i;
    int segments = 32;
    GLfloat tp2 = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
    glColor3ub(r, g, b);
    glVertex2f(cx, cy);
    for (i = 0; i <= segments; i++) {
        glVertex2f(cx + rx * cos(i * tp2 / segments),
                   cy + ry * sin(i * tp2 / segments));
    }
    glEnd();
}

void drawEllipseA(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, int r, int g, int b, int a) {
    int i;
    int segments = 32;
    GLfloat tp2 = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
    glColor4ub(r, g, b, a);
    glVertex2f(cx, cy);
    for (i = 0; i <= segments; i++) {
        glVertex2f(cx + rx * cos(i * tp2 / segments),
                   cy + ry * sin(i * tp2 / segments));
    }
    glEnd();
}

void drawEllipseShaded(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, int r, int g, int b) {
    drawEllipse(cx, cy, rx, ry,
                clampRGB((int)(r * shadeR)),
                clampRGB((int)(g * shadeG)),
                clampRGB((int)(b * shadeB)));
}

void drawCircleOutline(GLfloat cx, GLfloat cy, GLfloat r1, GLfloat width, int r, int g, int b) {
    int i;
    int segments = 48;
    GLfloat tp2 = 2.0f * PI;
    glLineWidth(width);
    glColor3ub(r, g, b);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < segments; i++) {
        glVertex2f(cx + r1 * cos(i * tp2 / segments),
                   cy + r1 * sin(i * tp2 / segments));
    }
    glEnd();
    glLineWidth(1.0f);
}

void drawGlow(GLfloat x, GLfloat y, GLfloat outerR, int r, int g, int b, int alpha) {
    drawCircleA(x, y, outerR,         r, g, b, alpha / 8);
    drawCircleA(x, y, outerR * 0.72f, r, g, b, alpha / 5);
    drawCircleA(x, y, outerR * 0.48f, r, g, b, alpha / 3);
    drawCircleA(x, y, outerR * 0.25f, 255, 250, 215, alpha / 2);
}

// Reusable ground shadow helper (soft layered ellipse)
void drawGroundShadow(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, int alpha) {
    drawEllipseA(cx, cy, rx * 1.15f, ry * 1.15f, 10, 18, 12, alpha / 2);
    drawEllipseA(cx, cy, rx * 0.85f, ry * 0.85f, 8,  14, 10, alpha);
}

// Draw a filled capsule/thick limb from (x1,y1) to (x2,y2)
void drawLimb(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2, GLfloat halfW,
              int r, int g, int b, bool shaded) {
    GLfloat dx = x2 - x1;
    GLfloat dy = y2 - y1;
    GLfloat len = sqrt(dx * dx + dy * dy);
    if (len < 0.0001f) return;
    GLfloat nx = -dy / len * halfW;
    GLfloat ny =  dx / len * halfW;

    if (shaded) setTimeColor(r, g, b);
    else glColor3ub(r, g, b);

    glBegin(GL_QUADS);
    glVertex2f(x1 + nx, y1 + ny);
    glVertex2f(x1 - nx, y1 - ny);
    glVertex2f(x2 - nx, y2 - ny);
    glVertex2f(x2 + nx, y2 + ny);
    glEnd();

    if (shaded) {
        drawCircleShaded(x1, y1, halfW, r, g, b);
        drawCircleShaded(x2, y2, halfW, r, g, b);
    } else {
        drawCircle(x1, y1, halfW, r, g, b);
        drawCircle(x2, y2, halfW, r, g, b);
    }
}

void drawText(GLfloat x, GLfloat y, const char* text, void* font, int r, int g, int b) {
    glColor3ub(r, g, b);
    glRasterPos2f(x, y);
    for (int i = 0; text[i] != '\0'; i++) {
        glutBitmapCharacter(font, text[i]);
    }
}

void drawTextCentered(GLfloat cx, GLfloat y, const char* text, int r, int g, int b) {
    int widthPx = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        widthPx += glutBitmapWidth(GLUT_BITMAP_HELVETICA_10, text[i]);
    }
    GLfloat winW = (GLfloat)glutGet(GLUT_WINDOW_WIDTH);
    if (winW < 1.0f) winW = 960.0f;
    GLfloat textW = (widthPx / winW) * (2.0f * worldHalfW) / camZoom;
    drawText(cx - textW * 0.5f, y, text, GLUT_BITMAP_HELVETICA_10, r, g, b);
}

// ============================================================================
// Detailed Hand-Held Items (Ice Cream Cone, Nut Packet, Baskets, Crop Bundle)
// ============================================================================
void drawIceCreamCone(GLfloat x, GLfloat y, GLfloat scale) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    // Waffle cone
    setTimeColor(222, 168, 92);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.015f,  0.008f);
    glVertex2f( 0.015f,  0.008f);
    glVertex2f( 0.000f, -0.026f);
    glEnd();
    // Cone rim line
    setTimeColor(186, 130, 62);
    glBegin(GL_LINES);
    glVertex2f(-0.015f, 0.008f); glVertex2f(0.015f, 0.008f);
    glEnd();
    // Pink scoop
    drawCircleShaded(0.0f, 0.018f, 0.016f, 255, 118, 178);
    // Tiny cream swirl & cherry
    drawCircleShaded(0.0f, 0.032f, 0.006f, 232, 36, 58);
    glPopMatrix();
}

void drawNutPacket(GLfloat x, GLfloat y, GLfloat scale) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    // Paper cone packet
    setTimeColor(238, 212, 165);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.016f,  0.010f);
    glVertex2f( 0.016f,  0.010f);
    glVertex2f( 0.000f, -0.024f);
    glEnd();
    // Golden peanuts sticking out top
    drawCircleShaded(-0.008f, 0.014f, 0.0085f, 198, 142, 52);
    drawCircleShaded( 0.008f, 0.014f, 0.0085f, 212, 158, 62);
    drawCircleShaded( 0.000f, 0.021f, 0.0085f, 186, 128, 44);
    glPopMatrix();
}

void drawNutBasket(GLfloat bx, GLfloat by, GLfloat scale) {
    glPushMatrix();
    glTranslatef(bx, by, 0.0f);
    glScalef(scale, scale, 1.0f);
    // Basket body
    glBegin(GL_QUADS);
    setTimeColor(156, 94, 42);
    glVertex2f(-0.052f, -0.022f);
    glVertex2f( 0.052f, -0.022f);
    glVertex2f( 0.064f,  0.028f);
    glVertex2f(-0.064f,  0.028f);
    glEnd();
    // Basket rim
    setTimeColor(118, 66, 26);
    glBegin(GL_QUADS);
    glVertex2f(-0.068f, 0.024f);
    glVertex2f( 0.068f, 0.024f);
    glVertex2f( 0.068f, 0.034f);
    glVertex2f(-0.068f, 0.034f);
    glEnd();
    // Nuts & pink ice-cream/sweets piled inside
    drawCircleShaded(-0.030f, 0.036f, 0.017f, 212, 160, 62);
    drawCircleShaded( 0.000f, 0.042f, 0.018f, 198, 142, 48);
    drawCircleShaded( 0.030f, 0.036f, 0.017f, 255, 118, 178);
    drawCircleShaded(-0.014f, 0.052f, 0.014f, 224, 175, 72);
    drawCircleShaded( 0.016f, 0.052f, 0.014f, 255, 140, 192);
    glPopMatrix();
}

void drawSeedBasket(GLfloat bx, GLfloat by, GLfloat scale) {
    glPushMatrix();
    glTranslatef(bx, by, 0.0f);
    glScalef(scale, scale, 1.0f);
    // Woven bamboo basket
    glBegin(GL_QUADS);
    setTimeColor(156, 102, 46);
    glVertex2f(-0.052f, -0.022f);
    glVertex2f( 0.052f, -0.022f);
    glVertex2f( 0.064f,  0.028f);
    glVertex2f(-0.064f,  0.028f);
    glEnd();
    setTimeColor(118, 72, 28);
    glBegin(GL_QUADS);
    glVertex2f(-0.068f, 0.024f);
    glVertex2f( 0.068f, 0.024f);
    glVertex2f( 0.068f, 0.034f);
    glVertex2f(-0.068f, 0.034f);
    glEnd();
    // Golden paddy seeds piled inside
    drawCircleShaded(-0.030f, 0.036f, 0.017f, 218, 182, 62);
    drawCircleShaded( 0.000f, 0.044f, 0.019f, 232, 198, 74);
    drawCircleShaded( 0.030f, 0.036f, 0.017f, 212, 172, 56);
    drawCircleShaded(-0.014f, 0.052f, 0.014f, 240, 208, 86);
    drawCircleShaded( 0.015f, 0.050f, 0.014f, 224, 188, 66);
    glPopMatrix();
}

void drawCutCropBundle(GLfloat bx, GLfloat by, GLfloat scale) {
    glPushMatrix();
    glTranslatef(bx, by, 0.0f);
    glScalef(scale, scale, 1.0f);
    glRotatef(-18.0f, 0.0f, 0.0f, 1.0f);

    glBegin(GL_TRIANGLES);
    setTimeColor(232, 198, 66);
    glVertex2f(-0.052f, -0.016f);
    glVertex2f(-0.052f,  0.028f);
    glVertex2f( 0.015f,  0.006f);
    glVertex2f( 0.060f, -0.020f);
    glVertex2f( 0.060f,  0.030f);
    glVertex2f(-0.010f,  0.006f);
    glEnd();

    glBegin(GL_QUADS);
    setTimeColor(168, 128, 42);
    glVertex2f(-0.018f, -0.010f);
    glVertex2f( 0.018f, -0.010f);
    glVertex2f( 0.018f,  0.020f);
    glVertex2f(-0.018f,  0.020f);
    setTimeColor(125, 65, 25);
    glVertex2f(-0.006f, -0.013f);
    glVertex2f( 0.006f, -0.013f);
    glVertex2f( 0.006f,  0.023f);
    glVertex2f(-0.006f,  0.023f);
    glEnd();
    glPopMatrix();
}

// ============================================================================
// Detailed Human Character Function (Proper Head, Neck, Torso, Hands & Legs)
// Origin (x, y) is the ground contact between the feet.
// facing: +1 faces right, -1 faces left (ALWAYS match walking direction!)
// ============================================================================
void drawHumanArm(GLfloat shoulderX, GLfloat shoulderY, GLfloat angleDeg,
                  GLfloat bendDeg, int sleeveR, int sleeveG, int sleeveB,
                  int skinR, int skinG, int skinB, bool shaded,
                  GLfloat& handOutX, GLfloat& handOutY) {
    GLfloat ang1 = (angleDeg - 90.0f) * PI / 180.0f;
    GLfloat upperLen = 0.048f;
    GLfloat foreLen  = 0.044f;

    GLfloat elbowX = shoulderX + upperLen * cos(ang1);
    GLfloat elbowY = shoulderY + upperLen * sin(ang1);

    GLfloat ang2 = (angleDeg + bendDeg - 90.0f) * PI / 180.0f;
    GLfloat wristX = elbowX + foreLen * cos(ang2);
    GLfloat wristY = elbowY + foreLen * sin(ang2);

    drawLimb(shoulderX, shoulderY, elbowX, elbowY, 0.0115f, sleeveR, sleeveG, sleeveB, shaded);
    drawLimb(elbowX, elbowY, wristX, wristY, 0.0090f, skinR, skinG, skinB, shaded);
    if (shaded) {
        drawCircleShaded(wristX, wristY, 0.0115f, skinR, skinG, skinB);
        drawCircleShaded(wristX + 0.007f * cos(ang2 + 0.9f),
                         wristY + 0.007f * sin(ang2 + 0.9f),
                         0.0055f, skinR, skinG, skinB);
    } else {
        drawCircle(wristX, wristY, 0.0115f, skinR, skinG, skinB);
        drawCircle(wristX + 0.007f * cos(ang2 + 0.9f),
                   wristY + 0.007f * sin(ang2 + 0.9f),
                   0.0055f, skinR, skinG, skinB);
    }

    handOutX = wristX;
    handOutY = wristY;
}

void drawHumanLeg(GLfloat hipX, GLfloat hipY, GLfloat swingDeg, bool sitting,
                  int pantR, int pantG, int pantB,
                  int skinR, int skinG, int skinB,
                  int shoeR, int shoeG, int shoeB, bool shaded) {
    GLfloat kneeX, kneeY, ankleX, ankleY;
    if (sitting) {
        kneeX  = hipX + 0.042f;
        kneeY  = hipY - 0.006f;
        ankleX = kneeX + 0.010f;
        ankleY = kneeY - 0.056f;
    } else {
        GLfloat rad = (swingDeg - 90.0f) * PI / 180.0f;
        GLfloat thighLen = 0.048f;
        GLfloat shinLen  = 0.048f;
        kneeX = hipX + thighLen * cos(rad);
        kneeY = hipY + thighLen * sin(rad);
        GLfloat kneeBend = (swingDeg < 0.0f) ? swingDeg * 0.45f : -swingDeg * 0.12f;
        GLfloat ang2 = (swingDeg + kneeBend - 90.0f) * PI / 180.0f;
        ankleX = kneeX + shinLen * cos(ang2);
        ankleY = kneeY + shinLen * sin(ang2);
    }

    drawLimb(hipX, hipY, kneeX, kneeY, 0.014f, pantR, pantG, pantB, shaded);
    drawLimb(kneeX, kneeY, (kneeX + ankleX) * 0.5f, (kneeY + ankleY) * 0.5f,
             0.0125f, pantR, pantG, pantB, shaded);
    drawLimb((kneeX + ankleX) * 0.5f, (kneeY + ankleY) * 0.5f, ankleX, ankleY,
             0.010f, skinR, skinG, skinB, shaded);

    if (shaded) drawEllipseShaded(ankleX + 0.011f, ankleY - 0.004f, 0.018f, 0.0085f, shoeR, shoeG, shoeB);
    else        drawEllipse(ankleX + 0.011f, ankleY - 0.004f, 0.018f, 0.0085f, shoeR, shoeG, shoeB);
}

void drawHuman(GLfloat x, GLfloat y, GLfloat scale, int facing,
               int shirtR, int shirtG, int shirtB,
               int pantR, int pantG, int pantB,
               int skinR, int skinG, int skinB,
               int hairR, int hairG, int hairB,
               int style, GLfloat walkPhase,
               GLfloat backArmAngle, GLfloat frontArmAngle,
               bool happy, bool sitting, bool shaded,
               GLfloat* frontHandWorldX = NULL, GLfloat* frontHandWorldY = NULL) {
    GLfloat swing = sitting ? 0.0f : 26.0f * sin(walkPhase);
    GLfloat bob = sitting ? 0.0f : 0.006f * fabs(sin(walkPhase));

    GLfloat fhx = 0.0f, fhy = 0.0f;
    GLfloat bhx = 0.0f, bhy = 0.0f;

    // Ground cast shadow in world space (always stretches slightly left away from sun)
    if (!sitting) {
        int sAlpha = shaded ? ((dcolor == 2) ? 55 : ((dcolor == 1) ? 95 : 88)) : 82;
        GLfloat sOffX = shaded ? ((dcolor == 1) ? -0.055f : -0.032f) : -0.012f;
        GLfloat sRadX = shaded ? ((dcolor == 1) ? 0.088f : 0.068f) : 0.052f;
        drawGroundShadow(x + sOffX * scale, y - 0.005f, sRadX * scale, 0.016f * scale, sAlpha);
    }

    glPushMatrix();
    glTranslatef(x, y + bob * scale, 0.0f);
    glScalef(scale * facing, scale, 1.0f);

    GLfloat hipY = sitting ? 0.072f : 0.098f;
    GLfloat torsoTopY = hipY + 0.112f;
    GLfloat shoulderY = torsoTopY - 0.016f;
    GLfloat headCenterY = torsoTopY + 0.048f;

    int shoeR = (style == STYLE_FARMER || style == STYLE_BOATMAN) ? 102 : 45;
    int shoeG = (style == STYLE_FARMER || style == STYLE_BOATMAN) ? 72  : 38;
    int shoeB = (style == STYLE_FARMER || style == STYLE_BOATMAN) ? 48  : 35;

    // 1. Back leg
    drawHumanLeg(-0.012f, hipY, -swing, sitting, pantR, pantG, pantB,
                 skinR, skinG, skinB, shoeR, shoeG, shoeB, shaded);

    // 2. Back arm
    GLfloat backBend = (backArmAngle > 30.0f) ? 18.0f : 12.0f;
    drawHumanArm(-0.022f, shoulderY, backArmAngle, backBend,
                 shirtR, shirtG, shirtB, skinR, skinG, skinB, shaded, bhx, bhy);

    // 3. Front leg
    drawHumanLeg(0.012f, hipY, swing, sitting,
                 clampRGB(pantR + 12), clampRGB(pantG + 12), clampRGB(pantB + 12),
                 skinR, skinG, skinB, shoeR, shoeG, shoeB, shaded);

    // Lungi / saree skirt drape over hips
    if (style == STYLE_FARMER || style == STYLE_SELLER || style == STYLE_BOATMAN) {
        if (shaded) setTimeColor(pantR, pantG, pantB);
        else glColor3ub(pantR, pantG, pantB);
        glBegin(GL_QUADS);
        glVertex2f(-0.030f, hipY + 0.012f);
        glVertex2f( 0.030f, hipY + 0.012f);
        glVertex2f( 0.034f, hipY - 0.048f);
        glVertex2f(-0.034f, hipY - 0.048f);
        glEnd();
        if (shaded) setTimeColor(clampRGB(pantR + 35), clampRGB(pantG + 35), clampRGB(pantB + 35));
        else glColor3ub(clampRGB(pantR + 35), clampRGB(pantG + 35), clampRGB(pantB + 35));
        glBegin(GL_QUADS);
        glVertex2f(-0.033f, hipY - 0.036f);
        glVertex2f( 0.033f, hipY - 0.036f);
        glVertex2f( 0.034f, hipY - 0.044f);
        glVertex2f(-0.034f, hipY - 0.044f);
        glEnd();
    } else if (style == STYLE_WOMAN) {
        if (shaded) setTimeColor(pantR, pantG, pantB);
        else glColor3ub(pantR, pantG, pantB);
        glBegin(GL_QUADS);
        glVertex2f(-0.030f, hipY + 0.012f);
        glVertex2f( 0.030f, hipY + 0.012f);
        glVertex2f( 0.040f, 0.012f);
        glVertex2f(-0.038f, 0.012f);
        glEnd();
        if (shaded) setTimeColor(235, 195, 70);
        else glColor3ub(235, 195, 70);
        glBegin(GL_QUADS);
        glVertex2f(-0.038f, 0.012f);
        glVertex2f( 0.040f, 0.012f);
        glVertex2f( 0.040f, 0.024f);
        glVertex2f(-0.038f, 0.024f);
        glEnd();
    }

    // 4. Torso (subtle side shading for depth)
    if (shaded) setTimeColor(shirtR, shirtG, shirtB);
    else glColor3ub(shirtR, shirtG, shirtB);
    glBegin(GL_QUADS);
    glVertex2f(-0.028f, hipY - 0.002f);
    glVertex2f( 0.028f, hipY - 0.002f);
    glVertex2f( 0.035f, torsoTopY - 0.008f);
    glVertex2f(-0.035f, torsoTopY - 0.008f);
    glEnd();
    // Slight shadow strip along back side of shirt
    if (shaded) setTimeColorA(0, 0, 0, 42);
    else glColor4ub(0, 0, 0, 42);
    glBegin(GL_QUADS);
    glVertex2f(-0.028f, hipY - 0.002f);
    glVertex2f(-0.012f, hipY - 0.002f);
    glVertex2f(-0.016f, torsoTopY - 0.008f);
    glVertex2f(-0.035f, torsoTopY - 0.008f);
    glEnd();

    if (shaded) drawEllipseShaded(0.0f, torsoTopY - 0.010f, 0.037f, 0.014f, shirtR, shirtG, shirtB);
    else        drawEllipse(0.0f, torsoTopY - 0.010f, 0.037f, 0.014f, shirtR, shirtG, shirtB);

    // Traditional outfit accents
    if (style == STYLE_FARMER) {
        if (shaded) setTimeColor(205, 40, 38);
        else glColor3ub(205, 40, 38);
        glBegin(GL_QUADS);
        glVertex2f(-0.028f, torsoTopY - 0.002f);
        glVertex2f(-0.005f, torsoTopY - 0.002f);
        glVertex2f( 0.010f, hipY + 0.032f);
        glVertex2f(-0.014f, hipY + 0.032f);
        glEnd();
        if (shaded) setTimeColor(245, 240, 230);
        else glColor3ub(245, 240, 230);
        glBegin(GL_LINES);
        glVertex2f(-0.020f, torsoTopY - 0.015f); glVertex2f(0.001f, torsoTopY - 0.015f);
        glVertex2f(-0.013f, hipY + 0.052f);      glVertex2f(0.006f, hipY + 0.052f);
        glEnd();
    } else if (style == STYLE_WOMAN) {
        if (shaded) setTimeColor(pantR, pantG, pantB);
        else glColor3ub(pantR, pantG, pantB);
        glBegin(GL_QUADS);
        glVertex2f(-0.032f, torsoTopY - 0.004f);
        glVertex2f(-0.008f, torsoTopY - 0.004f);
        glVertex2f( 0.030f, hipY + 0.005f);
        glVertex2f( 0.006f, hipY + 0.005f);
        glEnd();
    } else if (style == STYLE_MAN || style == STYLE_SELLER) {
        if (shaded) setTimeColor(clampRGB(shirtR - 35), clampRGB(shirtG - 35), clampRGB(shirtB - 35));
        else glColor3ub(clampRGB(shirtR - 35), clampRGB(shirtG - 35), clampRGB(shirtB - 35));
        glBegin(GL_LINES);
        glVertex2f(0.008f, torsoTopY - 0.002f);
        glVertex2f(0.008f, torsoTopY - 0.048f);
        glEnd();
        drawCircle(0.008f, torsoTopY - 0.018f, 0.003f, 245, 245, 230);
        drawCircle(0.008f, torsoTopY - 0.032f, 0.003f, 245, 245, 230);
    }

    // Belt / waist sash
    if (style != STYLE_WOMAN) {
        if (shaded) setTimeColor(65, 42, 24);
        else glColor3ub(65, 42, 24);
        glBegin(GL_QUADS);
        glVertex2f(-0.029f, hipY + 0.003f);
        glVertex2f( 0.029f, hipY + 0.003f);
        glVertex2f( 0.029f, hipY - 0.007f);
        glVertex2f(-0.029f, hipY - 0.007f);
        glEnd();
    }

    // 5. Neck
    if (shaded) setTimeColor(skinR, skinG, skinB);
    else glColor3ub(skinR, skinG, skinB);
    glBegin(GL_QUADS);
    glVertex2f(-0.010f, torsoTopY - 0.006f);
    glVertex2f( 0.010f, torsoTopY - 0.006f);
    glVertex2f( 0.010f, headCenterY - 0.024f);
    glVertex2f(-0.010f, headCenterY - 0.024f);
    glEnd();

    // 6. Head, Ears, Hair, Face
    if (shaded) drawCircleShaded(-0.031f, headCenterY - 0.002f, 0.008f, skinR - 10, skinG - 10, skinB - 10);
    else        drawCircle(-0.031f, headCenterY - 0.002f, 0.008f, clampRGB(skinR - 10), clampRGB(skinG - 10), clampRGB(skinB - 10));

    if (style == STYLE_WOMAN) {
        if (shaded) drawCircleShaded(-0.034f, headCenterY + 0.004f, 0.018f, hairR, hairG, hairB);
        else        drawCircle(-0.034f, headCenterY + 0.004f, 0.018f, hairR, hairG, hairB);
        if (shaded) drawCircleShaded(-0.026f, headCenterY + 0.016f, 0.006f, 235, 70, 95);
        else        drawCircle(-0.026f, headCenterY + 0.016f, 0.006f, 235, 70, 95);
    }

    if (shaded) drawCircleShaded(0.0f, headCenterY, 0.034f, skinR, skinG, skinB);
    else        drawCircle(0.0f, headCenterY, 0.034f, skinR, skinG, skinB);

    // Hair cap
    if (shaded) setTimeColor(hairR, hairG, hairB);
    else glColor3ub(hairR, hairG, hairB);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(-0.004f, headCenterY + 0.010f);
    for (int i = 0; i <= 18; i++) {
        GLfloat a = (25.0f + i * 11.5f) * PI / 180.0f;
        glVertex2f(0.0f + 0.036f * cos(a), headCenterY + 0.035f * sin(a));
    }
    glEnd();

    // Eyes
    drawCircle(0.008f, headCenterY + 0.004f, 0.0048f, 255, 255, 255);
    drawCircle(0.021f, headCenterY + 0.004f, 0.0048f, 255, 255, 255);
    drawCircle(0.010f, headCenterY + 0.004f, 0.0028f, 25, 20, 18);
    drawCircle(0.022f, headCenterY + 0.004f, 0.0028f, 25, 20, 18);

    // Eyebrows
    glColor3ub(clampRGB(hairR), clampRGB(hairG), clampRGB(hairB));
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(0.003f, headCenterY + 0.012f); glVertex2f(0.013f, headCenterY + 0.013f);
    glVertex2f(0.017f, headCenterY + 0.013f); glVertex2f(0.026f, headCenterY + 0.011f);
    glEnd();
    glLineWidth(1.0f);

    // Nose
    if (shaded) drawCircleShaded(0.019f, headCenterY - 0.004f, 0.0032f, skinR - 22, skinG - 22, skinB - 22);
    else        drawCircle(0.019f, headCenterY - 0.004f, 0.0032f, clampRGB(skinR - 22), clampRGB(skinG - 22), clampRGB(skinB - 22));

    // Rosy cheek for kids & women
    if (style == STYLE_CHILD || style == STYLE_WOMAN) {
        drawCircleA(0.004f, headCenterY - 0.006f, 0.0065f, 240, 120, 120, 95);
    }

    // Smile
    glColor3ub(135, 45, 40);
    glLineWidth(1.4f);
    glBegin(GL_LINE_STRIP);
    if (happy) {
        for (int i = 0; i <= 10; i++) {
            GLfloat a = PI + 0.15f + i * (PI - 0.3f) / 10.0f;
            glVertex2f(0.014f + 0.011f * cos(a), headCenterY - 0.010f + 0.009f * sin(a));
        }
    } else {
        for (int i = 0; i <= 8; i++) {
            GLfloat a = PI + 0.35f + i * (PI - 0.7f) / 8.0f;
            glVertex2f(0.014f + 0.009f * cos(a), headCenterY - 0.011f + 0.005f * sin(a));
        }
    }
    glEnd();
    glLineWidth(1.0f);

    // Headwear per role
    if (style == STYLE_FARMER) {
        if (shaded) setTimeColor(228, 188, 86);
        else glColor3ub(228, 188, 86);
        glBegin(GL_TRIANGLES);
        glVertex2f(-0.070f, headCenterY + 0.016f);
        glVertex2f( 0.070f, headCenterY + 0.016f);
        glVertex2f( 0.000f, headCenterY + 0.074f);
        glEnd();
        if (shaded) setTimeColor(186, 144, 52);
        else glColor3ub(186, 144, 52);
        glBegin(GL_QUADS);
        glVertex2f(-0.070f, headCenterY + 0.014f);
        glVertex2f( 0.070f, headCenterY + 0.014f);
        glVertex2f( 0.068f, headCenterY + 0.020f);
        glVertex2f(-0.068f, headCenterY + 0.020f);
        glEnd();
    } else if (style == STYLE_SELLER) {
        if (shaded) drawEllipseShaded(0.0f, headCenterY + 0.024f, 0.036f, 0.018f, 248, 248, 242);
        else        drawEllipse(0.0f, headCenterY + 0.024f, 0.036f, 0.018f, 248, 248, 242);
        if (shaded) setTimeColor(215, 215, 205);
        else glColor3ub(215, 215, 205);
        glBegin(GL_QUADS);
        glVertex2f(-0.035f, headCenterY + 0.018f);
        glVertex2f( 0.035f, headCenterY + 0.018f);
        glVertex2f( 0.035f, headCenterY + 0.024f);
        glVertex2f(-0.035f, headCenterY + 0.024f);
        glEnd();
    } else if (style == STYLE_BOATMAN) {
        if (shaded) setTimeColor(215, 50, 45);
        else glColor3ub(215, 50, 45);
        glBegin(GL_QUADS);
        glVertex2f(-0.036f, headCenterY + 0.016f);
        glVertex2f( 0.035f, headCenterY + 0.016f);
        glVertex2f( 0.033f, headCenterY + 0.028f);
        glVertex2f(-0.035f, headCenterY + 0.028f);
        glEnd();
    }

    // 7. Front arm
    GLfloat frontBend = (frontArmAngle > 25.0f) ? 20.0f : 14.0f;
    drawHumanArm(0.020f, shoulderY, frontArmAngle, frontBend,
                 clampRGB(shirtR + 10), clampRGB(shirtG + 10), clampRGB(shirtB + 10),
                 skinR, skinG, skinB, shaded, fhx, fhy);

    glPopMatrix();

    if (frontHandWorldX != NULL) *frontHandWorldX = x + facing * scale * fhx;
    if (frontHandWorldY != NULL) *frontHandWorldY = y + bob * scale + scale * fhy;
}

// ============================================================================
// Shared Environment Drawing Functions (Clean Sun/Moon, Shadows!)
// ============================================================================
void drawSky() {
    glBegin(GL_QUADS);
    glColor3ub(sx1, sx2, sx3);
    glVertex2f(-worldHalfW - 0.1f, -0.15f);
    glVertex2f( worldHalfW + 0.1f, -0.15f);
    glColor3ub(sy1, sy2, sy3);
    glVertex2f( worldHalfW + 0.1f,  1.1f);
    glVertex2f(-worldHalfW - 0.1f,  1.1f);
    glEnd();

    // Twinkling stars in dusk/night
    if (dcolor >= 1) {
        GLfloat starAlphaF = (dcolor == 2) ? 1.0f : linearT(storyTime, 45.0f, 50.0f);
        if (starAlphaF > 0.05f) {
            GLfloat starX[20] = {-1.38f, -1.16f, -0.94f, -0.72f, -0.50f, -0.28f, -0.06f,
                                  0.14f,  0.36f,  0.58f,  0.82f,  1.05f,  1.28f, -1.24f,
                                 -0.62f,  0.04f,  0.48f,  0.96f,  1.38f, -0.34f};
            GLfloat starY[20] = { 0.88f,  0.64f,  0.92f,  0.74f,  0.86f,  0.56f,  0.90f,
                                  0.69f,  0.85f,  0.62f,  0.91f,  0.72f,  0.84f,  0.44f,
                                  0.46f,  0.40f,  0.42f,  0.48f,  0.58f,  0.78f};
            for (int i = 0; i < 20; i++) {
                GLfloat twinkle = 0.55f + 0.45f * fabs(sin(tick * 2.2f + i * 1.1f));
                int a = (int)(255 * starAlphaF * twinkle);
                drawCircleA(starX[i], starY[i], 0.009f + 0.003f * (i % 2), 255, 250, 220, a);
            }
        }
    }
}

void drawSunAndMoon() {
    // Clean sun disc ONLY (no outer shades/halos!)
    if (dcolor < 2) {
        GLfloat sunT = (dcolor == 1) ? linearT(storyTime, T_SCENE2_END, 49.5f) : 0.0f;
        int coreR = 255;
        int coreG = lerpInt(222, 108, sunT);
        int coreB = lerpInt(38,  32,  sunT);
        drawCircle(0.96f, 0.74f + suny, 0.090f, coreR, coreG, coreB);
    }

    // Clean moon disc ONLY (no outer shades/halos!)
    if (moony > -0.25f) {
        glPushMatrix();
        glTranslatef(-0.88f, moony, 0.0f);
        drawCircle(0.0f, 0.0f, 0.088f, 248, 248, 232);
        drawCircle(-0.026f, 0.022f, 0.016f, 215, 218, 204);
        drawCircle( 0.028f,-0.020f, 0.013f, 215, 218, 204);
        drawCircle(-0.004f,-0.032f, 0.009f, 222, 224, 212);
        glPopMatrix();
    }
}

void drawSingleCloud(GLfloat cx, GLfloat cy, GLfloat s) {
    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    drawCircleShaded(-0.10f * s, -0.01f * s, 0.068f * s, 255, 255, 255);
    drawCircleShaded( 0.00f * s,  0.00f * s, 0.088f * s, 255, 255, 255);
    drawCircleShaded( 0.10f * s,  0.02f * s, 0.095f * s, 255, 255, 255);
    drawCircleShaded( 0.20f * s, -0.01f * s, 0.072f * s, 255, 255, 255);
    drawEllipseShaded(0.05f * s, -0.035f * s, 0.20f * s, 0.042f * s, 236, 244, 250);
    glPopMatrix();
}

void drawClouds() {
    drawSingleCloud(cloudx1, 0.80f, 1.00f);
    drawSingleCloud(cloudx2, 0.65f, 0.86f);
    drawSingleCloud(cloudx3, 0.78f, 0.75f);
}

void drawMountains() {
    glBegin(GL_TRIANGLES);
    setTimeColor(122, 152, 180);
    glVertex2f(0.18f, -0.15f); glVertex2f(0.82f, -0.15f); glVertex2f(0.50f,  0.38f);
    setTimeColor(112, 142, 172);
    glVertex2f(0.75f, -0.15f); glVertex2f(1.58f, -0.15f); glVertex2f(1.18f,  0.40f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setTimeColor(94, 130, 88);
    glVertex2f(0.40f, -0.15f); glVertex2f(0.84f, -0.15f); glVertex2f(0.84f,  0.54f);
    setTimeColor(58, 86, 60);
    glVertex2f(0.84f, -0.15f); glVertex2f(1.28f, -0.15f); glVertex2f(0.84f,  0.54f);

    setTimeColor(246, 250, 255);
    glVertex2f(0.70f, 0.32f); glVertex2f(0.84f, 0.35f); glVertex2f(0.84f, 0.54f);
    setTimeColor(208, 224, 240);
    glVertex2f(0.84f, 0.35f); glVertex2f(0.98f, 0.32f); glVertex2f(0.84f, 0.54f);

    setTimeColor(102, 138, 94);
    glVertex2f(0.96f, -0.15f); glVertex2f(1.28f, -0.15f); glVertex2f(1.28f,  0.44f);
    setTimeColor(64, 92, 64);
    glVertex2f(1.28f, -0.15f); glVertex2f(1.60f, -0.15f); glVertex2f(1.28f,  0.44f);

    setTimeColor(246, 250, 255);
    glVertex2f(1.16f, 0.25f); glVertex2f(1.28f, 0.28f); glVertex2f(1.28f, 0.44f);
    setTimeColor(208, 224, 240);
    glVertex2f(1.28f, 0.28f); glVertex2f(1.40f, 0.25f); glVertex2f(1.28f, 0.44f);
    glEnd();

    drawCircleShaded(-1.35f, -0.19f, 0.14f, 64, 146, 62);
    drawCircleShaded(-1.12f, -0.20f, 0.12f, 56, 138, 56);
    drawCircleShaded( 0.48f, -0.19f, 0.12f, 60, 146, 58);
    drawCircleShaded( 0.68f, -0.18f, 0.14f, 52, 136, 52);
    drawCircleShaded( 0.92f, -0.19f, 0.13f, 60, 146, 58);
    drawCircleShaded( 1.15f, -0.18f, 0.14f, 52, 136, 52);
    drawCircleShaded( 1.38f, -0.19f, 0.12f, 60, 146, 58);
}

void drawLandAndPath() {
    // Grass land
    glBegin(GL_QUADS);
    glColor3ub(lr, lg, lb);
    glVertex2f(-worldHalfW - 0.1f, -0.15f);
    glVertex2f( worldHalfW + 0.1f, -0.15f);
    glColor3ub(lr2, lg2, lb2);
    glVertex2f( worldHalfW + 0.1f, -0.68f);
    glVertex2f(-worldHalfW - 0.1f, -0.68f);
    glEnd();

    setTimeColorA(115, 202, 92, 42);
    glBegin(GL_QUADS);
    glVertex2f(-1.6f, -0.35f); glVertex2f(1.6f, -0.35f);
    glVertex2f( 1.6f, -0.46f); glVertex2f(-1.6f, -0.46f);
    glEnd();

    // Horizontal riverside village dirt path
    setTimeColor(162, 132, 88);
    glBegin(GL_QUADS);
    glVertex2f(-worldHalfW - 0.1f, -0.56f); glVertex2f(worldHalfW + 0.1f, -0.56f);
    glVertex2f( worldHalfW + 0.1f, -0.655f); glVertex2f(-worldHalfW - 0.1f, -0.655f);
    glEnd();
    setTimeColor(202, 172, 122);
    glBegin(GL_QUADS);
    glVertex2f(-worldHalfW - 0.1f, -0.572f); glVertex2f(worldHalfW + 0.1f, -0.572f);
    glVertex2f( worldHalfW + 0.1f, -0.642f); glVertex2f(-worldHalfW - 0.1f, -0.642f);
    glEnd();

    // Winding village path from riverbank straight up to the house door
    int steps = 16;
    GLfloat leftX[17], rightX[17], pathY[17];
    for (int i = 0; i <= steps; i++) {
        GLfloat u = (GLfloat)i / (GLfloat)steps;
        GLfloat cx = lerpF(-0.66f, -0.235f, u) + 0.085f * sin(u * PI);
        GLfloat y  = lerpF(-0.58f, -0.25f, u);
        GLfloat hw = lerpF(0.088f, 0.058f, u);
        leftX[i]  = cx - hw;
        rightX[i] = cx + hw;
        pathY[i]  = y;
    }

    setTimeColor(162, 132, 88);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= steps; i++) {
        glVertex2f(leftX[i] - 0.012f, pathY[i]);
        glVertex2f(rightX[i] + 0.012f, pathY[i]);
    }
    glEnd();
    setTimeColor(206, 176, 126);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= steps; i++) {
        glVertex2f(leftX[i], pathY[i]);
        glVertex2f(rightX[i], pathY[i]);
    }
    glEnd();

    for (int i = 1; i < 8; i++) {
        GLfloat u = i / 8.0f;
        GLfloat cx = lerpF(-0.66f, -0.235f, u) + 0.085f * sin(u * PI);
        GLfloat y  = lerpF(-0.58f, -0.25f, u);
        GLfloat ox = ((i % 2 == 0) ? -0.022f : 0.022f);
        drawEllipseShaded(cx + ox, y, 0.018f, 0.008f, 174, 146, 102);
    }

    // Wooden boat dock / ghat
    setTimeColor(120, 76, 38);
    glBegin(GL_QUADS);
    glVertex2f(0.14f, -0.64f); glVertex2f(0.32f, -0.64f);
    glVertex2f(0.32f, -0.71f); glVertex2f(0.14f, -0.71f);
    glEnd();
    setTimeColor(86, 52, 24);
    glBegin(GL_LINES);
    for (int i = 0; i < 4; i++) {
        GLfloat py = -0.655f - i * 0.016f;
        glVertex2f(0.14f, py); glVertex2f(0.32f, py);
    }
    glEnd();
    setTimeColor(96, 58, 28);
    glBegin(GL_QUADS);
    glVertex2f(0.145f, -0.63f); glVertex2f(0.165f, -0.63f);
    glVertex2f(0.165f, -0.73f); glVertex2f(0.145f, -0.73f);
    glVertex2f(0.295f, -0.63f); glVertex2f(0.315f, -0.63f);
    glVertex2f(0.315f, -0.73f); glVertex2f(0.295f, -0.73f);
    glEnd();
}

void drawRiverAndRipples() {
    glBegin(GL_QUADS);
    glColor3ub(rr, rg, rb);
    glVertex2f(-worldHalfW - 0.1f, -0.68f);
    glVertex2f( worldHalfW + 0.1f, -0.68f);
    glColor3ub(rr2, rg2, rb2);
    glVertex2f( worldHalfW + 0.1f, -1.05f);
    glVertex2f(-worldHalfW - 0.1f, -1.05f);
    glEnd();

    setTimeColor(76, 56, 30);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(-worldHalfW - 0.1f, -0.68f); glVertex2f(worldHalfW + 0.1f, -0.68f);
    glEnd();
    glLineWidth(1.0f);

    setTimeColorA(225, 244, 255, 160);
    for (int k = 0; k < 3; k++) {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 75; i++) {
            GLfloat x = -worldHalfW + i * (2.0f * worldHalfW / 75.0f);
            GLfloat y = -0.74f - k * 0.105f + 0.011f * sin(9.0f * x + tick * 2.2f + k * 1.4f);
            glVertex2f(x, y);
        }
        glEnd();
    }

    GLfloat reflY = -0.73f;
    if (dcolor == 1) {
        drawEllipseA(0.96f, reflY - 0.07f, 0.16f, 0.018f, 255, 175, 85, 50);
        drawEllipseA(0.96f, reflY - 0.14f, 0.11f, 0.013f, 255, 195, 110, 38);
    } else if (dcolor == 2) {
        drawEllipseA(-0.88f, reflY - 0.07f, 0.13f, 0.015f, 235, 242, 255, 48);
        drawEllipseA(-0.88f, reflY - 0.14f, 0.08f, 0.011f, 235, 242, 255, 34);
    }
}

void drawHouse(bool lightsOn, GLfloat doorOpen) {
    // Ground cast shadow under & slightly left of house (stronger in day/evening)
    int shAlpha = (dcolor == 2) ? 65 : ((dcolor == 1) ? 102 : 92);
    GLfloat shShift = (dcolor == 1) ? -0.10f : -0.055f;
    drawGroundShadow(-0.18f + shShift, -0.268f, 0.36f, 0.048f, shAlpha);

    // Stone plinth / foundation
    glBegin(GL_QUADS);
    setTimeColor(138, 124, 110);
    glVertex2f(-0.46f, -0.26f); glVertex2f( 0.14f, -0.26f);
    glVertex2f( 0.14f, -0.23f); glVertex2f(-0.46f, -0.23f);

    // Main wall
    setTimeColor(246, 224, 182);
    glVertex2f(-0.43f, -0.23f); glVertex2f(-0.04f, -0.23f);
    glVertex2f(-0.04f,  0.04f); glVertex2f(-0.43f,  0.04f);

    // Side annex wall (slightly shaded for 3D depth)
    setTimeColor(222, 196, 152);
    glVertex2f(-0.04f, -0.23f); glVertex2f( 0.12f, -0.23f);
    glVertex2f( 0.12f, -0.04f); glVertex2f(-0.04f, -0.04f);
    glEnd();

    // Soft wall shading under roof eaves & left wall edge
    setTimeColorA(35, 22, 14, 52);
    glBegin(GL_QUADS);
    glVertex2f(-0.43f,  0.002f); glVertex2f(-0.04f,  0.002f);
    glVertex2f(-0.04f,  0.032f); glVertex2f(-0.43f,  0.032f);
    glVertex2f(-0.43f, -0.23f);  glVertex2f(-0.395f,-0.23f);
    glVertex2f(-0.395f, 0.032f); glVertex2f(-0.43f,  0.032f);
    glVertex2f(-0.04f, -0.068f); glVertex2f( 0.12f, -0.068f);
    glVertex2f( 0.12f, -0.040f); glVertex2f(-0.04f, -0.040f);
    glEnd();

    // Pitched roof + eaves trim
    glBegin(GL_TRIANGLES);
    setTimeColor(142, 36, 30);
    glVertex2f(-0.495f, 0.025f); glVertex2f(0.020f, 0.025f); glVertex2f(-0.235f, 0.275f);
    setTimeColor(196, 58, 44);
    glVertex2f(-0.482f, 0.040f); glVertex2f(0.008f, 0.040f); glVertex2f(-0.235f, 0.265f);
    // Shaded left slope highlight depth on roof
    setTimeColor(172, 46, 36);
    glVertex2f(-0.482f, 0.040f); glVertex2f(-0.235f, 0.040f); glVertex2f(-0.235f, 0.265f);

    // Side roof
    setTimeColor(168, 46, 38);
    glVertex2f(-0.04f, -0.04f); glVertex2f(0.155f, -0.04f); glVertex2f(-0.04f, 0.08f);
    glEnd();

    // Attic round window
    drawCircleShaded(-0.235f, 0.125f, 0.032f, 102, 51, 26);
    if (lightsOn) {
        drawGlow(-0.235f, 0.125f, 0.085f, 255, 210, 95, 110);
        drawCircle(-0.235f, 0.125f, 0.024f, 255, 224, 115);
    } else {
        drawCircleShaded(-0.235f, 0.125f, 0.024f, 155, 225, 250);
    }

    // Door frame & doorstep
    glBegin(GL_QUADS);
    setTimeColor(90, 48, 22);
    glVertex2f(-0.295f, -0.23f); glVertex2f(-0.175f, -0.23f);
    glVertex2f(-0.175f, -0.02f); glVertex2f(-0.295f, -0.02f);

    setTimeColor(168, 154, 140);
    glVertex2f(-0.315f, -0.26f); glVertex2f(-0.155f, -0.26f);
    glVertex2f(-0.155f, -0.23f); glVertex2f(-0.315f, -0.23f);
    glEnd();

    // Interior room visible behind the swinging door!
    if (doorOpen > 0.02f) {
        if (lightsOn) glColor3ub(218, 168, 82);
        else          setTimeColor(76, 48, 32);
        glBegin(GL_QUADS);
        glVertex2f(-0.285f, -0.23f); glVertex2f(-0.185f, -0.23f);
        glVertex2f(-0.185f, -0.03f); glVertex2f(-0.285f, -0.03f);
        glEnd();
        // Warm glow spilling slightly onto doorstep when open at evening/night
        if (dcolor >= 1) {
            drawEllipseA(-0.235f, -0.24f, 0.09f * doorOpen, 0.028f, 255, 200, 95, 75);
        }
    }

    // Swinging wooden door leaf (pivots around left hinge x = -0.285f)
    GLfloat ang = clampF(doorOpen, 0.0f, 1.0f) * 1.25f;
    GLfloat doorW = 0.100f * cos(ang);
    GLfloat swingDrop = 0.018f * sin(ang);
    glBegin(GL_QUADS);
    setTimeColor(138, 78, 40);
    glVertex2f(-0.285f,         -0.23f);
    glVertex2f(-0.285f + doorW, -0.23f - swingDrop);
    glVertex2f(-0.285f + doorW, -0.03f + swingDrop * 0.6f);
    glVertex2f(-0.285f,         -0.03f);
    glEnd();
    // Door inner panel detail
    setTimeColor(112, 62, 30);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-0.285f + doorW * 0.18f, -0.205f - swingDrop * 0.2f);
    glVertex2f(-0.285f + doorW * 0.82f, -0.205f - swingDrop * 0.8f);
    glVertex2f(-0.285f + doorW * 0.82f, -0.055f + swingDrop * 0.45f);
    glVertex2f(-0.285f + doorW * 0.18f, -0.055f + swingDrop * 0.12f);
    glEnd();
    // Brass doorknob moves with the swinging door
    drawCircleShaded(-0.285f + doorW * 0.84f, -0.13f, 0.0065f, 255, 215, 0);

    // Main wall window
    glBegin(GL_QUADS);
    setTimeColor(102, 51, 26);
    glVertex2f(-0.395f, -0.135f); glVertex2f(-0.318f, -0.135f);
    glVertex2f(-0.318f, -0.042f); glVertex2f(-0.395f, -0.042f);
    if (lightsOn) glColor3ub(255, 222, 112);
    else          setTimeColor(155, 225, 250);
    glVertex2f(-0.388f, -0.128f); glVertex2f(-0.325f, -0.128f);
    glVertex2f(-0.325f, -0.049f); glVertex2f(-0.388f, -0.049f);

    // Annex window
    setTimeColor(102, 51, 26);
    glVertex2f(0.005f, -0.155f); glVertex2f(0.082f, -0.155f);
    glVertex2f(0.082f, -0.068f); glVertex2f(0.005f, -0.068f);
    if (lightsOn) glColor3ub(255, 222, 112);
    else          setTimeColor(155, 225, 250);
    glVertex2f(0.012f, -0.148f); glVertex2f(0.075f, -0.148f);
    glVertex2f(0.075f, -0.075f); glVertex2f(0.012f, -0.075f);
    glEnd();

    if (lightsOn) {
        drawGlow(-0.356f, -0.088f, 0.11f, 255, 205, 85, 95);
        drawGlow( 0.044f, -0.112f, 0.11f, 255, 205, 85, 95);
    }

    setTimeColor(102, 51, 26);
    glBegin(GL_LINES);
    glVertex2f(-0.356f, -0.128f); glVertex2f(-0.356f, -0.049f);
    glVertex2f(-0.388f, -0.088f); glVertex2f(-0.325f, -0.088f);
    glVertex2f( 0.044f, -0.148f); glVertex2f( 0.044f, -0.075f);
    glVertex2f( 0.012f, -0.112f); glVertex2f( 0.075f, -0.112f);
    glEnd();

    // Decorative bushes with shadows beside house
    drawGroundShadow(-0.45f, -0.262f, 0.065f, 0.016f, shAlpha);
    drawGroundShadow( 0.14f, -0.262f, 0.062f, 0.015f, shAlpha);
    drawCircleShaded(-0.46f, -0.24f, 0.042f, 36, 128, 42);
    drawCircleShaded(-0.42f, -0.23f, 0.036f, 48, 150, 50);
    drawCircleShaded( 0.13f, -0.24f, 0.042f, 36, 128, 42);
    drawCircleShaded( 0.17f, -0.23f, 0.032f, 52, 155, 52);
}

void drawTree(GLfloat x, GLfloat y, GLfloat s, bool withFruits) {
    // Ground cast shadow stretching gently left under tree
    int shAlpha = (dcolor == 2) ? 58 : ((dcolor == 1) ? 98 : 88);
    GLfloat shOff = (dcolor == 1) ? -0.14f * s : -0.08f * s;
    drawGroundShadow(x + shOff, y - 0.008f, 0.19f * s, 0.042f * s, shAlpha);

    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    // Trunk (with shaded side for depth)
    glBegin(GL_QUADS);
    setTimeColor(102, 58, 28);
    glVertex2f(-0.038f, 0.0f); glVertex2f( 0.038f, 0.0f);
    glVertex2f( 0.022f, 0.25f); glVertex2f(-0.022f, 0.25f);
    setTimeColor(76, 42, 20);
    glVertex2f(-0.038f, 0.0f); glVertex2f(-0.008f, 0.0f);
    glVertex2f(-0.006f, 0.25f); glVertex2f(-0.022f, 0.25f);
    setTimeColor(128, 78, 38);
    glVertex2f( 0.006f, 0.0f); glVertex2f( 0.024f, 0.0f);
    glVertex2f( 0.015f, 0.25f); glVertex2f( 0.002f, 0.25f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setTimeColor(90, 50, 24);
    glVertex2f(-0.070f, 0.0f); glVertex2f(-0.026f, 0.0f); glVertex2f(-0.026f, 0.07f);
    setTimeColor(106, 62, 30);
    glVertex2f( 0.026f, 0.0f); glVertex2f( 0.070f, 0.0f); glVertex2f( 0.026f, 0.07f);
    glEnd();

    glBegin(GL_QUADS);
    setTimeColor(102, 58, 28);
    glVertex2f(-0.018f, 0.22f); glVertex2f( 0.000f, 0.22f);
    glVertex2f(-0.075f, 0.34f); glVertex2f(-0.092f, 0.33f);
    glVertex2f( 0.000f, 0.22f); glVertex2f( 0.018f, 0.22f);
    glVertex2f( 0.092f, 0.33f); glVertex2f( 0.075f, 0.34f);
    glEnd();

    GLfloat sway = 0.006f * sin(tick * 1.4f + x * 3.0f);
    // Shaded underside foliage layer
    drawCircleShaded(-0.100f + sway, 0.33f, 0.105f, 18, 86, 28);
    drawCircleShaded( 0.090f + sway, 0.33f, 0.105f, 20, 92, 30);
    drawCircleShaded( 0.000f + sway, 0.31f, 0.118f, 22, 98, 32);
    // Mid & sunlit foliage layers
    drawCircleShaded(-0.072f + sway, 0.41f, 0.105f, 38, 146, 46);
    drawCircleShaded( 0.072f + sway, 0.41f, 0.105f, 44, 156, 48);
    drawCircleShaded( 0.000f + sway, 0.48f, 0.112f, 52, 166, 54);
    drawCircleShaded( 0.032f + sway, 0.50f, 0.078f, 78, 188, 66);
    drawCircleShaded(-0.055f + sway, 0.44f, 0.068f, 66, 174, 58);

    if (withFruits) {
        drawCircleShaded(-0.080f + sway, 0.37f, 0.013f, 228, 48, 48);
        drawCircleShaded( 0.065f + sway, 0.40f, 0.013f, 228, 48, 48);
        drawCircleShaded(-0.012f + sway, 0.49f, 0.013f, 228, 48, 48);
        drawCircleShaded( 0.022f + sway, 0.34f, 0.013f, 228, 48, 48);
    }

    glPopMatrix();
}

void drawBirds() {
    if (dcolor >= 2 || birdx > 1.85f) return;
    GLfloat ox[4] = {0.0f, -0.22f, -0.38f, -0.55f};
    GLfloat oy[4] = {0.72f, 0.64f, 0.78f, 0.69f};
    GLfloat flap = 26.0f * sin(tick * 4.5f);

    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(birdx + ox[i], oy[i] + 0.025f * sin(tick * 1.5f + i), 0.0f);
        glPushMatrix();
        glRotatef(flap, 0.0f, 0.0f, 1.0f);
        setTimeColor(38, 38, 42);
        glBegin(GL_TRIANGLES);
        glVertex2f(0.0f, -0.012f); glVertex2f(0.080f, 0.0f); glVertex2f(0.0f, 0.012f);
        glEnd();
        glPopMatrix();
        glPushMatrix();
        glRotatef(-flap, 0.0f, 0.0f, 1.0f);
        setTimeColor(38, 38, 42);
        glBegin(GL_TRIANGLES);
        glVertex2f(0.0f, -0.012f); glVertex2f(0.0f, 0.012f); glVertex2f(-0.080f, 0.0f);
        glEnd();
        glPopMatrix();
        drawCircleShaded(0.0f, 0.0f, 0.015f, 38, 38, 42);
        glPopMatrix();
    }
}

void drawKite(GLfloat kx, GLfloat ky, GLfloat hx, GLfloat hy,
              GLfloat scale, int r, int g, int b, GLfloat phase) {
    setTimeColor(45, 45, 45);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 20; i++) {
        GLfloat s = i / 20.0f;
        glVertex2f(hx + s * (kx - hx) + 0.04f * scale * sin(PI * s),
                   hy + s * (ky - hy) - 0.02f * scale * sin(PI * s));
    }
    glEnd();

    glPushMatrix();
    glTranslatef(kx, ky, 0.0f);
    glScalef(scale, scale, 1.0f);
    glRotatef(10.0f * sin(tick * 1.4f + phase), 0.0f, 0.0f, 1.0f);

    setTimeColor(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f( 0.00f, -0.08f); glVertex2f( 0.056f, 0.00f);
    glVertex2f( 0.00f,  0.08f); glVertex2f(-0.056f, 0.00f);
    glEnd();
    setTimeColor(clampRGB(r + 45), clampRGB(g + 45), clampRGB(b + 45));
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.056f, 0.00f); glVertex2f(0.056f, 0.00f); glVertex2f(0.00f, 0.08f);
    glEnd();
    setTimeColor(85, 55, 25);
    glBegin(GL_LINES);
    glVertex2f( 0.00f, -0.08f); glVertex2f(0.00f, 0.08f);
    glVertex2f(-0.056f, 0.00f); glVertex2f(0.056f, 0.00f);
    glEnd();
    setTimeColor(r, g, b);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 12; i++) {
        glVertex2f(0.016f * sin(tick * 2.5f + i * 0.7f + phase), -0.08f - i * 0.016f);
    }
    glEnd();
    glPopMatrix();
}

void drawBoat(GLfloat boatX, bool rowing, bool showSeller, bool nightLantern) {
    GLfloat boatBob = 0.010f * sin(tick * 2.1f);
    GLfloat oarAngle = rowing ? 26.0f * sin(tick * 3.0f) : 8.0f;

    glPushMatrix();
    glTranslatef(boatX, boatBob, 0.0f);

    drawEllipseA(0.0f, -0.845f, 0.25f, 0.030f, 8, 25, 55, 110);

    drawHuman(0.115f, -0.80f, 0.88f, -1,
              195, 55, 48, 52, 74, 112,
              218, 168, 122, 32, 24, 20,
              STYLE_BOATMAN, 0.0f, 38.0f + oarAngle * 0.4f, 48.0f + oarAngle * 0.5f,
              false, true, true);

    if (showSeller) {
        drawHuman(-0.055f, -0.80f, 0.88f, -1,
                  20, 152, 102, 112, 78, 46,
                  224, 174, 128, 30, 22, 18,
                  STYLE_SELLER, 0.0f, 22.0f, 42.0f,
                  true, true, true);
        drawNutBasket(-0.125f, -0.73f, 0.85f);
    }

    glBegin(GL_POLYGON);
    setTimeColor(138, 86, 40);
    glVertex2f(-0.24f, -0.73f); glVertex2f(-0.18f, -0.82f);
    glVertex2f(-0.10f, -0.845f); glVertex2f( 0.12f, -0.845f);
    glVertex2f( 0.20f, -0.82f); glVertex2f( 0.26f, -0.72f);
    glVertex2f( 0.18f, -0.76f); glVertex2f(-0.16f, -0.76f);
    glEnd();

    setTimeColor(174, 116, 62);
    glBegin(GL_QUADS);
    glVertex2f(-0.20f, -0.77f); glVertex2f( 0.21f, -0.765f);
    glVertex2f( 0.19f, -0.785f); glVertex2f(-0.19f, -0.79f);
    glEnd();

    glPushMatrix();
    glTranslatef(0.06f, -0.73f, 0.0f);
    glRotatef(oarAngle, 0.0f, 0.0f, 1.0f);
    drawLimb(0.0f, 0.075f, 0.0f, -0.175f, 0.008f, 92, 54, 24, true);
    setTimeColor(122, 74, 34);
    glBegin(GL_QUADS);
    glVertex2f(-0.022f, -0.165f); glVertex2f( 0.022f, -0.165f);
    glVertex2f( 0.016f, -0.225f); glVertex2f(-0.016f, -0.225f);
    glEnd();
    glPopMatrix();

    if (nightLantern) {
        setTimeColor(100, 66, 32);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(-0.21f, -0.74f); glVertex2f(-0.21f, -0.64f);
        glEnd();
        glLineWidth(1.0f);
        drawGlow(-0.21f, -0.635f, 0.10f, 255, 195, 70, 165);
        drawCircle(-0.21f, -0.635f, 0.017f, 255, 225, 115);
    }

    glPopMatrix();
}

// ============================================================================
// Scenes 1 & 3: Village Riverbank, Nut Seller & Children (NO Farmers Here!)
// ============================================================================
void drawVillageNutScene() {
    bool isScene1 = (storyTime < T_SCENE1_END);
    bool isScene3 = (storyTime >= T_SCENE2_END);

    drawSky();
    drawSunAndMoon();
    drawClouds();
    drawMountains();
    drawBirds();
    drawLandAndPath();

    // Trees with shadows
    drawTree(-1.18f, -0.20f, 0.72f, false);
    drawTree( 0.42f, -0.25f, 1.02f, true);
    drawTree( 1.08f, -0.22f, 0.78f, false);

    // House with opening/closing door when children return home in Scene 3
    GLfloat doorOpen = 0.0f;
    bool houseLightsOn = false;
    if (isScene3) {
        if (storyTime >= 42.6f && storyTime < 43.6f) {
            doorOpen = phaseT(storyTime, 42.6f, 43.6f);
        } else if (storyTime >= 43.6f && storyTime < 46.2f) {
            doorOpen = 1.0f;
        } else if (storyTime >= 46.2f && storyTime < 47.2f) {
            doorOpen = 1.0f - phaseT(storyTime, 46.2f, 47.2f);
        }
        houseLightsOn = (storyTime >= 45.8f);
    }
    drawHouse(houseLightsOn, doorOpen);

    drawRiverAndRipples();

    // ---- Boat & Nut Seller Timeline ----
    GLfloat boatX = 0.16f;
    bool rowing = false;
    bool sellerOnBoat = false;
    bool sellerVisible = true;
    GLfloat sellerX = -0.43f;
    GLfloat sellerY = -0.60f;
    int sellerFacing = -1;
    GLfloat sellerWalkPhase = 0.0f;
    GLfloat sellerFrontArm = 36.0f;
    GLfloat sellerBackArm  = 24.0f;
    bool sellerHappy = false;

    // Hand-to-hand transfer state (ZERO flying ice cream or nuts!)
    bool sellerHoldingIceCream = false;
    bool sellerHoldingNut = false;
    bool child1HasNut = false;
    bool child2HasIceCream = false;

    if (isScene1) {
        if (storyTime < 5.5f) {
            GLfloat arrT = phaseT(storyTime, 0.0f, 5.5f);
            boatX = lerpF(1.38f, 0.16f, arrT);
            rowing = (arrT < 1.0f);
            sellerOnBoat = true;
            sellerVisible = false;
        } else if (storyTime < 7.1f) {
            boatX = 0.16f;
            GLfloat stepOff = phaseT(storyTime, 5.5f, 7.1f);
            sellerX = lerpF(0.10f, 0.16f, stepOff);
            sellerY = lerpF(-0.74f, -0.60f, stepOff);
            sellerFacing = 1;
            sellerWalkPhase = tick * 6.5f;
        } else if (storyTime < 10.6f) {
            boatX = 0.16f;
            GLfloat walkLeft = phaseT(storyTime, 7.1f, 10.6f);
            sellerX = lerpF(0.16f, -0.43f, walkLeft);
            sellerY = -0.60f;
            sellerFacing = -1;
            sellerWalkPhase = (walkLeft < 1.0f) ? tick * 7.2f : 0.0f;
            sellerFrontArm = 44.0f;
            sellerBackArm  = 26.0f;
        } else {
            // Proper hand-to-hand selling sequence (10.6s -> 18.5s)
            boatX = 0.16f;
            sellerX = -0.43f;
            sellerY = -0.60f;
            sellerFacing = -1;
            sellerHappy = true;

            if (storyTime < 12.2f) {
                // Reach into basket & extend pink ice-cream cone to blue child's hand
                GLfloat r = phaseT(storyTime, 10.8f, 12.0f);
                sellerFrontArm = lerpF(30.0f, 66.0f, r);
                sellerHoldingIceCream = (storyTime >= 11.1f);
            } else if (storyTime < 13.6f) {
                // Blue child now holds ice-cream cone; seller brings hand back to basket
                child2HasIceCream = true;
                GLfloat r = phaseT(storyTime, 12.2f, 13.0f);
                sellerFrontArm = lerpF(66.0f, 30.0f, r);
            } else if (storyTime < 14.9f) {
                // Reach out & hand golden nut packet right into red child's hand
                child2HasIceCream = true;
                GLfloat r = phaseT(storyTime, 13.6f, 14.6f);
                sellerFrontArm = lerpF(30.0f, 66.0f, r);
                sellerHoldingNut = (storyTime >= 13.9f);
            } else {
                // Both children hold their own treats happily!
                child2HasIceCream = true;
                child1HasNut = true;
                GLfloat r = phaseT(storyTime, 14.9f, 15.8f);
                sellerFrontArm = lerpF(66.0f, 28.0f, r);
            }
            sellerBackArm = -16.0f;
        }
    } else {
        // Scene 3: Evening selling wraps up -> seller returns by boat -> rows away right
        if (storyTime < 41.2f) {
            boatX = 0.16f;
            sellerX = -0.43f;
            sellerY = -0.60f;
            sellerFacing = -1;
            sellerHappy = true;
            sellerFrontArm = 46.0f + 12.0f * sin(tick * 3.2f); // Friendly wave goodbye
            sellerBackArm  = -16.0f;
            child1HasNut = true;
            child2HasIceCream = true;
        } else if (storyTime < 45.8f) {
            boatX = 0.16f;
            GLfloat walkBack = phaseT(storyTime, 41.2f, 45.8f);
            sellerX = lerpF(-0.43f, 0.16f, walkBack);
            sellerY = -0.60f;
            sellerFacing = 1; // Walking RIGHT toward the boat!
            sellerWalkPhase = tick * 7.2f;
            sellerFrontArm = 42.0f;
            sellerBackArm  = 24.0f;
        } else if (storyTime < 47.6f) {
            boatX = 0.16f;
            GLfloat board = phaseT(storyTime, 45.8f, 47.6f);
            sellerX = lerpF(0.16f, 0.10f, board);
            sellerY = lerpF(-0.60f, -0.74f, board);
            sellerFacing = -1;
            sellerWalkPhase = tick * 6.0f;
        } else {
            GLfloat retT = phaseT(storyTime, 47.6f, 55.6f);
            boatX = lerpF(0.16f, 1.55f, retT);
            rowing = (retT < 1.0f);
            sellerOnBoat = true;
            sellerVisible = false;
        }
    }

    drawBoat(boatX, rowing, sellerOnBoat, dcolor >= 1);

    // ---- Draw Children & Calculate Exact Positions for Hand-to-Hand Exchange ----
    // Child 1 = Red shirt, Child 2 = Blue shirt
    GLfloat cX[2] = {-0.84f, -0.63f};
    GLfloat cY[2] = {-0.60f, -0.60f};
    GLfloat cScale[2] = {0.80f, 0.78f};
    int cFacing[2] = {1, 1};
    GLfloat cWalk[2] = {0.0f, 0.0f};
    GLfloat cBackArm[2] = {-18.0f, -18.0f};
    GLfloat cFrontArm[2] = {136.0f, 136.0f};
    bool cHappy[2] = {false, false};
    bool cInside[2] = {false, false};
    bool cShowKite[2] = {true, true};
    GLfloat cReelT[2] = {0.0f, 0.0f};

    if (isScene1 && storyTime >= 10.6f) {
        if (storyTime < 12.2f) {
            // Child 2 reaches forward to receive ice cream; Child 1 watches happily
            GLfloat r = phaseT(storyTime, 10.8f, 12.0f);
            cFrontArm[1] = lerpF(136.0f, 84.0f, r);
            cFrontArm[0] = 128.0f;
            cHappy[1] = true;
        } else if (storyTime < 13.5f) {
            // Swap positions smoothly so Child 1 steps right up to seller!
            GLfloat s = phaseT(storyTime, 12.5f, 13.5f);
            cX[1] = lerpF(-0.63f, -0.84f, s);
            cFacing[1] = (s > 0.05f && s < 0.95f) ? -1 : 1;
            cWalk[1] = (s > 0.05f && s < 0.95f) ? tick * 7.2f : 0.0f;
            cFrontArm[1] = 52.0f; // Holds ice cream close while moving back!
            cHappy[1] = true;

            cX[0] = lerpF(-0.84f, -0.63f, s);
            cFacing[0] = 1;
            cWalk[0] = (s > 0.05f && s < 0.95f) ? tick * 7.2f : 0.0f;
            cFrontArm[0] = lerpF(128.0f, 84.0f, s);
            cHappy[0] = true;
        } else if (storyTime < 14.9f) {
            // Child 1 stands at -0.63 reaching forward for nut packet!
            cX[0] = -0.63f;
            cX[1] = -0.84f;
            cFrontArm[0] = 84.0f;
            cFrontArm[1] = 54.0f;
            cHappy[0] = true;
            cHappy[1] = true;
        } else {
            // Both stand happily enjoying their own treats in hand!
            cX[0] = -0.63f;
            cX[1] = -0.84f;
            cFrontArm[0] = 54.0f + 8.0f * sin(tick * 4.0f);
            cFrontArm[1] = 54.0f + 8.0f * cos(tick * 4.0f);
            cY[0] += 0.014f * fabs(sin(tick * 5.0f));
            cY[1] += 0.014f * fabs(sin(tick * 5.0f + 1.2f));
            cHappy[0] = true;
            cHappy[1] = true;
        }
    } else if (isScene3) {
        if (storyTime < 41.2f) {
            cX[0] = -0.63f;
            cX[1] = -0.84f;
            cFrontArm[0] = 54.0f;
            cFrontArm[1] = 54.0f;
            cHappy[0] = true;
            cHappy[1] = true;
            cReelT[0] = phaseT(storyTime, 39.8f, 41.2f);
            cReelT[1] = phaseT(storyTime, 39.8f, 41.2f);
        } else {
            cShowKite[0] = false;
            cShowKite[1] = false;
            // Children walk home along winding village path -> straight through open door!
            GLfloat startHome[2] = {41.2f, 41.9f};
            GLfloat durHome = 4.2f;
            for (int k = 0; k < 2; k++) {
                GLfloat u = linearT(storyTime, startHome[k], startHome[k] + durHome);
                if (u >= 1.0f) {
                    cInside[k] = true;
                } else {
                    GLfloat su = smoothStep(u);
                    GLfloat sx = (k == 0) ? -0.63f : -0.84f;
                    cX[k] = lerpF(sx, -0.235f, su) + 0.085f * sin(su * PI);
                    cY[k] = lerpF(-0.60f, -0.225f, su);
                    cScale[k] = lerpF((k == 0) ? 0.80f : 0.78f, 0.56f, su);
                    cFacing[k] = 1;
                    cWalk[k] = tick * 8.0f + k * 1.5f;
                    cFrontArm[k] = 24.0f * sin(cWalk[k]);
                    cBackArm[k]  = -24.0f * sin(cWalk[k]);
                }
            }
        }
    }

    int cShirtR[2] = {230, 42}, cShirtG[2] = {54, 98}, cShirtB[2] = {54, 215};
    int cPantR[2]  = {38, 48},  cPantG[2]  = {52, 48}, cPantB[2]  = {122, 92};
    int kR[2] = {255, 210}, kG[2] = {138, 52}, kB[2] = {22, 220};
    // Swap kite base X along with kids so strings never cross during handover!
    GLfloat kBaseX[2] = {-0.96f, -0.52f};
    if (isScene1 && storyTime >= 12.5f) {
        GLfloat s = phaseT(storyTime, 12.5f, 13.5f);
        kBaseX[0] = lerpF(-0.96f, -0.52f, s);
        kBaseX[1] = lerpF(-0.52f, -0.96f, s);
    } else if (isScene3) {
        kBaseX[0] = -0.52f;
        kBaseX[1] = -0.96f;
    }
    GLfloat kBaseY[2] = { 0.56f,  0.46f};

    GLfloat childHandX[2] = {0.0f, 0.0f};
    GLfloat childHandY[2] = {0.0f, 0.0f};

    // Draw children (so items sit cleanly in their hands!)
    for (int k = 0; k < 2; k++) {
        if (cInside[k]) continue;
        drawHuman(cX[k], cY[k], cScale[k], cFacing[k],
                  cShirtR[k], cShirtG[k], cShirtB[k],
                  cPantR[k], cPantG[k], cPantB[k],
                  236, 188, 144, 34, 24, 20,
                  STYLE_CHILD, cWalk[k], cBackArm[k], cFrontArm[k],
                  cHappy[k], false, true, &childHandX[k], &childHandY[k]);

        // Kites tied to wrist while playing (move cleanly to resting hand once holding treat)
        if (cShowKite[k]) {
            bool holdingTreat = ((k == 0 && child1HasNut) || (k == 1 && child2HasIceCream));
            GLfloat kiteHx = holdingTreat ? (cX[k] - cFacing[k] * 0.028f * cScale[k]) : childHandX[k];
            GLfloat kiteHy = holdingTreat ? (cY[k] + 0.095f * cScale[k]) : childHandY[k];
            GLfloat fullKx = kBaseX[k] + 0.05f * sin(tick * 1.2f + k * 1.8f);
            GLfloat fullKy = kBaseY[k] + 0.025f * cos(tick * 1.5f + k);
            GLfloat kx = lerpF(fullKx, kiteHx, cReelT[k]);
            GLfloat ky = lerpF(fullKy, kiteHy, cReelT[k]);
            GLfloat ks = lerpF(0.95f, 0.25f, cReelT[k]);
            if (ks > 0.28f) {
                drawKite(kx, ky, kiteHx, kiteHy, ks, kR[k], kG[k], kB[k], k * 1.6f);
            }
        }
    }

    // Draw Nut Seller & Basket (hand-to-hand glued item!)
    if (sellerVisible) {
        GLfloat shx = 0.0f, shy = 0.0f;
        drawHuman(sellerX, sellerY, 1.05f, sellerFacing,
                  20, 152, 102, 112, 78, 46,
                  224, 174, 128, 30, 22, 18,
                  STYLE_SELLER, sellerWalkPhase, sellerBackArm, sellerFrontArm,
                  sellerHappy, false, true, &shx, &shy);
        // Basket carried cleanly in front-waist position
        drawNutBasket(sellerX + sellerFacing * 0.052f, sellerY + 0.105f, 0.80f);

        // Ice-cream cone or nut packet GLUED directly to seller's hand until transfer!
        if (sellerHoldingIceCream) {
            drawIceCreamCone(shx, shy + 0.015f, 0.95f);
        }
        if (sellerHoldingNut) {
            drawNutPacket(shx, shy + 0.015f, 0.95f);
        }
    }

    // Treats GLUED directly to each child's OWN hand after handover!
    if (child1HasNut && !cInside[0]) {
        drawNutPacket(childHandX[0], childHandY[0] + 0.014f, 0.90f);
    }
    if (child2HasIceCream && !cInside[1]) {
        drawIceCreamCone(childHandX[1], childHandY[1] + 0.014f, 0.90f);
    }
}

// ============================================================================
// Scene 2: Fully Separate Dedicated Farming Scene (Proper Directions & Growth!)
// ============================================================================
void drawFarmingScene() {
    GLfloat t = storyTime - T_SCENE1_END; // 0.0 -> 20.0 seconds

    // Bright sunny farming sky (clean sun, no outer halo!)
    glBegin(GL_QUADS);
    glColor3ub(175, 226, 252);
    glVertex2f(-worldHalfW - 0.1f, -0.10f);
    glVertex2f( worldHalfW + 0.1f, -0.10f);
    glColor3ub(78, 175, 240);
    glVertex2f( worldHalfW + 0.1f,  1.1f);
    glVertex2f(-worldHalfW - 0.1f,  1.1f);
    glEnd();

    // Clean sun disc
    drawCircle(1.02f, 0.74f, 0.088f, 255, 224, 42);
    drawClouds();
    drawBirds();

    // Gentle green distant hills
    drawCircleShaded(-1.15f, -0.18f, 0.42f, 94, 168, 86);
    drawCircleShaded(-0.35f, -0.22f, 0.48f, 82, 156, 78);
    drawCircleShaded( 0.55f, -0.20f, 0.46f, 90, 164, 84);
    drawCircleShaded( 1.32f, -0.18f, 0.40f, 78, 148, 72);

    // Wide open lush farmland ground
    glBegin(GL_QUADS);
    glColor3ub(78, 178, 66);
    glVertex2f(-worldHalfW - 0.1f, -0.10f);
    glVertex2f( worldHalfW + 0.1f, -0.10f);
    glColor3ub(56, 148, 48);
    glVertex2f( worldHalfW + 0.1f, -1.05f);
    glVertex2f(-worldHalfW - 0.1f, -1.05f);
    glEnd();

    // Small rustic thatched farm storage hut & haystack on far right (with ground shadow!)
    drawGroundShadow(1.16f, -0.18f, 0.24f, 0.036f, 88);
    setTimeColor(166, 128, 82);
    glBegin(GL_QUADS);
    glVertex2f(1.04f, -0.17f); glVertex2f(1.30f, -0.17f);
    glVertex2f(1.30f, -0.02f); glVertex2f(1.04f, -0.02f);
    glEnd();
    setTimeColor(102, 68, 36);
    glBegin(GL_QUADS);
    glVertex2f(1.14f, -0.17f); glVertex2f(1.20f, -0.17f);
    glVertex2f(1.20f, -0.08f); glVertex2f(1.14f, -0.08f);
    glEnd();
    setTimeColor(214, 172, 72);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.98f, -0.02f); glVertex2f(1.36f, -0.02f); glVertex2f(1.17f, 0.15f);
    glEnd();
    // Golden haystack with shadow
    drawGroundShadow(0.84f, -0.17f, 0.12f, 0.025f, 85);
    drawEllipseShaded(0.85f, -0.12f, 0.10f, 0.075f, 224, 186, 62);
    drawEllipseShaded(0.85f, -0.08f, 0.07f, 0.055f, 238, 204, 78);

    // Framing farm trees with crisp ground shadows
    drawTree(-1.32f, -0.16f, 0.78f, false);
    drawTree(-0.82f, -0.15f, 0.56f, false);
    drawTree( 0.62f, -0.15f, 0.60f, true);

    // Wooden bamboo fence across the back of the paddy field
    setTimeColor(148, 108, 56);
    glLineWidth(2.4f);
    glBegin(GL_LINES);
    glVertex2f(-1.36f, -0.18f); glVertex2f(1.36f, -0.18f);
    glVertex2f(-1.36f, -0.22f); glVertex2f(1.36f, -0.22f);
    for (int i = 0; i <= 18; i++) {
        GLfloat fx = -1.36f + i * 0.151f;
        glVertex2f(fx, -0.26f); glVertex2f(fx, -0.14f);
    }
    glEnd();
    glLineWidth(1.0f);

    // Wide terraced paddy field
    glBegin(GL_QUADS);
    setTimeColor(116, 86, 46);
    glVertex2f(-1.36f, -0.74f); glVertex2f(1.36f, -0.74f);
    glVertex2f( 1.36f, -0.25f); glVertex2f(-1.36f, -0.25f);
    setTimeColor(102, 72, 36);
    glVertex2f(-1.32f, -0.71f); glVertex2f(1.32f, -0.71f);
    glVertex2f( 1.32f, -0.28f); glVertex2f(-1.32f, -0.28f);
    glEnd();

    // Tilled soil ridges
    setTimeColor(78, 54, 24);
    glLineWidth(1.6f);
    glBegin(GL_LINES);
    for (int row = 0; row < 5; row++) {
        GLfloat ry = -0.66f + row * 0.088f;
        glVertex2f(-1.30f, ry); glVertex2f(1.30f, ry);
    }
    glEnd();
    glLineWidth(1.0f);

    // Small irrigation water strip at bottom edge of field
    glBegin(GL_QUADS);
    glColor3ub(38, 134, 212);
    glVertex2f(-worldHalfW - 0.1f, -0.90f); glVertex2f(worldHalfW + 0.1f, -0.90f);
    glColor3ub(24, 96, 178);
    glVertex2f( worldHalfW + 0.1f, -1.05f); glVertex2f(-worldHalfW - 0.1f, -1.05f);
    glEnd();
    setTimeColorA(225, 244, 255, 135);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 60; i++) {
        GLfloat x = -worldHalfW + i * (2.0f * worldHalfW / 60.0f);
        glVertex2f(x, -0.955f + 0.008f * sin(10.0f * x + tick * 2.3f));
    }
    glEnd();

    // Dirt village path along front of field where farmers enter & leave
    setTimeColor(168, 136, 92);
    glBegin(GL_QUADS);
    glVertex2f(-worldHalfW - 0.1f, -0.74f); glVertex2f(worldHalfW + 0.1f, -0.74f);
    glVertex2f( worldHalfW + 0.1f, -0.90f); glVertex2f(-worldHalfW - 0.1f, -0.90f);
    glEnd();
    setTimeColor(206, 176, 126);
    glBegin(GL_QUADS);
    glVertex2f(-worldHalfW - 0.1f, -0.755f); glVertex2f(worldHalfW + 0.1f, -0.755f);
    glVertex2f( worldHalfW + 0.1f, -0.885f); glVertex2f(-worldHalfW - 0.1f, -0.885f);
    glEnd();

    // ---- Crop Growth Timeline inside Scene 2 ----
    // 0s..4s: bare tilled ridges
    // 4s..14s: lush crops sprout & grow smoothly from left to right!
    // 14s..20s: golden harvested stalks after farmers carry bundles out
    GLfloat globalGrowth = phaseT(t, 4.5f, 13.8f);
    bool harvested = (t >= 15.2f);
    int gR = lerpInt(52, 226, clampF((globalGrowth - 0.50f) * 2.0f, 0.0f, 1.0f));
    int gG = lerpInt(152, 196, clampF((globalGrowth - 0.50f) * 2.0f, 0.0f, 1.0f));
    int gB = lerpInt(42, 58, clampF((globalGrowth - 0.50f) * 2.0f, 0.0f, 1.0f));

    for (int row = 0; row < 5; row++) {
        GLfloat baseY = -0.66f + row * 0.088f;
        for (int i = 0; i < 24; i++) {
            GLfloat cx = -1.24f + i * 0.108f;
            GLfloat sway = 0.010f * sin(tick * 2.5f + i * 0.45f + row);
            // Slightly staggered growth wave across the field
            GLfloat rowG = clampF((globalGrowth * 1.35f) - (i / 24.0f) * 0.35f, 0.0f, 1.0f);

            glLineWidth(1.8f);
            glBegin(GL_LINES);
            if (harvested) {
                setTimeColor(156, 132, 62);
                glVertex2f(cx, baseY); glVertex2f(cx - 0.006f, baseY + 0.020f);
                glVertex2f(cx, baseY); glVertex2f(cx + 0.006f, baseY + 0.022f);
            } else if (rowG > 0.05f) {
                GLfloat h = 0.014f + 0.058f * rowG;
                setTimeColor(46, 142, 38);
                glVertex2f(cx, baseY); glVertex2f(cx - 0.011f + sway, baseY + h);
                glVertex2f(cx, baseY); glVertex2f(cx + 0.011f + sway, baseY + h);
                if (rowG > 0.35f) {
                    setTimeColor(gR, gG, gB);
                    glVertex2f(cx - 0.011f + sway, baseY + h);
                    glVertex2f(cx - 0.018f + sway, baseY + h + 0.015f * rowG);
                    glVertex2f(cx + 0.011f + sway, baseY + h);
                    glVertex2f(cx + 0.018f + sway, baseY + h + 0.015f * rowG);
                }
            }
            glEnd();
            glLineWidth(1.0f);
        }
    }

    // ---- Two Farmers with 100% CORRECT Walking Directions! ----
    // 0.0s..4.4s  : Walk IN from left path  (facing = +1 RIGHT!)
    // 4.4s..13.8s : Till & Sow slowly RIGHT (facing = +1 RIGHT!)
    // 13.8s..15.0s: Stand proud & pick up golden harvested bundles
    // 15.0s..19.8s: Walk OUT to left path   (facing = -1 LEFT!)
    GLfloat f1x, f2x;
    GLfloat f1y = -0.58f, f2y = -0.68f;
    int f1Facing = 1, f2Facing = 1;
    GLfloat f1Walk = 0.0f, f2Walk = 0.0f;
    bool working = false;
    bool carryingBundles = false;
    GLfloat hoeSwing = 0.0f;
    GLfloat f1FrontArm = 44.0f, f1BackArm = -16.0f;
    GLfloat f2FrontArm = 46.0f, f2BackArm = -18.0f;

    if (t < 4.4f) {
        GLfloat u = phaseT(t, 0.0f, 4.4f);
        f1x = lerpF(-1.68f, -0.78f, u);
        f2x = lerpF(-1.95f, -0.22f, u);
        f1Facing = 1; f2Facing = 1; // Walking RIGHT -> facing RIGHT!
        f1Walk = tick * 7.2f;
        f2Walk = tick * 7.2f + 1.4f;
    } else if (t < 13.8f) {
        GLfloat u = linearT(t, 4.4f, 13.8f);
        f1x = lerpF(-0.78f, -0.22f, u);
        f2x = lerpF(-0.22f,  0.48f, u);
        f1Facing = 1; f2Facing = 1; // Moving RIGHT -> facing RIGHT!
        working = true;
        f1Walk = tick * 2.2f;
        f2Walk = tick * 2.2f + 1.1f;
        hoeSwing = sin(tick * 5.2f);
        f1FrontArm = 54.0f + 36.0f * hoeSwing;
        f1BackArm  = 34.0f + 22.0f * hoeSwing;
        f2FrontArm = 62.0f + 32.0f * sin(tick * 4.5f);
        f2BackArm  = 24.0f;
    } else if (t < 15.0f) {
        f1x = -0.22f;
        f2x =  0.48f;
        f1Facing = -1; f2Facing = -1; // Turning left toward home
        carryingBundles = true;
        f1FrontArm = 52.0f; f1BackArm = 18.0f;
        f2FrontArm = 52.0f; f2BackArm = 18.0f;
    } else {
        GLfloat u = phaseT(t, 15.0f, 19.6f);
        f1x = lerpF(-0.22f, -1.78f, u);
        f2x = lerpF( 0.48f, -1.68f, u);
        f1Facing = -1; f2Facing = -1; // Walking LEFT -> facing LEFT!
        carryingBundles = true;
        f1Walk = tick * 7.2f;
        f2Walk = tick * 7.2f + 1.2f;
        f1FrontArm = 50.0f; f1BackArm = -16.0f * sin(f1Walk);
        f2FrontArm = 50.0f; f2BackArm = -16.0f * sin(f2Walk);
    }

    // Farmer 1 (Orange shirt + hoe / crop bundle)
    if (f1x > -1.68f) {
        GLfloat h1x = 0.0f, h1y = 0.0f;
        drawHuman(f1x, f1y, 1.15f, f1Facing,
                  228, 148, 52, 48, 72, 118,
                  222, 170, 124, 30, 22, 18,
                  STYLE_FARMER, f1Walk, f1BackArm, f1FrontArm,
                  !working, false, true, &h1x, &h1y);

        if (!carryingBundles) {
            // Wooden hoe firmly gripped right at Farmer 1's hand (h1x, h1y)
            glPushMatrix();
            glTranslatef(h1x, h1y, 0.0f);
            glRotatef(working ? (-16.0f + 34.0f * hoeSwing) : -32.0f, 0.0f, 0.0f, 1.0f);
            drawLimb(-0.03f, 0.05f, 0.14f, -0.17f, 0.008f, 110, 66, 30, true);
            setTimeColor(142, 146, 155);
            glBegin(GL_QUADS);
            glVertex2f(0.112f, -0.195f); glVertex2f(0.162f, -0.160f);
            glVertex2f(0.174f, -0.178f); glVertex2f(0.124f, -0.214f);
            glEnd();
            glPopMatrix();

            // Soil puff particles on hoe strike
            if (working && hoeSwing < -0.55f) {
                for (int p = 0; p < 5; p++) {
                    GLfloat px = f1x + 0.18f + 0.035f * sin(tick * 8.0f + p * 1.6f);
                    GLfloat py = f1y + 0.020f + 0.016f * p;
                    drawCircleA(px, py, 0.013f, 128, 94, 54, 175);
                }
            }
        } else {
            // Golden harvested crop bundle carried neatly on shoulder
            drawCutCropBundle(f1x + f1Facing * 0.02f, f1y + 0.24f, 1.15f);
        }
    }

    // Farmer 2 (Blue shirt + seed basket / crop bundle)
    if (f2x > -1.68f) {
        GLfloat h2x = 0.0f, h2y = 0.0f;
        drawHuman(f2x, f2y, 1.12f, f2Facing,
                  55, 138, 188, 66, 58, 46,
                  218, 166, 120, 32, 24, 20,
                  STYLE_FARMER, f2Walk, f2BackArm, f2FrontArm,
                  true, false, true, &h2x, &h2y);

        if (!carryingBundles) {
            // Golden seed basket carried smoothly in front of Farmer 2
            drawSeedBasket(f2x + f2Facing * 0.095f, f2y + 0.13f, 0.96f);

            // Golden seeds tossed smoothly forward-down onto tilled soil!
            if (working) {
                for (int s = 0; s < 6; s++) {
                    GLfloat st = fmod(tick * 1.4f + s * 0.16f, 1.0f);
                    GLfloat sx = f2x + 0.11f + st * 0.17f;
                    GLfloat sy = f2y + 0.18f - st * st * 0.17f;
                    drawCircleShaded(sx, sy, 0.0065f, 236, 200, 68);
                }
            }
        } else {
            drawCutCropBundle(f2x + f2Facing * 0.02f, f2y + 0.23f, 1.12f);
        }
    }
}

// ============================================================================
// Scene 4: Night Village Fair (Mela) — Clean Moon, Shadows, 4 Shops, Ferris Wheel
// ============================================================================
void drawFairyLightString(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2,
                          GLfloat sag, int bulbs, GLfloat phase) {
    glColor3ub(38, 34, 48);
    glLineWidth(1.4f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 24; i++) {
        GLfloat u = i / 24.0f;
        GLfloat px = lerpF(x1, x2, u);
        GLfloat py = lerpF(y1, y2, u) - sag * sin(u * PI);
        glVertex2f(px, py);
    }
    glEnd();
    glLineWidth(1.0f);

    int br[5] = {255, 255, 110, 120, 255};
    int bg[5] = {215, 95,  220, 235, 155};
    int bb[5] = {75,  135, 255, 145, 70};

    for (int i = 1; i < bulbs; i++) {
        GLfloat u = (GLfloat)i / (GLfloat)bulbs;
        GLfloat px = lerpF(x1, x2, u);
        GLfloat py = lerpF(y1, y2, u) - sag * sin(u * PI);
        int ci = i % 5;
        int alpha = (int)(110 + 90 * fabs(sin(tick * 3.0f + i * 0.9f + phase)));
        drawGlow(px, py - 0.006f, 0.042f, br[ci], bg[ci], bb[ci], alpha);
        drawCircle(px, py - 0.006f, 0.011f, br[ci], bg[ci], bb[ci]);
    }
}

void drawFairSkyAndGround() {
    glBegin(GL_QUADS);
    glColor3ub(18, 20, 56);
    glVertex2f(-worldHalfW - 0.1f, -0.18f); glVertex2f(worldHalfW + 0.1f, -0.18f);
    glColor3ub(5, 6, 20);
    glVertex2f( worldHalfW + 0.1f,  1.1f);  glVertex2f(-worldHalfW - 0.1f,  1.1f);
    glEnd();

    GLfloat sx[26] = {-1.40f, -1.22f, -1.04f, -0.86f, -0.68f, -0.50f, -0.32f, -0.14f,
                       0.04f,  0.22f,  0.40f,  0.58f,  0.76f,  0.94f,  1.12f,  1.30f,
                      -1.32f, -0.95f, -0.56f, -0.22f,  0.12f,  0.52f,  0.88f,  1.20f,
                      -0.75f,  0.30f};
    GLfloat sy[26] = { 0.86f,  0.62f,  0.90f,  0.70f,  0.84f,  0.56f,  0.92f,  0.76f,
                       0.88f,  0.60f,  0.90f,  0.72f,  0.85f,  0.64f,  0.91f,  0.74f,
                       0.48f,  0.52f,  0.44f,  0.58f,  0.48f,  0.46f,  0.50f,  0.42f,
                       0.40f,  0.68f};
    for (int i = 0; i < 26; i++) {
        GLfloat tw = 0.45f + 0.55f * fabs(sin(tick * 2.4f + i * 0.8f));
        drawCircleA(sx[i], sy[i], 0.0085f + 0.003f * (i % 2), 255, 250, 225, (int)(245 * tw));
    }

    // Clean moon disc ONLY (no outer shades/halos!)
    drawCircle(-1.12f, 0.76f, 0.095f, 250, 248, 228);
    drawCircle(-1.148f, 0.785f, 0.017f, 218, 220, 204);
    drawCircle(-1.092f, 0.740f, 0.014f, 218, 220, 204);

    // Distant dark village trees
    for (int i = 0; i < 16; i++) {
        GLfloat tx = -1.55f + i * 0.21f;
        GLfloat tr = 0.14f + 0.04f * (i % 3);
        drawCircle(tx, -0.15f, tr, 14, 34, 24);
    }

    glBegin(GL_QUADS);
    glColor3ub(22, 58, 28);
    glVertex2f(-worldHalfW - 0.1f, -0.18f); glVertex2f(worldHalfW + 0.1f, -0.18f);
    glColor3ub(14, 40, 20);
    glVertex2f( worldHalfW + 0.1f, -1.05f); glVertex2f(-worldHalfW - 0.1f, -1.05f);
    glEnd();

    glBegin(GL_QUADS);
    glColor3ub(82, 62, 42);
    glVertex2f(-worldHalfW - 0.1f, -0.44f); glVertex2f(worldHalfW + 0.1f, -0.44f);
    glColor3ub(62, 46, 32);
    glVertex2f( worldHalfW + 0.1f, -1.05f); glVertex2f(-worldHalfW - 0.1f, -1.05f);
    glEnd();

    // Subtle soft ground shadows & warm light pools under shops
    drawGroundShadow(-1.20f, -0.47f, 0.26f, 0.036f, 80);
    drawGroundShadow(-0.68f, -0.47f, 0.26f, 0.036f, 80);
    drawGroundShadow(-0.16f, -0.47f, 0.26f, 0.036f, 80);
    drawGroundShadow( 0.36f, -0.47f, 0.26f, 0.036f, 80);
    drawEllipseA(-1.20f, -0.49f, 0.25f, 0.060f, 255, 195, 95, 42);
    drawEllipseA(-0.68f, -0.49f, 0.25f, 0.060f, 255, 205, 105, 42);
    drawEllipseA(-0.16f, -0.49f, 0.25f, 0.060f, 255, 185, 130, 42);
    drawEllipseA( 0.36f, -0.49f, 0.25f, 0.060f, 255, 195, 100, 42);
}

void drawFerrisWheel(GLfloat cx, GLfloat cy, GLfloat radius, GLfloat angleDeg) {
    drawGroundShadow(cx, -0.48f, 0.42f, 0.045f, 85);
    glColor3ub(78, 52, 32);
    glBegin(GL_QUADS);
    glVertex2f(cx - 0.36f, -0.50f); glVertex2f(cx + 0.36f, -0.50f);
    glVertex2f(cx + 0.33f, -0.42f); glVertex2f(cx - 0.33f, -0.42f);
    glEnd();

    drawLimb(cx, cy, cx - 0.25f, -0.45f, 0.018f, 118, 86, 56, false);
    drawLimb(cx, cy, cx + 0.25f, -0.45f, 0.018f, 118, 86, 56, false);
    drawLimb(cx - 0.14f, -0.14f, cx + 0.14f, -0.14f, 0.011f, 98, 70, 44, false);

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glRotatef(angleDeg, 0.0f, 0.0f, 1.0f);

    drawCircleOutline(0.0f, 0.0f, radius, 4.0f, 224, 172, 68);
    drawCircleOutline(0.0f, 0.0f, radius * 0.72f, 2.5f, 200, 128, 52);

    int seats = 8;
    for (int i = 0; i < seats; i++) {
        GLfloat a = i * (2.0f * PI / seats);
        GLfloat rx = radius * cos(a);
        GLfloat ry = radius * sin(a);
        drawLimb(0.0f, 0.0f, rx, ry, 0.008f, 198, 152, 68, false);

        int bGlow = (int)(130 + 90 * fabs(sin(tick * 3.8f + i * 0.8f)));
        drawGlow(rx, ry, 0.048f, 255, 225, 110, bGlow);
        drawCircle(rx, ry, 0.014f, 255, 240, 140);

        GLfloat a2 = a + PI / seats;
        GLfloat bx = radius * cos(a2);
        GLfloat by = radius * sin(a2);
        drawGlow(bx, by, 0.036f, 255, 105, 145, bGlow);
        drawCircle(bx, by, 0.010f, 255, 125, 165);
    }
    glPopMatrix();

    drawGlow(cx, cy, 0.09f, 255, 210, 95, 160);
    drawCircle(cx, cy, 0.048f, 215, 58, 58);
    drawCircle(cx, cy, 0.028f, 255, 218, 82);

    int gondolaR[8] = {225, 45,  245, 175, 245, 65,  225, 55};
    int gondolaG[8] = {65,  155, 185, 65,  112, 185, 85,  125};
    int gondolaB[8] = {75,  225, 55,  215, 42,  115, 155, 225};
    int kidShirtR[8] = {255, 255, 75,  255, 95,  255, 145, 255};
    int kidShirtG[8] = {95,  215, 195, 130, 215, 85,  115, 190};
    int kidShirtB[8] = {95,  65,  255, 185, 95,  165, 255, 115};

    for (int i = 0; i < seats; i++) {
        GLfloat worldAngle = (angleDeg + i * (360.0f / seats)) * PI / 180.0f;
        GLfloat gx = cx + radius * cos(worldAngle);
        GLfloat gy = cy + radius * sin(worldAngle);
        GLfloat gentleSway = 4.0f * sin(tick * 2.5f + i);

        glPushMatrix();
        glTranslatef(gx, gy, 0.0f);
        glRotatef(gentleSway, 0.0f, 0.0f, 1.0f);

        drawLimb(0.0f, 0.0f, 0.0f, -0.055f, 0.005f, 180, 180, 190, false);

        GLfloat cheer = 128.0f + 22.0f * sin(tick * 6.0f + i * 1.3f);
        drawHuman(0.0f, -0.105f, 0.36f, (i % 2 == 0) ? 1 : -1,
                  kidShirtR[i], kidShirtG[i], kidShirtB[i],
                  42, 56, 115, 236, 188, 144, 32, 24, 20,
                  STYLE_CHILD, 0.0f, cheer, cheer - 16.0f,
                  true, true, false);

        glColor3ub(gondolaR[i], gondolaG[i], gondolaB[i]);
        glBegin(GL_QUADS);
        glVertex2f(-0.048f, -0.072f); glVertex2f( 0.048f, -0.072f);
        glVertex2f( 0.036f, -0.118f); glVertex2f(-0.036f, -0.118f);
        glEnd();
        glColor3ub(250, 222, 105);
        glBegin(GL_QUADS);
        glVertex2f(-0.052f, -0.068f); glVertex2f( 0.052f, -0.068f);
        glVertex2f( 0.052f, -0.077f); glVertex2f(-0.052f, -0.077f);
        glEnd();

        glPopMatrix();
    }
}

void drawTraditionalShop(GLfloat cx, GLfloat baseY, int type) {
    GLfloat hw = 0.21f;
    GLfloat wallH = 0.27f;

    int roofR1, roofG1, roofB1, roofR2, roofG2, roofB2;
    int signR, signG, signB;
    const char* title;
    int keeperShirtR, keeperShirtG, keeperShirtB;
    int keeperStyle = STYLE_MAN;

    if (type == 0) {
        roofR1 = 212; roofG1 = 46;  roofB1 = 46;
        roofR2 = 248; roofG2 = 198; roofB2 = 52;
        signR = 165;  signG = 32;   signB = 32;
        title = "MISTI SHOP";
        keeperShirtR = 242; keeperShirtG = 232; keeperShirtB = 205;
    } else if (type == 1) {
        roofR1 = 36;  roofG1 = 158; roofB1 = 82;
        roofR2 = 248; roofG2 = 212; roofB2 = 58;
        signR = 28;   signG = 112;  signB = 62;
        title = "TOY SHOP";
        keeperShirtR = 65; keeperShirtG = 165; keeperShirtB = 225;
    } else if (type == 2) {
        roofR1 = 205; roofG1 = 48;  roofB1 = 138;
        roofR2 = 250; roofG2 = 148; roofB2 = 42;
        signR = 142;  signG = 28;   signB = 98;
        title = "BANGLE SHOP";
        keeperShirtR = 235; keeperShirtG = 105; keeperShirtB = 145;
        keeperStyle = STYLE_WOMAN;
    } else {
        roofR1 = 42;  roofG1 = 108; roofB1 = 188;
        roofR2 = 246; roofG2 = 238; roofB2 = 212;
        signR = 32;   signG = 72;   signB = 138;
        title = "TEA & PITHA";
        keeperShirtR = 218; keeperShirtG = 128; keeperShirtB = 48;
    }

    glColor3ub(145, 92, 42);
    glBegin(GL_QUADS);
    glVertex2f(cx - hw + 0.02f, baseY); glVertex2f(cx + hw - 0.02f, baseY);
    glVertex2f(cx + hw - 0.02f, baseY + wallH); glVertex2f(cx - hw + 0.02f, baseY + wallH);
    glEnd();
    drawGlow(cx, baseY + 0.19f, 0.25f, 255, 205, 95, 110);

    drawHuman(cx - 0.04f, baseY + 0.072f, 0.62f, (type % 2 == 0) ? 1 : -1,
              keeperShirtR, keeperShirtG, keeperShirtB,
              75, 58, 44, 224, 174, 128, 32, 24, 20,
              keeperStyle, 0.0f, -15.0f, 42.0f + 10.0f * sin(tick * 2.5f + type),
              true, false, false);

    glColor3ub(108, 66, 32);
    glBegin(GL_QUADS);
    glVertex2f(cx - hw, baseY); glVertex2f(cx - hw + 0.022f, baseY);
    glVertex2f(cx - hw + 0.022f, baseY + wallH); glVertex2f(cx - hw, baseY + wallH);
    glVertex2f(cx + hw - 0.022f, baseY); glVertex2f(cx + hw, baseY);
    glVertex2f(cx + hw, baseY + wallH); glVertex2f(cx + hw - 0.022f, baseY + wallH);
    glEnd();

    glColor3ub(132, 78, 38);
    glBegin(GL_QUADS);
    glVertex2f(cx - hw, baseY); glVertex2f(cx + hw, baseY);
    glVertex2f(cx + hw, baseY + 0.115f); glVertex2f(cx - hw, baseY + 0.115f);
    glEnd();
    glColor3ub(178, 124, 68);
    glBegin(GL_QUADS);
    glVertex2f(cx - hw - 0.01f, baseY + 0.110f); glVertex2f(cx + hw + 0.01f, baseY + 0.110f);
    glVertex2f(cx + hw + 0.01f, baseY + 0.128f); glVertex2f(cx - hw - 0.01f, baseY + 0.128f);
    glEnd();

    if (type == 0) {
        for (int t = 0; t < 3; t++) {
            GLfloat tx = cx - 0.12f + t * 0.12f;
            drawEllipse(tx, baseY + 0.132f, 0.044f, 0.011f, 210, 215, 222);
            for (int k = 0; k < 3; k++) {
                int sr = (t == 0) ? 255 : ((t == 1) ? 250 : 235);
                int sg = (t == 0) ? 168 : ((t == 1) ? 245 : 95);
                int sb = (t == 0) ? 35  : ((t == 1) ? 225 : 42);
                drawCircle(tx - 0.020f + k * 0.020f, baseY + 0.142f, 0.011f, sr, sg, sb);
            }
            drawCircle(tx, baseY + 0.155f, 0.011f,
                       (t == 0) ? 255 : ((t == 1) ? 250 : 240),
                       (t == 0) ? 185 : ((t == 1) ? 245 : 118),
                       (t == 0) ? 45  : ((t == 1) ? 230 : 48));
        }
    } else if (type == 1) {
        drawCircle(cx - 0.12f, baseY + 0.148f, 0.021f, 245, 72, 72);
        drawCircle(cx - 0.06f, baseY + 0.145f, 0.017f, 68, 178, 250);
        drawCircle(cx + 0.01f, baseY + 0.165f, 0.015f, 238, 192, 148);
        glColor3ub(250, 198, 52);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx - 0.012f, baseY + 0.128f);
        glVertex2f(cx + 0.030f, baseY + 0.128f);
        glVertex2f(cx + 0.009f, baseY + 0.158f);
        glEnd();
        drawEllipse(cx + 0.10f, baseY + 0.148f, 0.026f, 0.017f, 255, 196, 48);
        drawCircle(cx + 0.122f, baseY + 0.166f, 0.011f, 255, 196, 48);
        glPushMatrix();
        glTranslatef(cx + 0.14f, baseY + 0.22f, 0.0f);
        glRotatef(tick * 110.0f, 0.0f, 0.0f, 1.0f);
        for (int b = 0; b < 4; b++) {
            glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
            glColor3ub((b % 2 == 0) ? 255 : 65, (b % 2 == 0) ? 85 : 225, (b % 2 == 0) ? 95 : 185);
            glBegin(GL_TRIANGLES);
            glVertex2f(0.0f, 0.0f); glVertex2f(0.028f, 0.0f); glVertex2f(0.011f, 0.020f);
            glEnd();
        }
        glPopMatrix();
    } else if (type == 2) {
        int br[4] = {255, 55, 255, 65};
        int bg[4] = {65,  220, 215, 145};
        int bb[4] = {125, 195, 55,  255};
        for (int s = 0; s < 4; s++) {
            GLfloat sx = cx - 0.12f + s * 0.08f;
            for (int r = 0; r < 3; r++) {
                drawCircleOutline(sx, baseY + 0.145f + r * 0.016f, 0.020f, 2.4f, br[s], bg[s], bb[s]);
            }
        }
        for (int r = 0; r < 5; r++) {
            GLfloat rx = cx - 0.14f + r * 0.07f;
            glColor3ub(br[r % 4], bg[r % 4], bb[r % 4]);
            glBegin(GL_QUADS);
            glVertex2f(rx - 0.007f, baseY + wallH); glVertex2f(rx + 0.007f, baseY + wallH);
            glVertex2f(rx + 0.009f + 0.007f * sin(tick * 2.5f + r), baseY + 0.19f);
            glVertex2f(rx - 0.005f + 0.007f * sin(tick * 2.5f + r), baseY + 0.19f);
            glEnd();
        }
    } else {
        drawEllipse(cx - 0.09f, baseY + 0.152f, 0.034f, 0.026f, 185, 102, 52);
        glColor3ub(145, 72, 34);
        glBegin(GL_QUADS);
        glVertex2f(cx - 0.105f, baseY + 0.175f); glVertex2f(cx - 0.075f, baseY + 0.175f);
        glVertex2f(cx - 0.080f, baseY + 0.190f); glVertex2f(cx - 0.100f, baseY + 0.190f);
        glEnd();
        for (int s = 0; s < 3; s++) {
            GLfloat st = fmod(tick * 0.7f + s * 0.33f, 1.0f);
            drawCircleA(cx - 0.09f + 0.012f * sin(tick * 3.0f + s * 2.0f),
                        baseY + 0.195f + st * 0.09f,
                        0.012f + st * 0.010f, 240, 240, 245, (int)(120 * (1.0f - st)));
        }
        for (int c = 0; c < 3; c++) {
            GLfloat tx = cx + 0.02f + c * 0.05f;
            glColor3ub(245, 242, 232);
            glBegin(GL_QUADS);
            glVertex2f(tx - 0.011f, baseY + 0.128f); glVertex2f(tx + 0.011f, baseY + 0.128f);
            glVertex2f(tx + 0.014f, baseY + 0.152f); glVertex2f(tx - 0.014f, baseY + 0.152f);
            glEnd();
        }
    }

    int stripes = 6;
    GLfloat rw = (hw + 0.035f) * 2.0f;
    GLfloat sw = rw / stripes;
    for (int i = 0; i < stripes; i++) {
        GLfloat x0 = cx - hw - 0.035f + i * sw;
        GLfloat x1 = x0 + sw;
        if (i % 2 == 0) glColor3ub(roofR1, roofG1, roofB1);
        else            glColor3ub(roofR2, roofG2, roofB2);
        glBegin(GL_QUADS);
        glVertex2f(x0, baseY + wallH - 0.01f); glVertex2f(x1, baseY + wallH - 0.01f);
        glVertex2f(x1 - (x1 - cx) * 0.18f, baseY + wallH + 0.105f);
        glVertex2f(x0 - (x0 - cx) * 0.18f, baseY + wallH + 0.105f);
        glEnd();
        drawCircle(x0 + sw * 0.5f, baseY + wallH - 0.014f, sw * 0.45f,
                   (i % 2 == 0) ? roofR1 : roofR2,
                   (i % 2 == 0) ? roofG1 : roofG2,
                   (i % 2 == 0) ? roofB1 : roofB2);
    }

    drawGlow(cx + 0.09f, baseY + wallH - 0.036f, 0.068f, 255, 222, 105, 185);
    drawCircle(cx + 0.09f, baseY + wallH - 0.036f, 0.014f, 255, 244, 175);

    glColor3ub(signR, signG, signB);
    glBegin(GL_QUADS);
    glVertex2f(cx - 0.145f, baseY + wallH + 0.105f); glVertex2f(cx + 0.145f, baseY + wallH + 0.105f);
    glVertex2f(cx + 0.145f, baseY + wallH + 0.165f); glVertex2f(cx - 0.145f, baseY + wallH + 0.165f);
    glEnd();
    glColor3ub(250, 218, 92);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(cx - 0.145f, baseY + wallH + 0.105f); glVertex2f(cx + 0.145f, baseY + wallH + 0.105f);
    glVertex2f(cx + 0.145f, baseY + wallH + 0.165f); glVertex2f(cx - 0.145f, baseY + wallH + 0.165f);
    glEnd();
    glLineWidth(1.0f);
    drawTextCentered(cx, baseY + wallH + 0.125f, title, 255, 245, 200);
}

void drawBalloon(GLfloat hx, GLfloat hy, int r, int g, int b, GLfloat phase) {
    GLfloat bx = hx + 0.018f * sin(tick * 2.3f + phase);
    GLfloat by = hy + 0.16f + 0.012f * cos(tick * 2.0f + phase);
    glColor3ub(235, 235, 240);
    glBegin(GL_LINES);
    glVertex2f(hx, hy); glVertex2f(bx, by - 0.036f);
    glEnd();
    drawGlow(bx, by, 0.058f, r, g, b, 60);
    drawEllipse(bx, by, 0.032f, 0.040f, r, g, b);
    drawCircle(bx - 0.010f, by + 0.014f, 0.008f, 255, 255, 255);
}

void drawFairCrowd() {
    // Shoppers in front of the 4 shops
    drawHuman(-1.30f, -0.53f, 0.66f, 1,
              225, 195, 58, 52, 72, 118, 224, 174, 128, 30, 22, 18,
              STYLE_MAN, 0.0f, -14.0f, 48.0f + 8.0f * sin(tick * 2.2f), true, false, false);
    drawHuman(-1.10f, -0.55f, 0.50f, -1,
              242, 72, 72, 42, 58, 128, 236, 188, 144, 34, 24, 20,
              STYLE_CHILD, 0.0f, -14.0f, 65.0f + 12.0f * sin(tick * 4.0f), true, false, false);

    GLfloat bhx = 0.0f, bhy = 0.0f;
    drawHuman(-0.77f, -0.54f, 0.52f, 1,
              52, 168, 238, 44, 52, 108, 236, 188, 144, 34, 24, 20,
              STYLE_CHILD, 0.0f, -14.0f, 92.0f, true, false, false, &bhx, &bhy);
    drawBalloon(bhx, bhy, 255, 82, 112, 0.4f);

    drawHuman(-0.58f, -0.53f, 0.65f, -1,
              185, 65, 195, 228, 92, 118, 232, 182, 138, 28, 20, 18,
              STYLE_WOMAN, 0.0f, -12.0f, 42.0f, true, false, false);

    drawHuman(-0.25f, -0.53f, 0.66f, 1,
              65, 188, 135, 235, 88, 95, 232, 182, 138, 28, 20, 18,
              STYLE_WOMAN, 0.0f, -12.0f, 52.0f + 10.0f * sin(tick * 2.8f), true, false, false);
    drawHuman(-0.07f, -0.53f, 0.64f, -1,
              245, 152, 58, 195, 48, 92, 230, 180, 136, 30, 22, 18,
              STYLE_WOMAN, 0.0f, -14.0f, 38.0f, true, false, false);

    drawHuman(0.26f, -0.53f, 0.68f, 1,
              58, 128, 212, 72, 62, 48, 218, 166, 120, 32, 24, 20,
              STYLE_MAN, 0.0f, -12.0f, 46.0f, false, false, false);
    drawHuman(0.45f, -0.53f, 0.67f, -1,
              218, 86, 52, 52, 68, 98, 220, 168, 122, 30, 22, 18,
              STYLE_MAN, 0.0f, -14.0f, 44.0f, true, false, false);

    drawHuman(0.76f, -0.56f, 0.50f, 1,
              250, 208, 52, 46, 62, 118, 236, 188, 144, 34, 24, 20,
              STYLE_CHILD, 0.0f, -16.0f, 138.0f + 16.0f * sin(tick * 5.2f), true, false, false);
    GLfloat bhx2 = 0.0f, bhy2 = 0.0f;
    drawHuman(1.16f, -0.57f, 0.52f, -1,
              85, 225, 115, 48, 56, 112, 236, 188, 144, 32, 24, 20,
              STYLE_CHILD, 0.0f, -14.0f, 112.0f + 14.0f * sin(tick * 4.8f), true, false, false, &bhx2, &bhy2);
    drawBalloon(bhx2, bhy2, 85, 195, 255, 2.1f);

    // Strolling villagers moving smoothly left & right along foreground
    GLfloat w1 = fmod(-1.60f + tick * 0.16f + 0.3f, 3.2f) - 1.60f;
    drawHuman(w1, -0.78f, 0.78f, 1,
              238, 148, 52, 48, 72, 118, 224, 174, 128, 30, 22, 18,
              STYLE_MAN, tick * 6.5f, -24.0f * sin(tick * 6.5f), 24.0f * sin(tick * 6.5f), true, false, false);

    GLfloat w2 = 1.60f - fmod(tick * 0.14f + 0.9f, 3.2f);
    GLfloat bwx = 0.0f, bwy = 0.0f;
    drawHuman(w2, -0.82f, 0.58f, -1,
              252, 92, 165, 44, 58, 118, 236, 188, 144, 34, 24, 20,
              STYLE_CHILD, tick * 7.6f, -22.0f * sin(tick * 7.6f), 85.0f, true, false, false, &bwx, &bwy);
    drawBalloon(bwx, bwy, 255, 220, 62, 1.3f);

    GLfloat w3 = fmod(-1.60f + tick * 0.12f + 1.8f, 3.2f) - 1.60f;
    drawHuman(w3, -0.86f, 0.76f, 1,
              78, 185, 228, 225, 68, 92, 232, 182, 138, 28, 20, 18,
              STYLE_WOMAN, tick * 6.0f + 1.0f, -18.0f * sin(tick * 6.0f), 18.0f * sin(tick * 6.0f), true, false, false);

    GLfloat w4 = 1.60f - fmod(tick * 0.18f + 2.8f, 3.2f);
    drawHuman(w4, -0.74f, 0.74f, -1,
              152, 215, 78, 62, 56, 44, 218, 166, 120, 32, 24, 20,
              STYLE_MAN, tick * 7.0f + 2.2f, -22.0f * sin(tick * 7.0f), 22.0f * sin(tick * 7.0f), true, false, false);

    GLfloat w5 = fmod(-1.60f + tick * 0.15f + 2.6f, 3.2f) - 1.60f;
    drawHuman(w5, -0.92f, 0.60f, 1,
              255, 198, 52, 42, 62, 122, 236, 188, 144, 34, 24, 20,
              STYLE_CHILD, tick * 7.8f + 0.8f, -22.0f * sin(tick * 7.8f), 22.0f * sin(tick * 7.8f), true, false, false);

    GLfloat w6 = 1.60f - fmod(tick * 0.13f + 1.5f, 3.2f);
    drawHuman(w6, -0.89f, 0.76f, -1,
              235, 92, 62, 48, 72, 118, 224, 174, 128, 30, 22, 18,
              STYLE_WOMAN, tick * 6.2f + 1.5f, -16.0f * sin(tick * 6.2f), 16.0f * sin(tick * 6.2f), true, false, false);
}

void drawNightFairScene() {
    drawFairSkyAndGround();
    drawFerrisWheel(0.98f, 0.08f, 0.40f, wheelAngle);

    GLfloat poles[3] = {-1.42f, -0.42f, 0.56f};
    for (int i = 0; i < 3; i++) {
        drawLimb(poles[i], -0.45f, poles[i], 0.36f, 0.011f, 88, 62, 38, false);
        drawGlow(poles[i], 0.37f, 0.07f, 255, 225, 120, 175);
        drawCircle(poles[i], 0.37f, 0.016f, 255, 245, 180);
    }

    drawFairyLightString(-1.42f, 0.35f, -0.42f, 0.35f, 0.13f, 10, 0.0f);
    drawFairyLightString(-0.42f, 0.35f,  0.56f, 0.35f, 0.12f, 10, 1.4f);
    drawFairyLightString(-1.42f, 0.25f,  0.56f, 0.25f, 0.15f, 14, 2.7f);

    drawTraditionalShop(-1.20f, -0.46f, 0);
    drawTraditionalShop(-0.68f, -0.46f, 1);
    drawTraditionalShop(-0.16f, -0.46f, 2);
    drawTraditionalShop( 0.36f, -0.46f, 3);

    drawFairCrowd();
}

// ============================================================================
// Camera, Fade & Lighting Updates
// ============================================================================
void updateCameraAndFade() {
    camX = 0.0f;
    camY = 0.0f;
    camZoom = 1.0f;
    fadeAlpha = 0.0f;

    if (storyTime < T_SCENE1_END) {
        // Scene 1: Smooth zoom IN during hand-to-hand nut & ice-cream selling
        if (storyTime >= 8.8f && storyTime < 11.0f) {
            GLfloat z = phaseT(storyTime, 8.8f, 11.0f);
            camZoom = lerpF(1.0f, 2.25f, z);
            camX    = lerpF(0.0f, -0.58f, z);
            camY    = lerpF(0.0f, -0.47f, z);
        } else if (storyTime >= 11.0f && storyTime < 16.2f) {
            camZoom = 2.25f;
            camX    = -0.58f;
            camY    = -0.47f;
        } else if (storyTime >= 16.2f && storyTime < T_SCENE1_END - 0.8f) {
            GLfloat z = phaseT(storyTime, 16.2f, T_SCENE1_END - 0.8f);
            camZoom = lerpF(2.25f, 1.0f, z);
            camX    = lerpF(-0.58f, 0.0f, z);
            camY    = lerpF(-0.47f, 0.0f, z);
        }
        // Clean fade transition into separate Farming Scene
        if (storyTime >= T_SCENE1_END - 0.8f) {
            fadeAlpha = linearT(storyTime, T_SCENE1_END - 0.8f, T_SCENE1_END);
        }
    } else if (storyTime < T_SCENE2_END) {
        // Scene 2: Standalone Farming Scene (fade in & out cleanly)
        if (storyTime < T_SCENE1_END + 0.8f) {
            fadeAlpha = 1.0f - linearT(storyTime, T_SCENE1_END, T_SCENE1_END + 0.8f);
        } else if (storyTime > T_SCENE2_END - 0.9f) {
            fadeAlpha = linearT(storyTime, T_SCENE2_END - 0.9f, T_SCENE2_END);
        }
    } else if (storyTime < T_SCENE3_END) {
        // Scene 3: Evening nut selling -> returning home
        if (storyTime < T_SCENE2_END + 0.9f) {
            fadeAlpha = 1.0f - linearT(storyTime, T_SCENE2_END, T_SCENE2_END + 0.9f);
        }
        if (storyTime >= 39.2f && storyTime < 41.2f) {
            GLfloat z = phaseT(storyTime, 39.2f, 40.6f);
            camZoom = lerpF(1.0f, 1.32f, z);
            camX    = lerpF(0.0f, -0.56f, z);
            camY    = lerpF(0.0f, -0.44f, z);
        } else if (storyTime >= 41.2f && storyTime < 42.6f) {
            GLfloat z = phaseT(storyTime, 41.2f, 42.6f);
            camZoom = lerpF(1.32f, 1.0f, z);
            camX    = lerpF(-0.56f, 0.0f, z);
            camY    = lerpF(-0.44f, 0.0f, z);
        }
        if (storyTime >= 56.0f) {
            fadeAlpha = linearT(storyTime, 56.0f, T_SCENE3_END);
        }
    } else {
        // Scene 4: Night Village Fair
        if (storyTime < T_SCENE3_END + 1.2f) {
            fadeAlpha = 1.0f - linearT(storyTime, T_SCENE3_END, T_SCENE3_END + 1.2f);
        } else if (storyTime > T_SCENE4_END - 1.4f) {
            fadeAlpha = linearT(storyTime, T_SCENE4_END - 1.4f, T_SCENE4_END);
        }
    }

    GLfloat maxOffX = worldHalfW - worldHalfW / camZoom;
    GLfloat maxOffY = 1.0f - 1.0f / camZoom;
    camX = clampF(camX, -maxOffX, maxOffX);
    camY = clampF(camY, -maxOffY, maxOffY);
}

void updateTimeOfDayColors() {
    if (storyTime < T_SCENE2_END) {
        dcolor = 0; // Day (Scenes 1 & 2)
        suny = 0.0f;
        moony = -0.35f;
    } else if (storyTime < 49.0f) {
        dcolor = 1; // Evening / Sunset (Scene 3)
        GLfloat t = linearT(storyTime, T_SCENE2_END, 49.0f);
        suny = -1.05f * t;
        moony = -0.35f + t * 0.45f;
    } else {
        dcolor = 2; // Dark Night
        suny = -1.10f;
        GLfloat mt = phaseT(storyTime, 49.0f, 54.0f);
        moony = lerpF(0.10f, 0.72f, mt);
    }

    if (dcolor == 0) {
        sx1 = 172; sx2 = 224; sx3 = 250;
        sy1 = 78;  sy2 = 172; sy3 = 238;
        lr = 71;   lg = 176;  lb = 69;
        lr2 = 52;  lg2 = 148; lb2 = 52;
        rr = 24;   rg = 122;  rb = 218;
        rr2 = 12;  rg2 = 78;  rb2 = 168;
        shadeR = 1.0f; shadeG = 1.0f; shadeB = 1.0f;
    } else if (dcolor == 1) {
        GLfloat t = linearT(storyTime, T_SCENE2_END, 49.0f);
        sx1 = lerpInt(255, 168, t); sx2 = lerpInt(168, 68, t); sx3 = lerpInt(92, 52, t);
        sy1 = lerpInt(112, 24, t);  sy2 = lerpInt(82, 20, t);  sy3 = lerpInt(162, 66, t);
        lr  = lerpInt(68, 36, t);   lg  = lerpInt(136, 82, t); lb  = lerpInt(54, 38, t);
        lr2 = lerpInt(50, 26, t);   lg2 = lerpInt(112, 64, t); lb2 = lerpInt(42, 28, t);
        rr  = lerpInt(82, 30, t);   rg  = lerpInt(92, 46, t);  rb  = lerpInt(148, 92, t);
        rr2 = lerpInt(38, 16, t);   rg2 = lerpInt(56, 28, t);  rb2 = lerpInt(108, 64, t);
        shadeR = 0.94f - 0.34f * t;
        shadeG = 0.78f - 0.30f * t;
        shadeB = 0.70f - 0.14f * t;
    } else {
        sx1 = 12; sx2 = 18; sx3 = 44;
        sy1 = 2;  sy2 = 4;  sy3 = 14;
        lr = 24;  lg = 66;  lb = 30;
        lr2 = 16; lg2 = 46; lb2 = 22;
        rr = 14;  rg = 40;  rb = 84;
        rr2 = 8;  rg2 = 24; rb2 = 54;
        shadeR = 0.38f; shadeG = 0.42f; shadeB = 0.54f;
    }
}

// ============================================================================
// Background Music Helper Functions (music.mp3 via Windows MCI / winmm)
// ============================================================================
bool fileExists(const char* path) {
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

bool findMusicPath(char* outPath, int maxLen) {
    // 1. Check current working directory
    if (fileExists("music.mp3")) {
        snprintf(outPath, maxLen, "music.mp3");
        return true;
    }

    // 2. Check next to demo1.exe and two levels up (project root when run from bin\Debug)
    char exePath[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, exePath, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        char* slash = strrchr(exePath, '\\');
        if (slash != NULL) {
            *slash = '\0';
            snprintf(outPath, maxLen, "%s\\music.mp3", exePath);
            if (fileExists(outPath)) return true;

            snprintf(outPath, maxLen, "%s\\..\\..\\music.mp3", exePath);
            if (fileExists(outPath)) return true;
        }
    }
    return false;
}

void openMusic() {
    if (musicOpened) return;
    char musicPath[MAX_PATH];
    if (!findMusicPath(musicPath, MAX_PATH)) return;

    char cmd[MAX_PATH + 64];
    snprintf(cmd, sizeof(cmd), "open \"%s\" type mpegvideo alias bgm", musicPath);
    if (mciSendStringA(cmd, NULL, 0, NULL) == 0) {
        musicOpened = 1;
    }
}

void playMusic() {
    openMusic();
    if (!musicOpened) return;
    if (musicPaused) {
        mciSendStringA("resume bgm", NULL, 0, NULL);
        musicPaused = 0;
    } else {
        mciSendStringA("play bgm repeat", NULL, 0, NULL);
    }
}

void pauseMusic() {
    if (!musicOpened) return;
    mciSendStringA("pause bgm", NULL, 0, NULL);
    musicPaused = 1;
}

void stopMusic() {
    if (!musicOpened) return;
    mciSendStringA("stop bgm", NULL, 0, NULL);
    mciSendStringA("close bgm", NULL, 0, NULL);
    musicOpened = 0;
    musicPaused = 0;
}

// ============================================================================
// GLUT Callbacks (following demoCodeSir.txt structure)
// ============================================================================
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    updateCameraAndFade();

    glPushMatrix();
    glScalef(camZoom, camZoom, 1.0f);
    glTranslatef(-camX, -camY, 0.0f);

    if (storyTime < T_SCENE1_END || (storyTime >= T_SCENE2_END && storyTime < T_SCENE3_END)) {
        drawVillageNutScene();
    } else if (storyTime < T_SCENE2_END) {
        drawFarmingScene();
    } else {
        drawNightFairScene();
    }
    glPopMatrix();

    if (fadeAlpha > 0.005f) {
        glColor4ub(0, 0, 0, clampRGB((int)(fadeAlpha * 255.0f)));
        glBegin(GL_QUADS);
        glVertex2f(-worldHalfW - 0.1f, -1.1f); glVertex2f(worldHalfW + 0.1f, -1.1f);
        glVertex2f( worldHalfW + 0.1f,  1.1f); glVertex2f(-worldHalfW - 0.1f,  1.1f);
        glEnd();
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h <= 0) h = 1;
    worldHalfW = (GLfloat)w / (GLfloat)h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-worldHalfW, worldHalfW, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboard(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    switch (key) {
    case 'g':
    case 'G':
        playMusic();
        break;
    case 'p':
    case 'P':
        pauseMusic();
        break;
    case 'm':
    case 'M':
        animStart = 1;
        lastElapsedMs = glutGet(GLUT_ELAPSED_TIME);
        break;
    case 's':
    case 'S':
        animStart = 0;
        break;
    case 'r':
    case 'R':
        storyTime = 0.0f;
        birdx = -1.65f;
        animStart = 1;
        break;
    case '1':
        storyTime = 0.0f;
        birdx = -1.65f;
        break;
    case '2':
        storyTime = T_SCENE1_END + 0.85f;
        break;
    case '3':
        storyTime = T_SCENE2_END + 0.95f;
        birdx = -1.45f;
        break;
    case '4':
        storyTime = T_SCENE3_END + 1.25f;
        break;
    case 27:
        stopMusic();
        exit(0);
        break;
    }
    updateTimeOfDayColors();
    glutPostRedisplay();
}

void update(int value) {
    (void)value;
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    GLfloat dt = (nowMs - lastElapsedMs) / 1000.0f;
    lastElapsedMs = nowMs;
    dt = clampF(dt, 0.001f, 0.05f);

    if (animStart == 1) {
        tick += dt;
        storyTime += dt;
        if (storyTime >= T_SCENE4_END) {
            storyTime = 0.0f;
            birdx = -1.65f;
        }

        cloudx1 += 0.060f * dt; if (cloudx1 > 1.85f) cloudx1 = -1.85f;
        cloudx2 += 0.042f * dt; if (cloudx2 > 1.85f) cloudx2 = -1.85f;
        cloudx3 += 0.032f * dt; if (cloudx3 > 1.85f) cloudx3 = -1.85f;

        birdx += ((storyTime >= T_SCENE2_END) ? 0.36f : 0.22f) * dt;
        if (storyTime < T_SCENE2_END && birdx > 2.15f) {
            birdx = -1.65f;
        }

        wheelAngle += 24.0f * dt;
        if (wheelAngle >= 360.0f) wheelAngle -= 360.0f;
    }

    updateTimeOfDayColors();
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(960, 640);
    glutCreateWindow("Village Scenery & Night Village Fair");

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    lastElapsedMs = glutGet(GLUT_ELAPSED_TIME);
    updateTimeOfDayColors();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}

#include <windows.h>
#include <GL/glut.h>
#define PI 3.1416
#include <math.h>
#include <cmath>

GLfloat tick = 0.0f;
GLfloat cloudx1 = -0.80f;
GLfloat cloudx2 = 0.35f;
GLfloat birdx = -1.20f;
int frame = 0;
int stepTick = 0;
int animStart = 1;

void drawCircle(GLfloat p1, GLfloat q1, GLfloat r1, int r, int g, int b){
    int i;
    int tringle2 = 40;

    GLfloat tp2 = 2.0f * PI;

    glBegin(GL_TRIANGLE_FAN);
    glColor3ub(r, g, b);
    glVertex2f(p1, q1);

    for(i = 0; i <= tringle2 + 1; i++)
    {
        glVertex2f(p1 + (r1 * cos(i * tp2 / tringle2)), q1 + (r1 * sin(i * tp2 / tringle2)));
    }
    glEnd();
}

void display2(){
    int i, k;

    // ---- Story positions ----
    GLfloat boatX = (frame < 200) ? 1.25f - frame * 0.00525f : 0.20f;
    GLfloat sellerX = boatX - 0.08f;
    GLfloat sellerY = -0.78f;
    if(frame >= 200 && frame < 230){
        sellerY = -0.78f + (frame - 200) * 0.00533f;
    }
    else if(frame >= 230){
        sellerY = -0.62f;
        sellerX = 0.12f - (frame - 230) * 0.006f;
        if(sellerX < -0.36f) sellerX = -0.36f;
    }
    bool happy = (frame >= 420);
    GLfloat jump = happy ? 0.015f * fabs(sin(tick * 4.0f)) : 0.0f;
    GLfloat flap = 25.0f * sin(tick * 3.0f);
    GLfloat hoeSwing = 0.015f * sin(tick * 2.5f);

    // ---- Sky ----
    glBegin(GL_QUADS);
    glColor3ub(165, 222, 250);
    glVertex2f(-1.0f, -0.15f);
    glVertex2f( 1.0f, -0.15f);
    glColor3ub(95, 185, 242);
    glVertex2f( 1.0f,  1.0f);
    glVertex2f(-1.0f,  1.0f);
    glEnd();

    // ---- Sun ----
    drawCircle(0.76f, 0.80f, 0.125f, 255, 240, 140);
    drawCircle(0.76f, 0.80f, 0.095f, 255, 220, 0);

    // ---- Moving Clouds ----
    GLfloat cX[2] = {cloudx1, cloudx2};
    GLfloat cY[2] = {0.82f, 0.66f};
    GLfloat cScale[2] = {1.0f, 0.88f};
    for(i = 0; i < 2; i++){
        glPushMatrix();
        glTranslatef(cX[i], cY[i], 0.0f);
        drawCircle( 0.00f * cScale[i], 0.00f * cScale[i], 0.080f * cScale[i], 255, 255, 255);
        drawCircle( 0.08f * cScale[i], 0.03f * cScale[i], 0.090f * cScale[i], 255, 255, 255);
        drawCircle( 0.17f * cScale[i], 0.00f * cScale[i], 0.075f * cScale[i], 255, 255, 255);
        drawCircle(-0.08f * cScale[i],-0.01f * cScale[i], 0.065f * cScale[i], 255, 255, 255);
        glPopMatrix();
    }

    // ---- Beautiful Layered Mountains (Right Side) ----
    // Distant misty peaks
    glBegin(GL_TRIANGLES);
    glColor3ub(120, 148, 175);
    glVertex2f(0.04f, -0.15f);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.30f,  0.38f);

    glColor3ub(130, 158, 185);
    glVertex2f(0.46f, -0.15f);
    glVertex2f(1.05f, -0.15f);
    glVertex2f(0.76f,  0.42f);
    glEnd();

    // Main tall mountain peak (sunlit left face + shaded right face)
    glBegin(GL_TRIANGLES);
    glColor3ub(92, 124, 88);
    glVertex2f(0.22f, -0.15f);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.58f,  0.56f);

    glColor3ub(60, 86, 62);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.95f, -0.15f);
    glVertex2f(0.58f,  0.56f);

    // Main peak snow cap
    glColor3ub(248, 252, 255);
    glVertex2f(0.46f, 0.33f);
    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.58f, 0.56f);

    glVertex2f(0.46f, 0.33f);
    glVertex2f(0.52f, 0.29f);
    glVertex2f(0.58f, 0.36f);

    glColor3ub(210, 225, 242);
    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.70f, 0.32f);
    glVertex2f(0.58f, 0.56f);

    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.64f, 0.28f);
    glVertex2f(0.70f, 0.32f);
    glEnd();

    // Far-right secondary peak
    glBegin(GL_TRIANGLES);
    glColor3ub(102, 134, 95);
    glVertex2f(0.62f, -0.15f);
    glVertex2f(0.86f, -0.15f);
    glVertex2f(0.86f,  0.44f);

    glColor3ub(68, 94, 68);
    glVertex2f(0.86f, -0.15f);
    glVertex2f(1.08f, -0.15f);
    glVertex2f(0.86f,  0.44f);

    // Far-right snow cap
    glColor3ub(248, 252, 255);
    glVertex2f(0.77f, 0.26f);
    glVertex2f(0.86f, 0.29f);
    glVertex2f(0.86f, 0.44f);

    glColor3ub(210, 225, 242);
    glVertex2f(0.86f, 0.29f);
    glVertex2f(0.95f, 0.25f);
    glVertex2f(0.86f, 0.44f);
    glEnd();

    // Rolling green foothills at mountain base
    drawCircle(0.36f, -0.17f, 0.10f, 62, 148, 60);
    drawCircle(0.50f, -0.18f, 0.12f, 55, 138, 55);
    drawCircle(0.68f, -0.17f, 0.11f, 62, 148, 60);
    drawCircle(0.86f, -0.18f, 0.12f, 55, 138, 55);
    drawCircle(0.98f, -0.17f, 0.09f, 62, 148, 60);

    // ---- Land ----
    glBegin(GL_QUADS);
    glColor3ub(71, 176, 69);
    glVertex2f(-1.0f, -0.15f);
    glVertex2f( 1.0f, -0.15f);
    glColor3ub(55, 152, 55);
    glVertex2f( 1.0f, -0.68f);
    glVertex2f(-1.0f, -0.68f);
    glEnd();

    // ---- Dirt Path on the Bank ----
    glBegin(GL_QUADS);
    glColor3ub(194, 166, 118);
    glVertex2f(-1.0f, -0.57f);
    glVertex2f( 1.0f, -0.57f);
    glVertex2f( 1.0f, -0.65f);
    glVertex2f(-1.0f, -0.65f);
    glEnd();

    // ---- River ----
    glBegin(GL_QUADS);
    glColor3ub(24, 120, 215);
    glVertex2f(-1.0f, -0.68f);
    glVertex2f( 1.0f, -0.68f);
    glColor3ub(12, 82, 172);
    glVertex2f( 1.0f, -1.0f);
    glVertex2f(-1.0f, -1.0f);
    glEnd();

    // Bank edge line
    glColor3ub(75, 55, 30);
    glBegin(GL_LINES);
    glVertex2f(-1.0f, -0.68f);
    glVertex2f( 1.0f, -0.68f);
    glEnd();

    // ---- River Ripples ----
    glColor3ub(230, 245, 255);
    for(k = 0; k < 2; k++){
        glBegin(GL_LINE_STRIP);
        for(i = 0; i <= 60; i++){
            GLfloat x = -1.0f + i * (2.0f / 60.0f);
            glVertex2f(x, -0.76f - k * 0.14f + 0.012f * sin(12.0f * x + tick * 2.0f));
        }
        glEnd();
    }

    // ---- Crop / Paddy Field (Far Left beside the House) ----
    glBegin(GL_QUADS);
    glColor3ub(116, 90, 46);
    glVertex2f(-0.97f, -0.33f);
    glVertex2f(-0.49f, -0.33f);
    glVertex2f(-0.49f, -0.17f);
    glVertex2f(-0.97f, -0.17f);

    glColor3ub(86, 134, 48);
    glVertex2f(-0.95f, -0.31f);
    glVertex2f(-0.51f, -0.31f);
    glVertex2f(-0.51f, -0.19f);
    glVertex2f(-0.95f, -0.19f);
    glEnd();

    // Crop stalks in rows
    for(i = 0; i < 10; i++){
        GLfloat cx = -0.93f + i * 0.044f;
        for(k = 0; k < 2; k++){
            GLfloat cy = -0.30f + k * 0.06f;
            glBegin(GL_LINES);
            glColor3ub(48, 135, 38);
            glVertex2f(cx, cy);
            glVertex2f(cx - 0.008f, cy + 0.042f);
            glVertex2f(cx, cy);
            glVertex2f(cx + 0.008f, cy + 0.042f);
            glColor3ub(220, 192, 65);
            glVertex2f(cx - 0.008f, cy + 0.042f);
            glVertex2f(cx - 0.012f, cy + 0.052f);
            glVertex2f(cx + 0.008f, cy + 0.042f);
            glVertex2f(cx + 0.012f, cy + 0.052f);
            glEnd();
        }
    }

    // ---- Improved House (Center-Left) ----
    // Chimney and subtle smoke puffs
    glBegin(GL_QUADS);
    glColor3ub(162, 68, 52);
    glVertex2f(-0.17f, 0.10f);
    glVertex2f(-0.11f, 0.10f);
    glVertex2f(-0.11f, 0.27f);
    glVertex2f(-0.17f, 0.27f);

    glColor3ub(118, 48, 38);
    glVertex2f(-0.18f, 0.27f);
    glVertex2f(-0.10f, 0.27f);
    glVertex2f(-0.10f, 0.295f);
    glVertex2f(-0.18f, 0.295f);
    glEnd();

    drawCircle(-0.14f, 0.33f + 0.01f * sin(tick), 0.020f, 230, 235, 240);
    drawCircle(-0.12f, 0.38f + 0.01f * cos(tick), 0.026f, 240, 244, 248);

    // Stone foundation / plinth
    glBegin(GL_QUADS);
    glColor3ub(135, 122, 108);
    glVertex2f(-0.45f, -0.27f);
    glVertex2f( 0.07f, -0.27f);
    glVertex2f( 0.07f, -0.24f);
    glVertex2f(-0.45f, -0.24f);

    // Main house wall
    glColor3ub(245, 222, 179);
    glVertex2f(-0.43f, -0.24f);
    glVertex2f(-0.08f, -0.24f);
    glVertex2f(-0.08f,  0.02f);
    glVertex2f(-0.43f,  0.02f);

    // Side cottage annex wall
    glColor3ub(228, 202, 158);
    glVertex2f(-0.08f, -0.24f);
    glVertex2f( 0.05f, -0.24f);
    glVertex2f( 0.05f, -0.05f);
    glVertex2f(-0.08f, -0.05f);
    glEnd();

    // Main pitched roof + eaves trim
    glBegin(GL_TRIANGLES);
    glColor3ub(145, 38, 32);
    glVertex2f(-0.485f, 0.005f);
    glVertex2f(-0.025f, 0.005f);
    glVertex2f(-0.255f, 0.245f);

    glColor3ub(190, 56, 44);
    glVertex2f(-0.475f, 0.02f);
    glVertex2f(-0.035f, 0.02f);
    glVertex2f(-0.255f, 0.235f);

    // Side annex slanted roof
    glColor3ub(168, 48, 38);
    glVertex2f(-0.08f, -0.05f);
    glVertex2f( 0.085f, -0.05f);
    glVertex2f(-0.08f,  0.06f);
    glEnd();

    // Attic round window
    drawCircle(-0.255f, 0.105f, 0.030f, 102, 51, 26);
    drawCircle(-0.255f, 0.105f, 0.023f, 155, 225, 250);

    // Door frame, door, doorstep, and doorknob
    glBegin(GL_QUADS);
    glColor3ub(90, 48, 22);
    glVertex2f(-0.315f, -0.24f);
    glVertex2f(-0.195f, -0.24f);
    glVertex2f(-0.195f, -0.035f);
    glVertex2f(-0.315f, -0.035f);

    glColor3ub(136, 76, 38);
    glVertex2f(-0.305f, -0.24f);
    glVertex2f(-0.205f, -0.24f);
    glVertex2f(-0.205f, -0.045f);
    glVertex2f(-0.305f, -0.045f);

    // Doorstep
    glColor3ub(165, 152, 138);
    glVertex2f(-0.33f, -0.27f);
    glVertex2f(-0.18f, -0.27f);
    glVertex2f(-0.18f, -0.24f);
    glVertex2f(-0.33f, -0.24f);
    glEnd();
    drawCircle(-0.22f, -0.14f, 0.007f, 255, 215, 0);

    // Main wall window (frame + glass + crossbars)
    glBegin(GL_QUADS);
    glColor3ub(102, 51, 26);
    glVertex2f(-0.405f, -0.145f);
    glVertex2f(-0.335f, -0.145f);
    glVertex2f(-0.335f, -0.055f);
    glVertex2f(-0.405f, -0.055f);

    glColor3ub(155, 225, 250);
    glVertex2f(-0.398f, -0.138f);
    glVertex2f(-0.342f, -0.138f);
    glVertex2f(-0.342f, -0.062f);
    glVertex2f(-0.398f, -0.062f);

    // Side annex window
    glColor3ub(102, 51, 26);
    glVertex2f(-0.045f, -0.165f);
    glVertex2f( 0.025f, -0.165f);
    glVertex2f( 0.025f, -0.085f);
    glVertex2f(-0.045f, -0.085f);

    glColor3ub(155, 225, 250);
    glVertex2f(-0.038f, -0.158f);
    glVertex2f( 0.018f, -0.158f);
    glVertex2f( 0.018f, -0.092f);
    glVertex2f(-0.038f, -0.092f);
    glEnd();

    glColor3ub(102, 51, 26);
    glBegin(GL_LINES);
    glVertex2f(-0.370f, -0.138f); glVertex2f(-0.370f, -0.062f);
    glVertex2f(-0.398f, -0.100f); glVertex2f(-0.342f, -0.100f);
    glVertex2f(-0.010f, -0.158f); glVertex2f(-0.010f, -0.092f);
    glVertex2f(-0.038f, -0.125f); glVertex2f( 0.018f, -0.125f);
    glEnd();

    // ---- Farmer 1 (Left of Crop Field, holding hoe) ----
    glPushMatrix();
    glTranslatef(-0.86f, -0.27f, 0.0f);
    glBegin(GL_QUADS);
    glColor3ub(45, 70, 115);                  // Legs / lungi
    glVertex2f(-0.026f, 0.00f);
    glVertex2f( 0.026f, 0.00f);
    glVertex2f( 0.026f, 0.08f);
    glVertex2f(-0.026f, 0.08f);

    glColor3ub(225, 145, 55);                 // Shirt
    glVertex2f(-0.028f, 0.08f);
    glVertex2f( 0.028f, 0.08f);
    glVertex2f( 0.028f, 0.19f);
    glVertex2f(-0.028f, 0.19f);

    glColor3ub(200, 38, 38);                  // Gamcha on shoulder
    glVertex2f(-0.028f, 0.15f);
    glVertex2f(-0.004f, 0.15f);
    glVertex2f(-0.004f, 0.19f);
    glVertex2f(-0.028f, 0.19f);
    glEnd();

    drawCircle(0.0f, 0.225f, 0.032f, 235, 185, 138);  // Head

    glBegin(GL_TRIANGLES);                    // Conical straw farmer hat (Mathal)
    glColor3ub(222, 182, 85);
    glVertex2f(-0.062f, 0.242f);
    glVertex2f( 0.062f, 0.242f);
    glVertex2f( 0.000f, 0.300f);
    glEnd();

    glColor3ub(235, 185, 138);                // Arm holding hoe
    glBegin(GL_LINES);
    glVertex2f(0.028f, 0.165f);
    glVertex2f(0.065f, 0.135f + hoeSwing);
    glEnd();

    glColor3ub(110, 65, 30);                  // Wooden hoe handle
    glBegin(GL_LINES);
    glVertex2f(0.045f, 0.185f + hoeSwing);
    glVertex2f(0.095f, 0.015f + hoeSwing);
    glEnd();

    glBegin(GL_QUADS);                        // Hoe iron blade
    glColor3ub(130, 135, 145);
    glVertex2f(0.075f, 0.010f + hoeSwing);
    glVertex2f(0.105f, 0.010f + hoeSwing);
    glVertex2f(0.105f, 0.028f + hoeSwing);
    glVertex2f(0.075f, 0.028f + hoeSwing);
    glEnd();
    glPopMatrix();

    // ---- Farmer 2 (Beside the House, carrying harvest basket) ----
    glPushMatrix();
    glTranslatef(-0.57f, -0.26f, 0.0f);
    glBegin(GL_QUADS);
    glColor3ub(60, 52, 42);                   // Legs
    glVertex2f(-0.026f, 0.00f);
    glVertex2f( 0.026f, 0.00f);
    glVertex2f( 0.026f, 0.08f);
    glVertex2f(-0.026f, 0.08f);

    glColor3ub(55, 135, 185);                 // Shirt
    glVertex2f(-0.028f, 0.08f);
    glVertex2f( 0.028f, 0.08f);
    glVertex2f( 0.028f, 0.19f);
    glVertex2f(-0.028f, 0.19f);

    glColor3ub(205, 42, 42);                  // Gamcha on shoulder
    glVertex2f(0.004f, 0.15f);
    glVertex2f(0.028f, 0.15f);
    glVertex2f(0.028f, 0.19f);
    glVertex2f(0.004f, 0.19f);
    glEnd();

    drawCircle(0.0f, 0.225f, 0.032f, 235, 185, 138);  // Head

    glBegin(GL_TRIANGLES);                    // Straw farmer hat
    glColor3ub(222, 182, 85);
    glVertex2f(-0.062f, 0.242f);
    glVertex2f( 0.062f, 0.242f);
    glVertex2f( 0.000f, 0.300f);
    glEnd();

    // Harvest basket held on the left
    glBegin(GL_QUADS);
    glColor3ub(158, 102, 48);
    glVertex2f(-0.095f, 0.09f);
    glVertex2f(-0.035f, 0.09f);
    glVertex2f(-0.028f, 0.145f);
    glVertex2f(-0.102f, 0.145f);
    glEnd();

    glBegin(GL_TRIANGLES);                    // Golden harvested paddy in basket
    glColor3ub(228, 198, 68);
    glVertex2f(-0.095f, 0.145f);
    glVertex2f(-0.065f, 0.145f);
    glVertex2f(-0.080f, 0.190f);

    glVertex2f(-0.068f, 0.145f);
    glVertex2f(-0.035f, 0.145f);
    glVertex2f(-0.052f, 0.192f);
    glEnd();

    glColor3ub(235, 185, 138);                // Arm holding basket
    glBegin(GL_LINES);
    glVertex2f(-0.028f, 0.165f);
    glVertex2f(-0.045f, 0.125f);
    glEnd();
    glPopMatrix();

    // ---- Improved Tree (Middle-Right) ----
    // Tapered trunk and flared roots
    glBegin(GL_QUADS);
    glColor3ub(102, 58, 28);
    glVertex2f(0.225f, -0.26f);
    glVertex2f(0.295f, -0.26f);
    glVertex2f(0.280f, -0.02f);
    glVertex2f(0.240f, -0.02f);

    glColor3ub(128, 76, 38);                  // Bark highlight
    glVertex2f(0.245f, -0.26f);
    glVertex2f(0.262f, -0.26f);
    glVertex2f(0.258f, -0.02f);
    glVertex2f(0.246f, -0.02f);
    glEnd();

    glBegin(GL_TRIANGLES);                    // Root flares
    glColor3ub(102, 58, 28);
    glVertex2f(0.195f, -0.26f);
    glVertex2f(0.235f, -0.26f);
    glVertex2f(0.232f, -0.19f);

    glVertex2f(0.285f, -0.26f);
    glVertex2f(0.325f, -0.26f);
    glVertex2f(0.288f, -0.19f);
    glEnd();

    // Two Y-branches into the canopy
    glBegin(GL_QUADS);
    glColor3ub(102, 58, 28);
    glVertex2f(0.242f, -0.04f);
    glVertex2f(0.258f, -0.04f);
    glVertex2f(0.185f,  0.07f);
    glVertex2f(0.170f,  0.06f);

    glVertex2f(0.262f, -0.04f);
    glVertex2f(0.278f, -0.04f);
    glVertex2f(0.345f,  0.06f);
    glVertex2f(0.330f,  0.07f);
    glEnd();

    // Multi-layered lush foliage crown
    drawCircle(0.17f, 0.08f, 0.105f, 24, 108, 36);
    drawCircle(0.35f, 0.08f, 0.105f, 24, 108, 36);
    drawCircle(0.26f, 0.06f, 0.115f, 30, 125, 40);

    drawCircle(0.19f, 0.14f, 0.105f, 40, 148, 46);
    drawCircle(0.33f, 0.14f, 0.105f, 40, 148, 46);
    drawCircle(0.26f, 0.21f, 0.115f, 48, 160, 52);

    drawCircle(0.24f, 0.24f, 0.085f, 72, 182, 64);
    drawCircle(0.18f, 0.17f, 0.070f, 72, 182, 64);

    // Small red fruits on the tree
    drawCircle(0.18f, 0.10f, 0.013f, 225, 45, 45);
    drawCircle(0.32f, 0.13f, 0.013f, 225, 45, 45);
    drawCircle(0.25f, 0.22f, 0.013f, 225, 45, 45);
    drawCircle(0.27f, 0.07f, 0.013f, 225, 45, 45);

    // ---- Boat, Boatman, and Animated Oar ----
    glPushMatrix();
    glTranslatef(boatX, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glColor3ub(139, 90, 43);                  // Hull
    glVertex2f(-0.18f, -0.78f);
    glVertex2f(-0.13f, -0.87f);
    glVertex2f( 0.13f, -0.87f);
    glVertex2f( 0.18f, -0.78f);

    glColor3ub(200, 50, 50);                  // Boatman body
    glVertex2f(0.06f, -0.78f);
    glVertex2f(0.11f, -0.78f);
    glVertex2f(0.11f, -0.68f);
    glVertex2f(0.06f, -0.68f);
    glEnd();
    drawCircle(0.085f, -0.645f, 0.032f, 255, 204, 153);   // Boatman head

    glPushMatrix();                           // Oar
    glTranslatef(0.20f, -0.71f, 0.0f);
    if(frame < 200) glRotatef(25.0f * sin(tick * 2.0f), 0.0f, 0.0f, 1.0f);
    glColor3ub(90, 50, 20);
    glBegin(GL_LINES);
    glVertex2f(0.0f,  0.07f);
    glVertex2f(0.0f, -0.19f);
    glEnd();
    glPopMatrix();
    glPopMatrix();

    // ---- Nut Seller ----
    glPushMatrix();
    glTranslatef(sellerX, sellerY, 0.0f);
    glBegin(GL_QUADS);
    glColor3ub(90, 60, 30);                   // Legs
    glVertex2f(-0.025f, 0.00f);
    glVertex2f( 0.025f, 0.00f);
    glVertex2f( 0.025f, 0.07f);
    glVertex2f(-0.025f, 0.07f);

    glColor3ub(0, 150, 100);                  // Body
    glVertex2f(-0.025f, 0.07f);
    glVertex2f( 0.025f, 0.07f);
    glVertex2f( 0.025f, 0.18f);
    glVertex2f(-0.025f, 0.18f);

    glColor3ub(139, 69, 19);                  // Basket
    glVertex2f(-0.105f, 0.07f);
    glVertex2f(-0.040f, 0.07f);
    glVertex2f(-0.040f, 0.12f);
    glVertex2f(-0.105f, 0.12f);

    glColor3ub(255, 105, 180);                // Sweet in basket
    glVertex2f(-0.095f, 0.12f);
    glVertex2f(-0.078f, 0.12f);
    glVertex2f(-0.078f, 0.14f);
    glVertex2f(-0.095f, 0.14f);
    glEnd();

    drawCircle(0.0f, 0.22f, 0.036f, 255, 204, 153);       // Head
    drawCircle(-0.065f, 0.135f, 0.016f, 210, 160, 60);    // Nuts in basket
    drawCircle(-0.048f, 0.135f, 0.016f, 210, 160, 60);

    glBegin(GL_TRIANGLES);                    // Cap
    glColor3ub(255, 255, 255);
    glVertex2f(-0.040f, 0.245f);
    glVertex2f( 0.040f, 0.245f);
    glVertex2f( 0.000f, 0.310f);
    glEnd();

    glColor3ub(255, 204, 153);                // Arm holding basket
    glBegin(GL_LINES);
    glVertex2f(-0.025f, 0.165f);
    glVertex2f(-0.050f, 0.120f);
    glEnd();
    glPopMatrix();

    // ---- Children Flying Kites ----
    GLfloat childX[2] = {-0.82f, -0.55f};
    int shirtR[2] = {255, 0}, shirtG[2] = {0, 0}, shirtB[2] = {0, 255};
    GLfloat kiteBaseX[2] = {-0.78f, -0.52f};
    GLfloat kiteBaseY[2] = { 0.56f,  0.42f};
    int kiteR[2] = {255, 200}, kiteG[2] = {128, 0}, kiteB[2] = {0, 200};

    for(k = 0; k < 2; k++){
        glPushMatrix();
        glTranslatef(childX[k], -0.62f + jump, 0.0f);
        glBegin(GL_QUADS);
        glColor3ub(30, 30, 120);
        glVertex2f(-0.025f, 0.00f);
        glVertex2f( 0.025f, 0.00f);
        glVertex2f( 0.025f, 0.06f);
        glVertex2f(-0.025f, 0.06f);

        glColor3ub(shirtR[k], shirtG[k], shirtB[k]);
        glVertex2f(-0.025f, 0.06f);
        glVertex2f( 0.025f, 0.06f);
        glVertex2f( 0.025f, 0.16f);
        glVertex2f(-0.025f, 0.16f);
        glEnd();
        drawCircle(0.0f, 0.195f, 0.032f, 255, 204, 153);

        glColor3ub(255, 204, 153);
        glBegin(GL_LINES);
        glVertex2f(0.025f, 0.145f);
        glVertex2f(0.055f, 0.225f);
        glEnd();

        if(happy){
            glColor3ub(0, 0, 0);
            glBegin(GL_LINE_STRIP);
            for(i = 0; i <= 10; i++){
                GLfloat a = PI + i * PI / 10;
                glVertex2f(0.018f * cos(a), 0.195f + 0.018f * sin(a));
            }
            glEnd();
        }
        glPopMatrix();

        // Kite string and diamond
        GLfloat kx = kiteBaseX[k] + 0.04f * sin(tick + k * 1.0f);
        GLfloat ky = kiteBaseY[k];
        GLfloat hx = childX[k] + 0.055f;
        GLfloat hy = -0.395f + jump;

        glColor3ub(0, 0, 0);
        glBegin(GL_LINE_STRIP);
        for(i = 0; i <= 20; i++){
            GLfloat s = i / 20.0f;
            glVertex2f(hx + s * (kx - hx) + 0.04f * sin(PI * s), hy + s * (ky - hy));
        }
        glEnd();

        glPushMatrix();
        glTranslatef(kx, ky, 0.0f);
        glRotatef(12.0f * sin(tick * 1.3f), 0.0f, 0.0f, 1.0f);
        glColor3ub(kiteR[k], kiteG[k], kiteB[k]);
        glBegin(GL_QUADS);
        glVertex2f( 0.00f, -0.08f);
        glVertex2f( 0.055f, 0.00f);
        glVertex2f( 0.00f,  0.08f);
        glVertex2f(-0.055f, 0.00f);
        glEnd();
        glBegin(GL_LINE_STRIP);
        for(i = 0; i <= 10; i++){
            glVertex2f(0.015f * sin(tick * 2.0f + i), -0.08f - i * 0.016f);
        }
        glEnd();
        glPopMatrix();
    }

    // ---- Nut and Sweet Flying from Seller to Children ----
    if(frame >= 275 && frame < 420){
        GLfloat p = (frame - 275) / 40.0f;
        if(p > 1.0f) p = 1.0f;
        GLfloat bob = (p < 1.0f) ? 0.0f : 0.022f * sin(tick * 4.0f);
        GLfloat sx = sellerX - 0.05f;
        GLfloat sy = sellerY + 0.12f;

        drawCircle(sx + p * (-0.79f - sx), sy + p * (-0.43f - sy) + bob, 0.016f, 139, 90, 43);

        GLfloat cx = sx + p * (-0.52f - sx);
        GLfloat cy = sy + p * (-0.43f - sy) + bob;
        glBegin(GL_QUADS);
        glColor3ub(255, 105, 180);
        glVertex2f(cx - 0.016f, cy - 0.016f);
        glVertex2f(cx + 0.016f, cy - 0.016f);
        glVertex2f(cx + 0.016f, cy + 0.016f);
        glVertex2f(cx - 0.016f, cy + 0.016f);
        glEnd();
    }

    // ---- Flying Birds ----
    GLfloat birdOffsetsX[3] = {0.0f, -0.22f, -0.38f};
    GLfloat birdOffsetsY[3] = {0.75f, 0.67f, 0.80f};
    for(i = 0; i < 3; i++){
        glPushMatrix();
        glTranslatef(birdx + birdOffsetsX[i], birdOffsetsY[i] + 0.025f * sin(tick + i), 0.0f);

        glPushMatrix();
        glRotatef(flap, 0.0f, 0.0f, 1.0f);
        glColor3ub(40, 40, 40);
        glBegin(GL_TRIANGLES);
        glVertex2f(0.0f, -0.014f);
        glVertex2f(0.085f, 0.0f);
        glVertex2f(0.0f,  0.014f);
        glEnd();
        glPopMatrix();

        glPushMatrix();
        glRotatef(-flap, 0.0f, 0.0f, 1.0f);
        glColor3ub(40, 40, 40);
        glBegin(GL_TRIANGLES);
        glVertex2f( 0.0f,  -0.014f);
        glVertex2f( 0.0f,   0.014f);
        glVertex2f(-0.085f, 0.0f);
        glEnd();
        glPopMatrix();

        drawCircle(0.0f, 0.0f, 0.018f, 40, 40, 40);
        glPopMatrix();
    }
}

void display(){
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    display2();

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y){
    switch(key){
    case 'm':
        animStart = 1;
        break;
    case 's':
        animStart = 0;
        break;
    case 27:
        exit(0);
        break;
    }
    glutPostRedisplay();
}

void update(int value){
    if(animStart == 1){
        tick += 0.055f;
        stepTick++;
        if(stepTick >= 2){
            stepTick = 0;
            frame++;
            if(frame >= 700) frame = 0;
        }

        cloudx1 += 0.0018f;
        if(cloudx1 > 1.25f) cloudx1 = -1.35f;

        cloudx2 += 0.0012f;
        if(cloudx2 > 1.25f) cloudx2 = -1.35f;

        birdx += 0.0055f;
        if(birdx > 1.65f) birdx = -1.25f;
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

int main(int argc, char** argv){
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(640, 480);
    glutCreateWindow("Village Scenery Story");
    glClearColor(1.0, 1.0, 1.0, 1.0);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}

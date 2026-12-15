#include <windows.h>
#include <GL/glut.h>
#define PI 3.1416
#include <math.h>
#include <cmath>

GLfloat tick = 0.0f;
GLfloat cloudx1 = -0.80f;
GLfloat cloudx2 = 0.35f;
GLfloat birdx = -1.20f;
GLfloat suny = 0.0f;
GLfloat moony = -1.25f;
int dcolor = 0; // 0 = Day, 1 = Evening / Sunset, 2 = Dark Night

// Sky gradient colors (following demoCodeSir.txt structure)
int sx1 = 165, sx2 = 222, sx3 = 250;
int sy1 = 95,  sy2 = 185, sy3 = 242;

// Land and River colors (following demoCodeSir.txt structure)
int lr = 71,  lg = 176, lb = 69;
int lr2 = 55, lg2 = 152, lb2 = 55;
int rr = 24,  rg = 120, rb = 215;
int rr2 = 12, rg2 = 82,  rb2 = 172;

// Scene lighting multiplier for mountains, clouds, house, trees, characters
GLfloat shadeR = 1.0f, shadeG = 1.0f, shadeB = 1.0f;

int frame = 0;
int stepTick = 0;
int animStart = 1;

static int clampRGB(int v){
    if(v < 0) return 0;
    if(v > 255) return 255;
    return v;
}

static int lerpInt(int a, int b, GLfloat t){
    return clampRGB((int)(a + (b - a) * t));
}

void setTimeColor(int r, int g, int b){
    glColor3ub(clampRGB((int)(r * shadeR)),
               clampRGB((int)(g * shadeG)),
               clampRGB((int)(b * shadeB)));
}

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

void drawCircleShaded(GLfloat p1, GLfloat q1, GLfloat r1, int r, int g, int b){
    drawCircle(p1, q1, r1,
               clampRGB((int)(r * shadeR)),
               clampRGB((int)(g * shadeG)),
               clampRGB((int)(b * shadeB)));
}

void drawCutCropBundle(GLfloat bx, GLfloat by){
    glPushMatrix();
    glTranslatef(bx, by, 0.0f);
    glRotatef(-25.0f, 0.0f, 0.0f, 1.0f);

    // Golden cut crop sheaf
    glBegin(GL_TRIANGLES);
    setTimeColor(225, 192, 62);
    glVertex2f(-0.045f, -0.015f);
    glVertex2f(-0.045f,  0.025f);
    glVertex2f( 0.015f,  0.005f);

    glVertex2f( 0.052f, -0.018f);
    glVertex2f( 0.052f,  0.028f);
    glVertex2f(-0.010f,  0.005f);
    glEnd();

    // Stalks / tied center band
    glBegin(GL_QUADS);
    setTimeColor(168, 128, 42);
    glVertex2f(-0.018f, -0.010f);
    glVertex2f( 0.018f, -0.010f);
    glVertex2f( 0.018f,  0.020f);
    glVertex2f(-0.018f,  0.020f);

    setTimeColor(125, 65, 25);
    glVertex2f(-0.005f, -0.012f);
    glVertex2f( 0.005f, -0.012f);
    glVertex2f( 0.005f,  0.022f);
    glVertex2f(-0.005f,  0.022f);
    glEnd();

    glPopMatrix();
}

void display2(){
    int i, k;

    // ---- Story positions & phase flags ----
    bool eveningOrNight = (frame >= 460);
    bool nightPhase = (frame >= 680);

    // Boat motion: arrives in morning (0..199), returns right in dark night (680..940)
    GLfloat boatX = 0.20f;
    if(frame < 200){
        boatX = 1.25f - frame * 0.00525f;
    }
    else if(frame >= 680){
        GLfloat retT = (frame - 680) / 260.0f;
        if(retT > 1.0f) retT = 1.0f;
        boatX = 0.20f + retT * 1.15f;
    }
    bool boatVisible = (boatX < 1.32f);
    bool rowing = (frame < 200) || (frame >= 680 && boatX < 1.32f);

    // Nut seller motion: arrives on boat -> walks to sell -> returns to boat in evening -> leaves at night
    GLfloat sellerX = boatX - 0.08f;
    GLfloat sellerY = -0.78f;
    bool sellerWalking = false;
    if(frame >= 200 && frame < 230){
        sellerX = 0.12f;
        sellerY = -0.78f + (frame - 200) * 0.00533f;
    }
    else if(frame >= 230 && frame < 460){
        sellerY = -0.62f;
        sellerX = 0.12f - (frame - 230) * 0.006f;
        if(sellerX < -0.36f) sellerX = -0.36f;
        else sellerWalking = true;
    }
    else if(frame >= 460 && frame < 560){
        GLfloat t = (frame - 460) / 100.0f;
        sellerX = -0.36f + t * 0.48f;
        sellerY = -0.62f;
        sellerWalking = true;
    }
    else if(frame >= 560 && frame < 595){
        GLfloat t = (frame - 560) / 35.0f;
        sellerX = 0.12f;
        sellerY = -0.62f - t * 0.16f;
    }
    if(sellerWalking){
        sellerY += 0.006f * fabs(sin(tick * 5.0f));
    }

    bool happy = (frame >= 420 && frame < 460);
    GLfloat jump = happy ? 0.015f * fabs(sin(tick * 4.0f)) : 0.0f;
    GLfloat flap = 25.0f * sin(tick * 3.0f);
    GLfloat hoeSwing = (frame < 460) ? 0.015f * sin(tick * 2.5f) : 0.0f;

    // ---- Sky (using sx1..sx3, sy1..sy3 from demoCodeSir.txt) ----
    glBegin(GL_QUADS);
    glColor3ub(sx1, sx2, sx3);
    glVertex2f(-1.0f, -0.15f);
    glVertex2f( 1.0f, -0.15f);
    glColor3ub(sy1, sy2, sy3);
    glVertex2f( 1.0f,  1.0f);
    glVertex2f(-1.0f,  1.0f);
    glEnd();

    // ---- Stars in Dark Night Sky ----
    if(dcolor == 2){
        GLfloat starX[14] = {-0.90f, -0.76f, -0.62f, -0.45f, -0.28f, -0.12f, 0.05f,
                             0.20f,  0.34f,  0.48f,  0.64f,  0.88f, -0.84f, 0.12f};
        GLfloat starY[14] = { 0.88f,  0.62f,  0.91f,  0.72f,  0.86f,  0.54f, 0.90f,
                              0.68f,  0.84f,  0.60f,  0.92f,  0.66f,  0.42f, 0.44f};
        for(i = 0; i < 14; i++){
            int bright = 165 + (int)(85.0f * fabs(sin(tick * 1.5f + i * 0.9f)));
            drawCircle(starX[i], starY[i], 0.0075f, bright, bright, clampRGB(bright + 15));
        }
    }

    // ---- Sun (Sets during Evening) & Moon (Rises during Night) ----
    if(dcolor < 2){
        GLfloat sunT = (dcolor == 1) ? (frame - 460) / 220.0f : 0.0f;
        if(sunT > 1.0f) sunT = 1.0f;
        int haloR = lerpInt(255, 255, sunT);
        int haloG = lerpInt(240, 150, sunT);
        int haloB = lerpInt(140, 55,  sunT);
        int coreR = lerpInt(255, 255, sunT);
        int coreG = lerpInt(220, 95,  sunT);
        int coreB = lerpInt(0,   25,  sunT);

        glPushMatrix();
        glTranslatef(0.0f, suny, 0.0f);
        drawCircle(0.76f, 0.80f, 0.125f, haloR, haloG, haloB);
        drawCircle(0.76f, 0.80f, 0.095f, coreR, coreG, coreB);
        glPopMatrix();
    }

    if(dcolor == 2){
        glPushMatrix();
        glTranslatef(0.0f, moony, 0.0f);
        drawCircle(0.76f, 0.0f, 0.118f, 95, 110, 148);
        drawCircle(0.76f, 0.0f, 0.086f, 246, 248, 232);
        drawCircle(0.73f, 0.02f, 0.016f, 214, 218, 204);
        drawCircle(0.79f,-0.02f, 0.012f, 214, 218, 204);
        glPopMatrix();
    }

    // ---- Moving Clouds (dimmer at sunset & night) ----
    GLfloat cX[2] = {cloudx1, cloudx2};
    GLfloat cY[2] = {0.82f, 0.66f};
    GLfloat cScale[2] = {1.0f, 0.88f};
    for(i = 0; i < 2; i++){
        glPushMatrix();
        glTranslatef(cX[i], cY[i], 0.0f);
        drawCircleShaded( 0.00f * cScale[i], 0.00f * cScale[i], 0.080f * cScale[i], 255, 255, 255);
        drawCircleShaded( 0.08f * cScale[i], 0.03f * cScale[i], 0.090f * cScale[i], 255, 255, 255);
        drawCircleShaded( 0.17f * cScale[i], 0.00f * cScale[i], 0.075f * cScale[i], 255, 255, 255);
        drawCircleShaded(-0.08f * cScale[i],-0.01f * cScale[i], 0.065f * cScale[i], 255, 255, 255);
        glPopMatrix();
    }

    // ---- Layered Mountains (Right Side, shaded by time of day) ----
    glBegin(GL_TRIANGLES);
    setTimeColor(120, 148, 175);
    glVertex2f(0.04f, -0.15f);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.30f,  0.38f);

    setTimeColor(130, 158, 185);
    glVertex2f(0.46f, -0.15f);
    glVertex2f(1.05f, -0.15f);
    glVertex2f(0.76f,  0.42f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setTimeColor(92, 124, 88);
    glVertex2f(0.22f, -0.15f);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.58f,  0.56f);

    setTimeColor(60, 86, 62);
    glVertex2f(0.58f, -0.15f);
    glVertex2f(0.95f, -0.15f);
    glVertex2f(0.58f,  0.56f);

    // Main peak snow cap
    setTimeColor(248, 252, 255);
    glVertex2f(0.46f, 0.33f);
    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.58f, 0.56f);

    glVertex2f(0.46f, 0.33f);
    glVertex2f(0.52f, 0.29f);
    glVertex2f(0.58f, 0.36f);

    setTimeColor(210, 225, 242);
    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.70f, 0.32f);
    glVertex2f(0.58f, 0.56f);

    glVertex2f(0.58f, 0.36f);
    glVertex2f(0.64f, 0.28f);
    glVertex2f(0.70f, 0.32f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setTimeColor(102, 134, 95);
    glVertex2f(0.62f, -0.15f);
    glVertex2f(0.86f, -0.15f);
    glVertex2f(0.86f,  0.44f);

    setTimeColor(68, 94, 68);
    glVertex2f(0.86f, -0.15f);
    glVertex2f(1.08f, -0.15f);
    glVertex2f(0.86f,  0.44f);

    setTimeColor(248, 252, 255);
    glVertex2f(0.77f, 0.26f);
    glVertex2f(0.86f, 0.29f);
    glVertex2f(0.86f, 0.44f);

    setTimeColor(210, 225, 242);
    glVertex2f(0.86f, 0.29f);
    glVertex2f(0.95f, 0.25f);
    glVertex2f(0.86f, 0.44f);
    glEnd();

    // Rolling foothills
    drawCircleShaded(0.36f, -0.17f, 0.10f, 62, 148, 60);
    drawCircleShaded(0.50f, -0.18f, 0.12f, 55, 138, 55);
    drawCircleShaded(0.68f, -0.17f, 0.11f, 62, 148, 60);
    drawCircleShaded(0.86f, -0.18f, 0.12f, 55, 138, 55);
    drawCircleShaded(0.98f, -0.17f, 0.09f, 62, 148, 60);

    // ---- Land (using lr, lg, lb from demoCodeSir.txt) ----
    glBegin(GL_QUADS);
    glColor3ub(lr, lg, lb);
    glVertex2f(-1.0f, -0.15f);
    glVertex2f( 1.0f, -0.15f);
    glColor3ub(lr2, lg2, lb2);
    glVertex2f( 1.0f, -0.68f);
    glVertex2f(-1.0f, -0.68f);
    glEnd();

    // ---- Dirt Path on the Bank ----
    glBegin(GL_QUADS);
    setTimeColor(194, 166, 118);
    glVertex2f(-1.0f, -0.57f);
    glVertex2f( 1.0f, -0.57f);
    glVertex2f( 1.0f, -0.65f);
    glVertex2f(-1.0f, -0.65f);
    glEnd();

    // ---- River (using rr, rg, rb from demoCodeSir.txt) ----
    glBegin(GL_QUADS);
    glColor3ub(rr, rg, rb);
    glVertex2f(-1.0f, -0.68f);
    glVertex2f( 1.0f, -0.68f);
    glColor3ub(rr2, rg2, rb2);
    glVertex2f( 1.0f, -1.0f);
    glVertex2f(-1.0f, -1.0f);
    glEnd();

    // Bank edge line
    setTimeColor(75, 55, 30);
    glBegin(GL_LINES);
    glVertex2f(-1.0f, -0.68f);
    glVertex2f( 1.0f, -0.68f);
    glEnd();

    // ---- River Ripples ----
    setTimeColor(230, 245, 255);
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
    setTimeColor(116, 90, 46);
    glVertex2f(-0.97f, -0.33f);
    glVertex2f(-0.49f, -0.33f);
    glVertex2f(-0.49f, -0.17f);
    glVertex2f(-0.97f, -0.17f);

    setTimeColor(86, 134, 48);
    glVertex2f(-0.95f, -0.31f);
    glVertex2f(-0.51f, -0.31f);
    glVertex2f(-0.51f, -0.19f);
    glVertex2f(-0.95f, -0.19f);
    glEnd();

    // Crop stalks: full tall paddy in Day, cut short stubble once Evening harvesting starts
    for(i = 0; i < 10; i++){
        GLfloat cx = -0.93f + i * 0.044f;
        for(k = 0; k < 2; k++){
            GLfloat cy = -0.30f + k * 0.06f;
            glBegin(GL_LINES);
            if(!eveningOrNight){
                setTimeColor(48, 135, 38);
                glVertex2f(cx, cy);
                glVertex2f(cx - 0.008f, cy + 0.042f);
                glVertex2f(cx, cy);
                glVertex2f(cx + 0.008f, cy + 0.042f);
                setTimeColor(220, 192, 65);
                glVertex2f(cx - 0.008f, cy + 0.042f);
                glVertex2f(cx - 0.012f, cy + 0.052f);
                glVertex2f(cx + 0.008f, cy + 0.042f);
                glVertex2f(cx + 0.012f, cy + 0.052f);
            }
            else{
                setTimeColor(138, 128, 56);
                glVertex2f(cx, cy);
                glVertex2f(cx - 0.005f, cy + 0.015f);
                glVertex2f(cx, cy);
                glVertex2f(cx + 0.005f, cy + 0.015f);
            }
            glEnd();
        }
    }

    // ---- House (Center-Left, chimney and smoke removed) ----
    // Stone foundation / plinth
    glBegin(GL_QUADS);
    setTimeColor(135, 122, 108);
    glVertex2f(-0.45f, -0.27f);
    glVertex2f( 0.07f, -0.27f);
    glVertex2f( 0.07f, -0.24f);
    glVertex2f(-0.45f, -0.24f);

    // Main house wall
    setTimeColor(245, 222, 179);
    glVertex2f(-0.43f, -0.24f);
    glVertex2f(-0.08f, -0.24f);
    glVertex2f(-0.08f,  0.02f);
    glVertex2f(-0.43f,  0.02f);

    // Side cottage annex wall
    setTimeColor(228, 202, 158);
    glVertex2f(-0.08f, -0.24f);
    glVertex2f( 0.05f, -0.24f);
    glVertex2f( 0.05f, -0.05f);
    glVertex2f(-0.08f, -0.05f);
    glEnd();

    // Main pitched roof + eaves trim
    glBegin(GL_TRIANGLES);
    setTimeColor(145, 38, 32);
    glVertex2f(-0.485f, 0.005f);
    glVertex2f(-0.025f, 0.005f);
    glVertex2f(-0.255f, 0.245f);

    setTimeColor(190, 56, 44);
    glVertex2f(-0.475f, 0.02f);
    glVertex2f(-0.035f, 0.02f);
    glVertex2f(-0.255f, 0.235f);

    // Side annex slanted roof
    setTimeColor(168, 48, 38);
    glVertex2f(-0.08f, -0.05f);
    glVertex2f( 0.085f, -0.05f);
    glVertex2f(-0.08f,  0.06f);
    glEnd();

    // Windows glow warm yellow once children go inside / at night
    bool lightsOn = (frame >= 600);

    // Attic round window
    drawCircleShaded(-0.255f, 0.105f, 0.030f, 102, 51, 26);
    if(lightsOn){
        drawCircle(-0.255f, 0.105f, 0.023f, 255, 220, 110);
    }else{
        drawCircleShaded(-0.255f, 0.105f, 0.023f, 155, 225, 250);
    }

    // Door frame, door, doorstep, and doorknob
    glBegin(GL_QUADS);
    setTimeColor(90, 48, 22);
    glVertex2f(-0.315f, -0.24f);
    glVertex2f(-0.195f, -0.24f);
    glVertex2f(-0.195f, -0.035f);
    glVertex2f(-0.315f, -0.035f);

    setTimeColor(136, 76, 38);
    glVertex2f(-0.305f, -0.24f);
    glVertex2f(-0.205f, -0.24f);
    glVertex2f(-0.205f, -0.045f);
    glVertex2f(-0.305f, -0.045f);

    // Doorstep
    setTimeColor(165, 152, 138);
    glVertex2f(-0.33f, -0.27f);
    glVertex2f(-0.18f, -0.27f);
    glVertex2f(-0.18f, -0.24f);
    glVertex2f(-0.33f, -0.24f);
    glEnd();
    drawCircleShaded(-0.22f, -0.14f, 0.007f, 255, 215, 0);

    // Main wall window (frame + glass + crossbars)
    glBegin(GL_QUADS);
    setTimeColor(102, 51, 26);
    glVertex2f(-0.405f, -0.145f);
    glVertex2f(-0.335f, -0.145f);
    glVertex2f(-0.335f, -0.055f);
    glVertex2f(-0.405f, -0.055f);

    if(lightsOn) glColor3ub(255, 220, 110);
    else         setTimeColor(155, 225, 250);
    glVertex2f(-0.398f, -0.138f);
    glVertex2f(-0.342f, -0.138f);
    glVertex2f(-0.342f, -0.062f);
    glVertex2f(-0.398f, -0.062f);

    // Side annex window
    setTimeColor(102, 51, 26);
    glVertex2f(-0.045f, -0.165f);
    glVertex2f( 0.025f, -0.165f);
    glVertex2f( 0.025f, -0.085f);
    glVertex2f(-0.045f, -0.085f);

    if(lightsOn) glColor3ub(255, 220, 110);
    else         setTimeColor(155, 225, 250);
    glVertex2f(-0.038f, -0.158f);
    glVertex2f( 0.018f, -0.158f);
    glVertex2f( 0.018f, -0.092f);
    glVertex2f(-0.038f, -0.092f);
    glEnd();

    setTimeColor(102, 51, 26);
    glBegin(GL_LINES);
    glVertex2f(-0.370f, -0.138f); glVertex2f(-0.370f, -0.062f);
    glVertex2f(-0.398f, -0.100f); glVertex2f(-0.342f, -0.100f);
    glVertex2f(-0.010f, -0.158f); glVertex2f(-0.010f, -0.092f);
    glVertex2f(-0.038f, -0.125f); glVertex2f( 0.018f, -0.125f);
    glEnd();

    // ---- Farmers (Evening: carry cut crops & walk off left edge of screen) ----
    bool farmersWalk = (frame >= 500);
    GLfloat farmerWalkOffset = farmersWalk ? (frame - 500) * 0.0050f : 0.0f;
    GLfloat farmerBob = farmersWalk ? 0.006f * fabs(sin(tick * 5.0f)) : 0.0f;

    // Farmer 1
    GLfloat farmer1X = -0.86f - farmerWalkOffset;
    if(farmer1X > -1.14f){
        glPushMatrix();
        glTranslatef(farmer1X, -0.27f + farmerBob, 0.0f);
        glBegin(GL_QUADS);
        setTimeColor(45, 70, 115);            // Legs / lungi
        glVertex2f(-0.026f, 0.00f);
        glVertex2f( 0.026f, 0.00f);
        glVertex2f( 0.026f, 0.08f);
        glVertex2f(-0.026f, 0.08f);

        setTimeColor(225, 145, 55);           // Shirt
        glVertex2f(-0.028f, 0.08f);
        glVertex2f( 0.028f, 0.08f);
        glVertex2f( 0.028f, 0.19f);
        glVertex2f(-0.028f, 0.19f);

        setTimeColor(200, 38, 38);            // Gamcha on shoulder
        glVertex2f(-0.028f, 0.15f);
        glVertex2f(-0.004f, 0.15f);
        glVertex2f(-0.004f, 0.19f);
        glVertex2f(-0.028f, 0.19f);
        glEnd();

        drawCircleShaded(0.0f, 0.225f, 0.032f, 235, 185, 138); // Head

        glBegin(GL_TRIANGLES);                // Straw hat
        setTimeColor(222, 182, 85);
        glVertex2f(-0.062f, 0.242f);
        glVertex2f( 0.062f, 0.242f);
        glVertex2f( 0.000f, 0.300f);
        glEnd();

        if(!eveningOrNight){
            setTimeColor(235, 185, 138);      // Arm holding hoe
            glBegin(GL_LINES);
            glVertex2f(0.028f, 0.165f);
            glVertex2f(0.065f, 0.135f + hoeSwing);
            glEnd();

            setTimeColor(110, 65, 30);        // Wooden hoe handle
            glBegin(GL_LINES);
            glVertex2f(0.045f, 0.185f + hoeSwing);
            glVertex2f(0.095f, 0.015f + hoeSwing);
            glEnd();

            glBegin(GL_QUADS);                // Hoe iron blade
            setTimeColor(130, 135, 145);
            glVertex2f(0.075f, 0.010f + hoeSwing);
            glVertex2f(0.105f, 0.010f + hoeSwing);
            glVertex2f(0.105f, 0.028f + hoeSwing);
            glVertex2f(0.075f, 0.028f + hoeSwing);
            glEnd();
        }else{
            // Carrying cut golden crop bundle on shoulder/arms
            drawCutCropBundle(0.040f, 0.155f);
            setTimeColor(235, 185, 138);
            glBegin(GL_LINES);
            glVertex2f(0.028f, 0.160f);
            glVertex2f(0.045f, 0.145f);
            glEnd();
        }
        glPopMatrix();
    }

    // Farmer 2
    GLfloat farmer2X = -0.57f - farmerWalkOffset;
    if(farmer2X > -1.14f){
        glPushMatrix();
        glTranslatef(farmer2X, -0.26f + farmerBob, 0.0f);
        glBegin(GL_QUADS);
        setTimeColor(60, 52, 42);             // Legs
        glVertex2f(-0.026f, 0.00f);
        glVertex2f( 0.026f, 0.00f);
        glVertex2f( 0.026f, 0.08f);
        glVertex2f(-0.026f, 0.08f);

        setTimeColor(55, 135, 185);           // Shirt
        glVertex2f(-0.028f, 0.08f);
        glVertex2f( 0.028f, 0.08f);
        glVertex2f( 0.028f, 0.19f);
        glVertex2f(-0.028f, 0.19f);

        setTimeColor(205, 42, 42);            // Gamcha on shoulder
        glVertex2f(0.004f, 0.15f);
        glVertex2f(0.028f, 0.15f);
        glVertex2f(0.028f, 0.19f);
        glVertex2f(0.004f, 0.19f);
        glEnd();

        drawCircleShaded(0.0f, 0.225f, 0.032f, 235, 185, 138); // Head

        glBegin(GL_TRIANGLES);                // Straw hat
        setTimeColor(222, 182, 85);
        glVertex2f(-0.062f, 0.242f);
        glVertex2f( 0.062f, 0.242f);
        glVertex2f( 0.000f, 0.300f);
        glEnd();

        // Harvest basket held on the left
        glBegin(GL_QUADS);
        setTimeColor(158, 102, 48);
        glVertex2f(-0.095f, 0.09f);
        glVertex2f(-0.035f, 0.09f);
        glVertex2f(-0.028f, 0.145f);
        glVertex2f(-0.102f, 0.145f);
        glEnd();

        glBegin(GL_TRIANGLES);                // Golden harvested paddy in basket
        setTimeColor(228, 198, 68);
        glVertex2f(-0.095f, 0.145f);
        glVertex2f(-0.065f, 0.145f);
        glVertex2f(-0.080f, 0.190f);

        glVertex2f(-0.068f, 0.145f);
        glVertex2f(-0.035f, 0.145f);
        glVertex2f(-0.052f, 0.192f);
        glEnd();

        if(eveningOrNight){
            drawCutCropBundle(0.042f, 0.150f); // Extra cut crop bundle when walking home
        }

        setTimeColor(235, 185, 138);          // Arm holding basket
        glBegin(GL_LINES);
        glVertex2f(-0.028f, 0.165f);
        glVertex2f(-0.045f, 0.125f);
        glEnd();
        glPopMatrix();
    }

    // ---- Tree (Middle-Right, shaded by time of day) ----
    glBegin(GL_QUADS);
    setTimeColor(102, 58, 28);
    glVertex2f(0.225f, -0.26f);
    glVertex2f(0.295f, -0.26f);
    glVertex2f(0.280f, -0.02f);
    glVertex2f(0.240f, -0.02f);

    setTimeColor(128, 76, 38);
    glVertex2f(0.245f, -0.26f);
    glVertex2f(0.262f, -0.26f);
    glVertex2f(0.258f, -0.02f);
    glVertex2f(0.246f, -0.02f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setTimeColor(102, 58, 28);
    glVertex2f(0.195f, -0.26f);
    glVertex2f(0.235f, -0.26f);
    glVertex2f(0.232f, -0.19f);

    glVertex2f(0.285f, -0.26f);
    glVertex2f(0.325f, -0.26f);
    glVertex2f(0.288f, -0.19f);
    glEnd();

    glBegin(GL_QUADS);
    setTimeColor(102, 58, 28);
    glVertex2f(0.242f, -0.04f);
    glVertex2f(0.258f, -0.04f);
    glVertex2f(0.185f,  0.07f);
    glVertex2f(0.170f,  0.06f);

    glVertex2f(0.262f, -0.04f);
    glVertex2f(0.278f, -0.04f);
    glVertex2f(0.345f,  0.06f);
    glVertex2f(0.330f,  0.07f);
    glEnd();

    drawCircleShaded(0.17f, 0.08f, 0.105f, 24, 108, 36);
    drawCircleShaded(0.35f, 0.08f, 0.105f, 24, 108, 36);
    drawCircleShaded(0.26f, 0.06f, 0.115f, 30, 125, 40);

    drawCircleShaded(0.19f, 0.14f, 0.105f, 40, 148, 46);
    drawCircleShaded(0.33f, 0.14f, 0.105f, 40, 148, 46);
    drawCircleShaded(0.26f, 0.21f, 0.115f, 48, 160, 52);

    drawCircleShaded(0.24f, 0.24f, 0.085f, 72, 182, 64);
    drawCircleShaded(0.18f, 0.17f, 0.070f, 72, 182, 64);

    drawCircleShaded(0.18f, 0.10f, 0.013f, 225, 45, 45);
    drawCircleShaded(0.32f, 0.13f, 0.013f, 225, 45, 45);
    drawCircleShaded(0.25f, 0.22f, 0.013f, 225, 45, 45);
    drawCircleShaded(0.27f, 0.07f, 0.013f, 225, 45, 45);

    // ---- Boat, Boatman, Oar, and Night Lantern ----
    if(boatVisible){
        glPushMatrix();
        glTranslatef(boatX, 0.0f, 0.0f);
        glBegin(GL_QUADS);
        setTimeColor(139, 90, 43);            // Hull
        glVertex2f(-0.18f, -0.78f);
        glVertex2f(-0.13f, -0.87f);
        glVertex2f( 0.13f, -0.87f);
        glVertex2f( 0.18f, -0.78f);

        setTimeColor(200, 50, 50);            // Boatman body
        glVertex2f(0.06f, -0.78f);
        glVertex2f(0.11f, -0.78f);
        glVertex2f(0.11f, -0.68f);
        glVertex2f(0.06f, -0.68f);
        glEnd();
        drawCircleShaded(0.085f, -0.645f, 0.032f, 255, 204, 153); // Boatman head

        glPushMatrix();                       // Oar
        glTranslatef(0.20f, -0.71f, 0.0f);
        if(rowing) glRotatef(25.0f * sin(tick * 2.0f), 0.0f, 0.0f, 1.0f);
        setTimeColor(90, 50, 20);
        glBegin(GL_LINES);
        glVertex2f(0.0f,  0.07f);
        glVertex2f(0.0f, -0.19f);
        glEnd();
        glPopMatrix();

        // Small lantern on boat bow at night
        if(nightPhase){
            glColor3ub(120, 80, 35);
            glBegin(GL_LINES);
            glVertex2f(-0.15f, -0.78f);
            glVertex2f(-0.15f, -0.68f);
            glEnd();
            drawCircle(-0.15f, -0.675f, 0.020f, 255, 190, 65);
            drawCircle(-0.15f, -0.675f, 0.011f, 255, 240, 175);
        }
        glPopMatrix();
    }

    // ---- Nut Seller ----
    if(boatVisible){
        glPushMatrix();
        glTranslatef(sellerX, sellerY, 0.0f);
        glBegin(GL_QUADS);
        setTimeColor(90, 60, 30);             // Legs
        glVertex2f(-0.025f, 0.00f);
        glVertex2f( 0.025f, 0.00f);
        glVertex2f( 0.025f, 0.07f);
        glVertex2f(-0.025f, 0.07f);

        setTimeColor(0, 150, 100);            // Body
        glVertex2f(-0.025f, 0.07f);
        glVertex2f( 0.025f, 0.07f);
        glVertex2f( 0.025f, 0.18f);
        glVertex2f(-0.025f, 0.18f);

        setTimeColor(139, 69, 19);            // Basket
        glVertex2f(-0.105f, 0.07f);
        glVertex2f(-0.040f, 0.07f);
        glVertex2f(-0.040f, 0.12f);
        glVertex2f(-0.105f, 0.12f);

        setTimeColor(255, 105, 180);          // Sweet in basket
        glVertex2f(-0.095f, 0.12f);
        glVertex2f(-0.078f, 0.12f);
        glVertex2f(-0.078f, 0.14f);
        glVertex2f(-0.095f, 0.14f);
        glEnd();

        drawCircleShaded(0.0f, 0.22f, 0.036f, 255, 204, 153);       // Head
        drawCircleShaded(-0.065f, 0.135f, 0.016f, 210, 160, 60);    // Nuts in basket
        drawCircleShaded(-0.048f, 0.135f, 0.016f, 210, 160, 60);

        glBegin(GL_TRIANGLES);                // Cap
        setTimeColor(255, 255, 255);
        glVertex2f(-0.040f, 0.245f);
        glVertex2f( 0.040f, 0.245f);
        glVertex2f( 0.000f, 0.310f);
        glEnd();

        setTimeColor(255, 204, 153);          // Arm holding basket
        glBegin(GL_LINES);
        glVertex2f(-0.025f, 0.165f);
        glVertex2f(-0.050f, 0.120f);
        glEnd();
        glPopMatrix();
    }

    // ---- Children Flying Kites (Day) -> Lowering Kites & Entering House (Evening) ----
    GLfloat childStartX[2] = {-0.82f, -0.55f};
    GLfloat childWalkDur[2] = {125.0f, 90.0f};
    int shirtR[2] = {255, 0}, shirtG[2] = {0, 0}, shirtB[2] = {0, 255};
    GLfloat kiteBaseX[2] = {-0.78f, -0.52f};
    GLfloat kiteBaseY[2] = { 0.56f,  0.42f};
    int kiteR[2] = {255, 200}, kiteG[2] = {128, 0}, kiteB[2] = {0, 200};

    for(k = 0; k < 2; k++){
        GLfloat cxPos = childStartX[k];
        GLfloat cyPos = -0.62f + jump;
        bool childWalking = false;
        bool childInside = false;

        if(frame >= 510){
            GLfloat walkT = (frame - 510) / childWalkDur[k];
            if(walkT >= 1.0f){
                childInside = true;
            }else{
                childWalking = true;
                cxPos = childStartX[k] + walkT * (-0.255f - childStartX[k]);
                cyPos = -0.62f + walkT * (-0.26f - (-0.62f)) + 0.007f * fabs(sin(tick * 5.0f + k));
            }
        }

        if(!childInside){
            glPushMatrix();
            glTranslatef(cxPos, cyPos, 0.0f);
            glBegin(GL_QUADS);
            setTimeColor(30, 30, 120);
            glVertex2f(-0.025f, 0.00f);
            glVertex2f( 0.025f, 0.00f);
            glVertex2f( 0.025f, 0.06f);
            glVertex2f(-0.025f, 0.06f);

            setTimeColor(shirtR[k], shirtG[k], shirtB[k]);
            glVertex2f(-0.025f, 0.06f);
            glVertex2f( 0.025f, 0.06f);
            glVertex2f( 0.025f, 0.16f);
            glVertex2f(-0.025f, 0.16f);
            glEnd();
            drawCircleShaded(0.0f, 0.195f, 0.032f, 255, 204, 153);

            setTimeColor(255, 204, 153);
            glBegin(GL_LINES);
            if(childWalking){
                glVertex2f(0.025f, 0.145f);
                glVertex2f(0.045f, 0.095f);
            }else{
                glVertex2f(0.025f, 0.145f);
                glVertex2f(0.055f, 0.225f);
            }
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

            // Kite string and diamond (pulled down & put away between frame 460 and 510)
            if(frame < 510){
                GLfloat reelT = (frame >= 460) ? (frame - 460) / 50.0f : 0.0f;
                GLfloat kiteScale = 1.0f - reelT * 0.75f;
                GLfloat fullKx = kiteBaseX[k] + 0.04f * sin(tick + k * 1.0f);
                GLfloat fullKy = kiteBaseY[k];
                GLfloat hx = cxPos + 0.055f;
                GLfloat hy = cyPos + 0.225f;
                GLfloat kx = fullKx + reelT * (hx - fullKx);
                GLfloat ky = fullKy + reelT * (hy - fullKy);

                setTimeColor(30, 30, 30);
                glBegin(GL_LINE_STRIP);
                for(i = 0; i <= 20; i++){
                    GLfloat s = i / 20.0f;
                    glVertex2f(hx + s * (kx - hx) + (1.0f - reelT) * 0.04f * sin(PI * s),
                               hy + s * (ky - hy));
                }
                glEnd();

                glPushMatrix();
                glTranslatef(kx, ky, 0.0f);
                glScalef(kiteScale, kiteScale, 1.0f);
                glRotatef(12.0f * sin(tick * 1.3f), 0.0f, 0.0f, 1.0f);
                setTimeColor(kiteR[k], kiteG[k], kiteB[k]);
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
        }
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

    // ---- Flying Birds (fly off before dark night) ----
    if(dcolor < 2 && birdx < 1.48f){
        GLfloat birdOffsetsX[3] = {0.0f, -0.22f, -0.38f};
        GLfloat birdOffsetsY[3] = {0.75f, 0.67f, 0.80f};
        for(i = 0; i < 3; i++){
            glPushMatrix();
            glTranslatef(birdx + birdOffsetsX[i], birdOffsetsY[i] + 0.025f * sin(tick + i), 0.0f);

            glPushMatrix();
            glRotatef(flap, 0.0f, 0.0f, 1.0f);
            setTimeColor(40, 40, 40);
            glBegin(GL_TRIANGLES);
            glVertex2f(0.0f, -0.014f);
            glVertex2f(0.085f, 0.0f);
            glVertex2f(0.0f,  0.014f);
            glEnd();
            glPopMatrix();

            glPushMatrix();
            glRotatef(-flap, 0.0f, 0.0f, 1.0f);
            setTimeColor(40, 40, 40);
            glBegin(GL_TRIANGLES);
            glVertex2f( 0.0f,  -0.014f);
            glVertex2f( 0.0f,   0.014f);
            glVertex2f(-0.085f, 0.0f);
            glEnd();
            glPopMatrix();

            drawCircleShaded(0.0f, 0.0f, 0.018f, 40, 40, 40);
            glPopMatrix();
        }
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
            if(frame >= 1050){
                frame = 0;
                birdx = -1.25f;
            }
        }

        cloudx1 += 0.0018f;
        if(cloudx1 > 1.25f) cloudx1 = -1.35f;

        cloudx2 += 0.0012f;
        if(cloudx2 > 1.25f) cloudx2 = -1.35f;

        // Birds fly across in Day; during Evening they keep flying off-screen and don't wrap
        birdx += (frame >= 460) ? 0.011f : 0.0055f;
        if(frame < 460 && birdx > 1.65f){
            birdx = -1.25f;
        }

        // Day -> Evening/Sunset -> Dark Night transitions (following demoCodeSir.txt structure)
        if(frame < 460){
            dcolor = 0;
            suny = 0.0f;
            moony = -1.25f;
        }
        else if(frame < 680){
            dcolor = 1;
            GLfloat sunT = (frame - 460) / 220.0f;
            suny = -1.15f * sunT;
            moony = -0.35f;
        }
        else{
            dcolor = 2;
            suny = -1.15f;
            GLfloat moonT = (frame - 680) / 150.0f;
            if(moonT > 1.0f) moonT = 1.0f;
            moony = -0.30f + moonT * 1.08f; // Rises from behind horizon to 0.78f
        }
    }

    // If day (demoCodeSir.txt style)
    if(dcolor == 0){
        sx1 = 165; sx2 = 222; sx3 = 250;
        sy1 = 95;  sy2 = 185; sy3 = 242;
        lr = 71;   lg = 176;  lb = 69;
        lr2 = 55;  lg2 = 152; lb2 = 55;
        rr = 24;   rg = 120;  rb = 215;
        rr2 = 12;  rg2 = 82;  rb2 = 172;
        shadeR = 1.0f; shadeG = 1.0f; shadeB = 1.0f;
    }
    // If evening / sunset
    if(dcolor == 1){
        GLfloat t = (frame - 460) / 220.0f;
        if(t < 0.0f) t = 0.0f;
        if(t > 1.0f) t = 1.0f;

        sx1 = lerpInt(255, 190, t);
        sx2 = lerpInt(155, 72,  t);
        sx3 = lerpInt(82,  48,  t);
        sy1 = lerpInt(118, 28,  t);
        sy2 = lerpInt(88,  22,  t);
        sy3 = lerpInt(162, 68,  t);

        lr  = lerpInt(65, 38, t);  lg  = lerpInt(136, 86, t);  lb  = lerpInt(55, 38, t);
        lr2 = lerpInt(48, 28, t);  lg2 = lerpInt(114, 68, t);  lb2 = lerpInt(44, 30, t);
        rr  = lerpInt(78, 34, t);  rg  = lerpInt(86,  48, t);  rb  = lerpInt(142, 92, t);
        rr2 = lerpInt(38, 18, t);  rg2 = lerpInt(56,  30, t);  rb2 = lerpInt(108, 66, t);

        shadeR = 0.92f - 0.34f * t;
        shadeG = 0.74f - 0.30f * t;
        shadeB = 0.68f - 0.16f * t;
    }
    // If dark night (demoCodeSir.txt style)
    if(dcolor == 2){
        sx1 = 5;  sx2 = 10; sx3 = 28;
        sy1 = 0;  sy2 = 0;  sy3 = 8;
        lr = 24;  lg = 68;  lb = 30;
        lr2 = 16; lg2 = 48; lb2 = 22;
        rr = 14;  rg = 40;  rb = 82;
        rr2 = 8;  rg2 = 24; rb2 = 54;
        shadeR = 0.34f; shadeG = 0.38f; shadeB = 0.50f;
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

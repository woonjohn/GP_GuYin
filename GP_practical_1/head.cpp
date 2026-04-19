#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <math.h>

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "GLU32.lib")
#pragma comment(lib, "winmm.lib")

#define WINDOW_TITLE "Gu Yin - Face Rendering Test Environment"
#define PI 3.14159265f

GLuint loadBMP(const char* filename) {
    HBITMAP hBMP = (HBITMAP)LoadImageA(NULL, filename, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
    if (!hBMP) return 0;

    BITMAP bmp;
    GetObject(hBMP, sizeof(BITMAP), &bmp);

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    // Filter for smoothness
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, bmp.bmWidth, bmp.bmHeight, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);

    DeleteObject(hBMP);
    return texID;
}

// ============================================================
//  Camera & Global State
// ============================================================
float camYaw = 0.0f;
float camPitch = 20.0f;
float camDist = 2.0f; // ZOOMED IN BY DEFAULT FOR HEAD TESTING
bool  usePersp = true;
bool  mouseDown = false;
int   lastMouseX = 0;
int   lastMouseY = 0;
bool  lightOn = true;
GLuint texSkin = 0;
GLuint texIce = 0;
GLUquadricObj* quad = NULL;
GLfloat lightPos[4] = { 3.0f, 6.0f, 4.0f, 1.0f };

// ---  TEMP ROTATION TRACKERS ---
float testRotY = 0.0f;
float testRotX = 0.0f;


// ============================================================
//  Environment Setup
// ============================================================
void setProjection() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Assuming 800x800 window
    float aspect = 1.0f;
    if (usePersp) {
        gluPerspective(45.0f, aspect, 0.1f, 100.0f);
    }
    else {
        float halfW = camDist * aspect * 0.4f;
        float halfH = camDist * 0.4f;
        glOrtho(-halfW, halfW, -halfH, halfH, 0.1f, 100.0f);
    }
    glMatrixMode(GL_MODELVIEW);
}

void setLighting() {
    if (!lightOn) { glDisable(GL_LIGHTING); return; }
    GLfloat ambLight[] = { 0.2f, 0.2f, 0.25f, 1.0f };
    GLfloat diffLight[] = { 0.85f, 0.90f, 1.00f, 1.0f };
    GLfloat specLight[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specLight);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
}

void applyCamera() {
    float pitchRad = camPitch * PI / 180.0f;
    float yawRad = camYaw * PI / 180.0f;
    float eyeX = camDist * cosf(pitchRad) * sinf(yawRad);
    float eyeY = camDist * sinf(pitchRad);
    float eyeZ = camDist * cosf(pitchRad) * cosf(yawRad);
    // Looking at the origin (where we will build the head)
    gluLookAt(eyeX, eyeY, eyeZ, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
}

// ============================================================
//  PROCEDURAL HEAD MESH
// ============================================================
void drawBaseHead() {
    const int stacks = 30;
    const int slices = 30;
    const float radius = 0.20f;

    bool useTex = (texSkin != 0);
    if (useTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
        glColor3f(1.0f, 1.0f, 1.0f); // Reset color so texture isn't tinted
    }

    for (int i = 0; i < stacks; i++) {
        float phi1 = PI * (float)i / stacks;
        float phi2 = PI * (float)(i + 1) / stacks;

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; j++) {
            float theta = -PI + (2.0f * PI * (float)j / slices);

            for (int k = 0; k < 2; k++) {
                float phi = (k == 0) ? phi1 : phi2;

                // ---- 1. BASE SPHERE MATH  ----
                float vx = radius * sinf(phi) * sinf(theta);
                float vy = radius * cosf(phi);
                float vz = radius * sinf(phi) * cosf(theta);

                // ---- 2. EGG STRETCH ----
                vy *= 1.12f;

                // =========================================================
                // ---- 3. CROWN EXPANSION (NEW  fixes the pinched top) ----
                //
                // crownBlend: 1.0 at very top, fades to 0 at equator.
                // We use the RAW vy (before any pinch) to measure height.
                // The threshold 0.18f is the "start of crown zone" in world
                // space after the 1.2 stretch (radius*1.2 = 0.24 max vy).
                //
                // crownExpand = how much extra width to add at the crown.
                // 0.35 = 35% wider at the very top, 0% at equator.
                // =========================================================
                float crownExpand = 0.35f;
                float crownBlend = 0.0f;
                if (vy > 0.0f) {
                    // Remap: vy goes from 0 (equator) to 0.24 (top crown)
                    // crownBlend: 0 at equator --> 1 at top
                    crownBlend = vy / (radius * 1.2f); // 0→1
                    if (crownBlend > 1.0f) crownBlend = 1.0f;
                    crownBlend = crownBlend * crownBlend; // square = ease-in
                }
                float crownMult = 1.0f + crownExpand * crownBlend;
                vx *= crownMult;

                // =========================================================
                // THE MODULAR DEFORMATION SLIDERS 
                // =========================================================

                // --- GLOBAL Z-AXIS FLATTENING (Fixes the Oval Side Profile) ---
                float flatFrontTotal = 0.63f; // Squish the entire front face (1.0 is round, lower is flatter)
                float flatBackTotal = 1.0f; // Squish the entire back skull (Try 0.85f to start)

                // --- THE "SKINNIER FACE" CONTROLS (Middle part) ---
                float midFaceNarrow = 0.15f;
                float frontCheekDent = 0.18f;

                // --- THE JAW TAPER (Lower part) ---
                float pinch50 = 0.12f; // 40-50% zone (Right below the equator)
                float pinch40 = 0.08f; // 30-40% zone (Upper cheeks)
                float pinch30 = 0.15f; // 20-30% zone (Mid cheeks)
                float pinch20 = 0.25f; // 10-20% zone (Jawline)
                float pinch10 = 0.18f; // 0-10%  zone (Chin tip)

                float backWidthPinchRatio = 0.1f;

                // --- THE Z-AXIS DEPTH CONTROLS ---
                float flattenFrontBottom = 0.3f;
                float expandBackTop = 0.35f;  // Keeps the back skull ound

                // =========================================================

                float frontBlend = cosf(theta);
                float frontWeight = (frontBlend + 1.0f) / 2.0f;

                float activeFlatnessZ = (flatFrontTotal * frontWeight) + (flatBackTotal * (1.0f - frontWeight));
                vz *= activeFlatnessZ;

                // --- A) MIDDLE WIDTH PINCH (Temples & Cheeks) ---
                float totalWidthPinch = 0.0f;
                if (vy < 0.15f && vy > -0.10f) {
                    // Only apply temple pinch ABOVE the equator now, so it doesn't clash with our new pinch50
                    float midPercent = (vy > 0.0f) ? (1.0f - (vy / 0.15f)) : (1.0f - (vy / -0.10f));
                    float smoothMid = sinf(midPercent * (PI / 2.0f));
                    totalWidthPinch += smoothMid * midFaceNarrow;
                }

                // --- B) LOWER JAW PINCH (5 ADDITIVE LAYERS) ---
                // We now taper from the exact equator (0.0f) all the way down (-0.24f)
                if (vy < 0.0f) {
                    if (vy >= -0.05f) {
                        // Zone 5: 40% to 50%
                        float drop = (0.0f - vy) / 0.05f;
                        totalWidthPinch += drop * pinch50;
                    }
                    else if (vy >= -0.10f) {
                        // Zone 4: 30% to 40%
                        float drop = (-0.05f - vy) / 0.05f;
                        totalWidthPinch += pinch50 + (drop * pinch40);
                    }
                    else if (vy >= -0.15f) {
                        // Zone 3: 20% to 30%
                        float drop = (-0.10f - vy) / 0.05f;
                        totalWidthPinch += pinch50 + pinch40 + (drop * pinch30);
                    }
                    else if (vy >= -0.20f) {
                        // Zone 2: 10% to 20%
                        float drop = (-0.15f - vy) / 0.05f;
                        totalWidthPinch += pinch50 + pinch40 + pinch30 + (drop * pinch20);
                    }
                    else {
                        // Zone 1: Bottom 10%
                        float drop = (-0.20f - vy) / 0.04f;
                        totalWidthPinch += pinch50 + pinch40 + pinch30 + pinch20 + (drop * pinch10);
                    }
                }

                // Apply the combined Width Squeeze globally
                float activeRatio = backWidthPinchRatio + (frontWeight * (1.0f - backWidthPinchRatio));
                vx *= (1.0f - (totalWidthPinch * activeRatio));

                // --- C) THE FRONT-ONLY DEFORMATIONS ---
                if (frontBlend > 0.0f) {

                    // 1. The "Skinny Cheek" Dent
                    if (vy < 0.10f && vy > -0.15f) {
                        float cheekPercent = (vy > 0.0f) ? (1.0f - (vy / 0.10f)) : (1.0f - (vy / -0.15f));
                        vx *= (1.0f - (cheekPercent * frontCheekDent * frontBlend));
                    }

                    // 2. Flatten lower front face (Jaw plane)
                    if (vy < 0.0f) {
                        float drop = (0.0f - vy) / 0.24f;
                        vz *= (1.0f - (drop * flattenFrontBottom));
                    }
                }
                // --- D) THE BACK-ONLY DEFORMATIONS ---
                else {
                    float drop = (0.24f - vy) / 0.48f;
                    float stretch = expandBackTop * (1.0f - drop);
                    vz *= 1.0f + (stretch * (-frontBlend));
                }

                // 4. NORMALS
                float nx = vx;
                float ny = vy / 1.2f;
                float nz = vz / activeFlatnessZ;
                float len = sqrtf(nx * nx + ny * ny + nz * nz);
                glNormal3f(nx / len, ny / len, nz / len);

                glVertex3f(vx, vy, vz);
            }
        }
        glEnd();
    }
    if (useTex) glDisable(GL_TEXTURE_2D);
}
void drawEar(float side) {
    bool useTex = (texSkin != 0);
    if (useTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.89f, 0.82f, 0.78f);
    }
    
    glPushMatrix();

    glTranslatef(side * 0.18f, -0.015f, -0.08f);

    // 1. Y-Axis: Rotate slightly inward toward the face
    glRotatef(side * -15.0f, 0.0f, 1.0f, 0.0f);

    // 2. Z-Axis: Roll the ear so the bottom lobe tucks securely against the jaw
    glRotatef(side * -15.0f, 0.0f, 0.0f, 1.0f);

    // 3. X-Axis: Tilt backward anatomically
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);

    // Thinned out
    glScalef(0.015f, 0.07f, 0.04f);

    gluSphere(quad, 1.0f, 12, 12);

    glPopMatrix();

    if (useTex) glDisable(GL_TEXTURE_2D);
}

void drawEyebrows() {
    // 1. Dark Hair/Brow Color (beige)
    glColor3f(0.812f, 0.74f, 0.74f);

    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue;

        glPushMatrix();

        // Position: Above the eye level (EYE_Y was 0.022f)
        // Positioned slightly forward (Z) to sit on the brow ridge
        glTranslatef(side * 0.05f, 0.085f, 0.125);

        // 2. The "Angry/Heroic" Tilt
        // -side * 20.0f tilts the inner edges down and outer edges up
        glRotatef(-side * -20.0f, 0.0f, 0.0f, 1.0f);

        // Point the cylinder outward toward the temples
        glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);

        // 3. Draw the brow
        // Tapered: thicker at the start (0.006f), thinner at the end (0.002f)
        gluCylinder(quad, 0.006f, 0.002f, 0.075f, 8, 1);

        // Smooth out the inner corner with a tiny sphere
        glPushMatrix();
        gluSphere(quad, 0.0061f, 8, 8);
        glPopMatrix();

        glPopMatrix();
    }
}

void drawPolygonalEyes() {
    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue;

        glPushMatrix();
        // 1. POSITIONING: Match concept spacing
        glTranslatef(side * 0.09f, 0.033f, 0.123f);
        glRotatef(side * 17.0f, 0.0f, 0.0f, 1.0f); // Aggressive tilt

        // --- LAYER 1: POLYGONAL SCLERA (White) ---
        // We define 4 custom points to create a sharp "Diamond/Leaf" eye shape
        glColor3f(1.0f, 1.0f, 1.0f);
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(side * -0.06f, 0.0f, 0.0f);   // Inner Corner (Sharp)
        glVertex3f(side * -0.03f, 0.025f, 0.005f); // Top Lid Peak
        glVertex3f(side * 0.06f, 0.015f, 0.0f);   // Outer Corner (Angled Up)
        glVertex3f(0.0f, -0.022f, 0.005f); // Bottom Lid
        glEnd();
        
        //SHARP BLACK EYELINER ---

        glPushAttrib(GL_LINE_BIT); // Save current line settings
        glLineWidth(2.0f);         // Make the eyeliner thick and bold
        glColor3f(0.0f, 0.0f, 0.0f); // Pure black

        glBegin(GL_LINE_STRIP);
        // Start from the Top Lid Peak (skipping inner corner)
        glVertex3f(side * -0.03f, 0.025f, 0.006f);
        // Draw to the Outer Corner (defining the sharp wing)
        glVertex3f(side * 0.06f, 0.015f, 0.006f);
        // (Optional) End just slightly past the outer corner toward the bottom lid
        // for a "winged" look, but do NOT return to vertex 0 or 3.
        glEnd();
        glPopAttrib();

        glPopMatrix();

        glPushMatrix();
        glTranslatef(side * 0.095f, 0.035f, 0.123f);
        glRotatef(side * 12.0f, 0.0f, 0.0f, 1.0f);
        // =========================================================
        // --- FIXED: LARGE "STICKY" FLAT-TOP IRIS ---
        // =========================================================
        glColor3f(0.55f, 0.75f, 0.90f);
        glPushMatrix();
        // Move upward so the top edge aligns with the eyeliner at 0.025f
        glTranslatef(side * -0.004f, 0.018f, 0.008f);

        glBegin(GL_POLYGON);
        float irisRadius = 0.031f; // INCREASED from 0.022f for a larger gaze
        int segments = 16;
        for (int i = 0; i <= segments; i++) {
            float angle = PI + (float)i / segments * PI;
            float vx = cosf(angle) * irisRadius * 1.15f;
            float vy = sinf(angle) * irisRadius * 0.95f;

            // CLAMP: This makes the top edge flat and "sticky" to the upper lid
            // Adjusted to 0.018f to account for the larger radius scale
            if (vy > 0.018f) vy = 0.018f;

            glVertex2f(vx, vy);
        }
        glEnd();
        glPopMatrix();

        // =========================================================
        // --- FIXED: LARGE "STICKY" FLAT-TOP PUPIL ---
        // =========================================================
        glColor3f(0.0f, 0.0f, 0.0f);
        glPushMatrix();
        glTranslatef(side * -0.005f, 0.015f, 0.012f);

        glBegin(GL_POLYGON);
        float pupilRadius = 0.013f; // INCREASED from 0.009f
        for (int i = 0; i <= segments; i++) {
            float angle = PI + (float)i / segments * PI;
            float vx = cosf(angle) * pupilRadius * 0.95f;
            float vy = sinf(angle) * pupilRadius * 1.15f;

            // Clamp follows the iris to maintain the fierce look
            if (vy > 0.008f) vy = 0.008f;

            glVertex2f(vx, vy);
        }
        glEnd();
        glPopMatrix();

        glPopMatrix();
        
    }
}

// ============================================================
//  drawNose()
//  Call this inside your head glPushMatrix block, after the
//  head sphere. All coords are in world space matching your
//  head centre at (0, 2.80, 0).
//
//  Structure:
//    - Bridge ridge  : slim tapered cylinder top-to-tip
//    - Tip           : small sphere, slightly wide
//    - Left alar     : sphere flared outward (left wing of nose)
//    - Right alar    : sphere flared outward (right wing)
//    - V-groove      : two tiny dark cylinders angled inward
//                      forming the visible V-shape underside
// ============================================================
void drawNose()
{
    // ---- BRIDGE: slim ridge from brow down to tip ----
    bool useTex = (texSkin != 0);
    if (useTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
        glColor3f(1.0f, 1.0f, 1.0f); // Prevents skin color from tinting the texture
    }
    else {
        glColor3f(0.88f, 0.80f, 0.73f);
    }
    glPushMatrix();
    glTranslatef(0.0f, 0.010f, 0.14f);  // bridge top
    glRotatef(-100.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.016f, 0.009f, 0.046f, 3, 8);
    glPopMatrix();

    if (useTex) glDisable(GL_TEXTURE_2D);
}

void drawMouth() {
    // 1. Soft Rose Lip Color
    glColor3f(0.66f, 0.47f, 0.47f);

    glScalef(0.8f, 1.0f, 1.2f);
    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue; // Safety

        glPushMatrix();

        // Move to the center of the mouth area below the nose
        glTranslatef(0.0f, -0.09f, 0.09f);

        // 2. Rotate to create the "M" peak
        // Using -side * 12.0f ensures the left tilts up and right tilts up towards the middle
        glRotatef(-side * 1.0f, 0.0f, 0.0f, 1.0f);

        // Point the cylinder outward from the center
        glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);

        // 3. Draw half of the upper lip
        // (baseRadius, topRadius, height, slices, stacks)
        gluCylinder(quad, 0.005f, 0.002f, 0.045f, 8, 1);

        // Add a tiny sphere at the center point (the philtrum) to join them smoothly
        glPushMatrix();
        gluSphere(quad, 0.0051f, 8, 8);
        glPopMatrix();

        glPopMatrix();
    }
}

void drawMouthBottom() {
    // 1. Darker lip colour
    glColor3f(0.58f, 0.42f, 0.42f);

    glScalef(0.65f, 0.65f, 1.2f);
    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue; // Safety

        glPushMatrix();

        // Move to the center of the mouth area below the nose
        glTranslatef(0.0f, -0.14f, 0.09f);

        // 2. Rotate to create the "M" peak
        // Using -side * 12.0f ensures the left tilts up and right tilts up towards the middle
        glRotatef(-side * 1.0f, 0.0f, 0.0f, 1.0f);

        // Point the cylinder outward from the center
        glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);

        // 3. Draw half of the upper lip
        // (baseRadius, topRadius, height, slices, stacks)
        gluCylinder(quad, 0.005f, 0.002f, 0.045f, 8, 1);

        // Add a tiny sphere at the center point (the philtrum) to join them smoothly
        glPushMatrix();
        gluSphere(quad, 0.0051f, 8, 8);
        glPopMatrix();

        glPopMatrix();
    }
}

void drawBladePrism(float baseW, float baseD, float tipW, float tipD, float length)
{
    float bx = baseW * 0.5f, bz = baseD * 0.5f;
    float tx = tipW * 0.5f, tz = tipD * 0.5f;

    glBegin(GL_QUADS);
    // Front face  (texture maps U=0->1 across width, V=0->1 up length)
    glNormal3f(0, 0, 1);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-bx, 0, bz);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(bx, 0, bz);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(tx, length, tz);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-tx, length, tz);
    // Back face
    glNormal3f(0, 0, -1);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(bx, 0, -bz);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-bx, 0, -bz);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-tx, length, -tz);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(tx, length, -tz);
    // Left face
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-bx, 0, -bz);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-bx, 0, bz);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-tx, length, tz);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-tx, length, -tz);
    // Right face
    glNormal3f(1, 0, 0);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(bx, 0, bz);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(bx, 0, -bz);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(tx, length, -tz);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(tx, length, tz);
    glEnd();
    // Base cap
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(-bx, 0, bz);
    glTexCoord2f(1, 0); glVertex3f(-bx, 0, -bz);
    glTexCoord2f(1, 1); glVertex3f(bx, 0, -bz);
    glTexCoord2f(0, 1); glVertex3f(bx, 0, bz);
    glEnd();
    // Tip cap
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(-tx, length, tz);
    glTexCoord2f(1, 0); glVertex3f(tx, length, tz);
    glTexCoord2f(1, 1); glVertex3f(tx, length, -tz);
    glTexCoord2f(0, 1); glVertex3f(-tx, length, -tz);
    glEnd();
}

void drawCrystalHorns() {
    // Icy Blue Crystal Color
    glColor3f(0.65f, 0.85f, 1.0f);

    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue;

        glPushMatrix();

        glScalef(1.7f, 1.7f, 1.7f);

        // 1. POSITIONING: On the forehead, aligned with the eyebrows
        glTranslatef(side * 0.12f, 0.18f, 0.03f);

        // 2. THE UPWARD GROWTH: Tilt them to point towards the sky
        glRotatef(side * -20.0f, 0.0f, 0.0f, 1.0f); // Tilt outward slightly
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);        // Tilt backward along the head
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);        // Tilt backward along the head

        // --- SHARD 1: The Main Vertical Spike ---
        glPushMatrix();
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        // baseW, baseD, tipW, tipD, length
        drawBladePrism(0.04f, 0.04f, 0.001f, 0.001f, 0.25f);
        glPopMatrix();

        // --- SHARD 2: Side Branch (Sharp Angle) ---
        glPushMatrix();
        glTranslatef(side * 0.01f, 0.05f, 0.0f);
        glRotatef(side * 35.0f, 0.0f, 0.0f, 1.0f);  // Branch out
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        drawBladePrism(0.03f, 0.03f, 0.001f, 0.001f, 0.18f);
        glPopMatrix();

        // --- SHARD 3: Small Base Spike ---
        glPushMatrix();
        glTranslatef(side * -0.015f, 0.02f, 0.02f);
        glRotatef(side * -15.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        drawBladePrism(0.025f, 0.025f, 0.001f, 0.001f, 0.10f);
        glPopMatrix();

        glPopMatrix();
    }
}

static void setHairMaterial()
{
    // Base silver-white hair color
    glColor3f(0.88f, 0.89f, 0.92f);

    GLfloat matAmb[] = { 0.55f, 0.55f, 0.58f, 1.0f };
    GLfloat matDiff[] = { 0.88f, 0.89f, 0.92f, 1.0f };
    GLfloat matSpec[] = { 0.40f, 0.40f, 0.44f, 1.0f }; // subtle hair sheen
    GLfloat matShin[] = { 18.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    glMaterialfv(GL_FRONT, GL_SHININESS, matShin);
}

static void setSkinMaterial()
{
    glColor3f(0.93f, 0.87f, 0.82f);
    GLfloat matAmb[] = { 0.50f, 0.45f, 0.42f, 1.0f };
    GLfloat matDiff[] = { 0.93f, 0.87f, 0.82f, 1.0f };
    GLfloat matSpec[] = { 0.15f, 0.12f, 0.10f, 1.0f };
    GLfloat matShin[] = { 8.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    glMaterialfv(GL_FRONT, GL_SHININESS, matShin);
}

static void setMetalMaterial()
{
    glColor3f(0.72f, 0.74f, 0.78f);
    GLfloat matAmb[] = { 0.30f, 0.30f, 0.32f, 1.0f };
    GLfloat matDiff[] = { 0.72f, 0.74f, 0.78f, 1.0f };
    GLfloat matSpec[] = { 0.80f, 0.80f, 0.85f, 1.0f }; // strong metallic spec
    GLfloat matShin[] = { 60.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    glMaterialfv(GL_FRONT, GL_SHININESS, matShin);
}

static void setGoldMaterial()
{
    glColor3f(0.88f, 0.76f, 0.38f);
    GLfloat matAmb[] = { 0.40f, 0.32f, 0.10f, 1.0f };
    GLfloat matDiff[] = { 0.88f, 0.76f, 0.38f, 1.0f };
    GLfloat matSpec[] = { 0.90f, 0.82f, 0.50f, 1.0f };
    GLfloat matShin[] = { 50.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    glMaterialfv(GL_FRONT, GL_SHININESS, matShin);
}

void drawHairLeaf(float length, float maxWidth, float curveDepth, float thickness) {
    int segments = 12;

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++) {
        float t1 = (float)i / segments;
        float t2 = (float)(i + 1) / segments;

        // The Sine Wave controls the taper at the root and the tip
        float s1 = sinf(t1 * PI);
        float s2 = sinf(t2 * PI);

        // Calculate the Left/Right Width
        float w1 = s1 * maxWidth;
        float w2 = s2 * maxWidth;

        // Calculate the inward curve wrapping around the skull
        float z1 = -(s1 * curveDepth);
        float z2 = -(s2 * curveDepth);

        // Calculate the downward drop
        float y1 = -length * t1;
        float y2 = -length * t2;

        // NEW: Calculate the Forward/Backward Thickness!
        float th1 = s1 * thickness;
        float th2 = s2 * thickness;

        // --- FACE 1: Front-Left ---
        // Normals point left, slightly up, and forward to catch the studio light
        glNormal3f(-0.7f, 0.3f, 0.7f);
        glVertex3f(-w1, y1, z1);           // Left Edge
        glVertex3f(0.0f, y1, z1 + th1);    // Front Center Ridge
        glVertex3f(0.0f, y2, z2 + th2);
        glVertex3f(-w2, y2, z2);

        // --- FACE 2: Front-Right ---
        glNormal3f(0.7f, 0.3f, 0.7f);
        glVertex3f(0.0f, y1, z1 + th1);    // Front Center Ridge
        glVertex3f(w1, y1, z1);            // Right Edge
        glVertex3f(w2, y2, z2);
        glVertex3f(0.0f, y2, z2 + th2);

        // --- FACE 3: Back-Right ---
        glNormal3f(0.7f, 0.3f, -0.7f);
        glVertex3f(w1, y1, z1);            // Right Edge
        glVertex3f(0.0f, y1, z1 - th1);    // Back Center Ridge
        glVertex3f(0.0f, y2, z2 - th2);
        glVertex3f(w2, y2, z2);

        // --- FACE 4: Back-Left ---
        glNormal3f(-0.7f, 0.3f, -0.7f);
        glVertex3f(0.0f, y1, z1 - th1);    // Back Center Ridge
        glVertex3f(-w1, y1, z1);           // Left Edge
        glVertex3f(-w2, y2, z2);
        glVertex3f(0.0f, y2, z2 - th2);
    }
    glEnd();
}

void drawHairStrands() {
    setHairMaterial();

    int numChunks = 36;         // INCREASED: More strands to cover the full head
    float startAngle = 0.0f;    // Full 360 rotation
    float endAngle = 360.0f;

    for (int i = 0; i <= numChunks; i++) {
        float percent = (float)i / numChunks;
        float currentAngle = startAngle + (percent * (endAngle - startAngle));

        glPushMatrix();

        // =========================================================
        // --- FIXED: CROWN ANCHOR POINT ---
        // =========================================================
        // Move to the very top of the head (0.24f height on the egg skull)
        glTranslatef(0.0f, 0.3f, 0.0f);

        // 2. Fan them out 360 degrees around the Y-axis
        glRotatef(currentAngle, 0.0f, 1.0f, 0.0f);

        float tiltHair = 15.0f;

        if (currentAngle > 220.0f && currentAngle < 300.0f) {
            glRotatef(-39.0f, 0.0f, 0.0f, 1.0f);
            tiltHair = 7.0f;
        }

        if (currentAngle > 60.0f && currentAngle < 120.0f) {
            glRotatef(39.0f, 0.0f, 0.0f, 1.0f);
            tiltHair = 10.0f;
        }

        if (currentAngle > 120 && currentAngle < 140.0f) {
            glRotatef(20.0f, 0.0f, 0.0f, 1.0f);
            tiltHair = 10.0f;
        }

        if (currentAngle > 210.0f && currentAngle < 230.0f) {
            glRotatef(-30.0f, 0.0f, 0.0f, 1.0f);
            tiltHair = 3.0f;
        }

        float length = 0.45f;
        if (currentAngle > 140.0f && currentAngle < 220.0f) length = 0.15f; // Short Bangs

        if (currentAngle > 320.0f || currentAngle < 40.0f) {
            length = 0.55f; // Extra long for the trailing back hair
            tiltHair = 30.0f;
        }
        
        // 3. SHAPING THE FLOW:
        // This tilt makes the hair follow the curve of the skull downward
        glRotatef(tiltHair, 1.0f, 0.0f, 0.0f);

        // 4. Forehead/Side logic: 
        // If the strand is near the front (Angle 160-200), we make it shorter
        // so it doesn't cover the eyes like a curtain.


        // Subtle color variance for depth
        float shade = (i % 2 == 0) ? 0.90f : 0.84f;
        glColor3f(shade, shade * 1.02f, shade * 1.05f);

        // Draw the leaf! (Length, Width, Curve Depth, Thickness)
        drawHairLeaf(length, 0.07f, 0.15f, 0.03f);

        glPopMatrix();
    }
}

void drawHairBandAndBun() {
    // ==========================================
    // 1. PLACEMENT (Slide it onto the skull)
    // ==========================================
    float anchorY = 0.225f;     // LOWERED: Brings it down to physically touch the skull
    float anchorZ = -0.135f;     // ADJUSTED: Centers it on the back curve
    float pitchX = -118.0f;     // TILT: Adjusts the angle to sit flush

    // ==========================================
    // 2. SIZING (Smaller & Simpler)
    // ==========================================
    float bandRadius = 0.07f;   // SHRUNK: Much narrower, sleek metal band
    float bandHeight = 0.04f;  // Thickness of the band itself

    glPushMatrix();

    // 1. Move the assembly to the skull
    glTranslatef(0.0f, anchorY, anchorZ);
    glRotatef(pitchX, 1.0f, 0.0f, 0.0f);

    // 2. THE GOLDEN EDGE
    setGoldMaterial();
    gluCylinder(quad, bandRadius + 0.003f, bandRadius + 0.003f, 0.01f, 24, 2);

    // 3. THE SILVER METAL BAND
    setMetalMaterial();
    glTranslatef(0.0f, 0.0f, 0.01f);
    gluCylinder(quad, bandRadius, bandRadius - 0.005f, bandHeight, 24, 2);

    // 4. THE SIMPLE HAIR BUN (Perfect Sphere)
    setHairMaterial();
    glColor3f(0.85f, 0.86f, 0.90f);

    // Move to the top edge of the metal band
    glTranslatef(0.0f, 0.0f, bandHeight);

    // Draw a pure, simple sphere. Its radius is mathematically locked to be 
    // exactly 0.005f smaller than the band, so it fits inside perfectly every time!
    gluSphere(quad, bandRadius - 0.005f, 24, 24);

    glPopMatrix();
}

static bool  idleOn = false;
static float idleTimer = 0.0f;

static void getSkullPoint(float theta, float eyeVY,
    float& outX, float& outY, float& outZ)
{
    const float radius = 0.20f;

    // Reconstruct what phi would produce this vy after egg stretch:
    float cosPhi = eyeVY / (radius * 1.12f);
    if (cosPhi > 1.0f) cosPhi = 1.0f;
    if (cosPhi < -1.0f) cosPhi = -1.0f;
    float phi = acosf(cosPhi);
    float sinPhi = sinf(phi);

    float vx = radius * sinPhi * sinf(theta);
    float vy = eyeVY;   // already the target height
    float vz = radius * sinPhi * cosf(theta);

    // Crown expansion (matches drawBaseHead crownExpand=0.35)
    float crownExpand = 0.35f;
    float crownBlend = 0.0f;
    if (vy > 0.0f) {
        crownBlend = vy / (radius * 1.2f);
        if (crownBlend > 1.0f) crownBlend = 1.0f;
        crownBlend = crownBlend * crownBlend;
    }
    vx *= (1.0f + crownExpand * crownBlend);
    // Note: crownMult only applied to vx in your latest code (not vz)

    // Z flattening
    float flatFrontTotal = 0.6f;
    float flatBackTotal = 1.0f;
    float frontBlend = cosf(theta);
    float frontWeight = (frontBlend + 1.0f) / 2.0f;
    float activeFlatnessZ = flatFrontTotal * frontWeight
        + flatBackTotal * (1.0f - frontWeight);
    vz *= activeFlatnessZ;

    // Middle width pinch
    float totalWidthPinch = 0.0f;
    float midFaceNarrow = 0.15f;
    if (vy < 0.15f && vy > -0.10f) {
        float midPercent = (vy > 0.0f)
            ? (1.0f - vy / 0.15f)
            : (1.0f - vy / -0.10f);
        float smoothMid = sinf(midPercent * (PI / 2.0f));
        totalWidthPinch += smoothMid * midFaceNarrow;
    }
    float backWidthPinchRatio = 0.1f;
    float activeRatio = backWidthPinchRatio
        + frontWeight * (1.0f - backWidthPinchRatio);
    vx *= (1.0f - totalWidthPinch * activeRatio);

    // Front-only cheek dent
    float frontCheekDent = 0.18f;
    if (frontBlend > 0.0f && vy < 0.10f && vy > -0.15f) {
        float cheekPercent = (vy > 0.0f)
            ? (1.0f - vy / 0.10f)
            : (1.0f - vy / -0.15f);
        vx *= (1.0f - cheekPercent * frontCheekDent * frontBlend);
    }

    // Back-only Z expansion
    if (frontBlend < 0.0f) {
        float expandBackTop = 0.35f;
        float drop = (0.24f - vy) / 0.48f;
        float stretch = expandBackTop * (1.0f - drop);
        vz *= 1.0f + stretch * (-frontBlend);
    }

    outX = vx;
    outY = vy;
    outZ = vz;
}


// ============================================================
//  drawFlowingTail()  
// ============================================================
static void drawFlowingTail(float width, float length, float timeOffset)
{
    const int SEG = 24;
    float waveSpeed = 1.75f, waveFreq = 2.8f;
    float maxAmp = 0.12f, xDrift = 0.06f;

    glBegin(GL_QUADS);
    for (int i = 0; i < SEG; i++)
    {
        float v1 = (float)i / SEG;
        float v2 = (float)(i + 1) / SEG;
        float y1 = -length * v1, y2 = -length * v2;

        float wave1 = v1 * waveFreq, wave2 = v2 * waveFreq;
        float timeMod = idleOn ? idleTimer * waveSpeed : 0.0f;

        float z1 = sinf(wave1 + timeMod + timeOffset) * (maxAmp * v1);
        float z2 = sinf(wave2 + timeMod + timeOffset) * (maxAmp * v2);
        float x1 = cosf(wave1 * 0.5f + timeMod * 0.8f + timeOffset) * (xDrift * v1);
        float x2 = cosf(wave2 * 0.5f + timeMod * 0.8f + timeOffset) * (xDrift * v2);

        float dz1 = cosf(wave1 + timeMod + timeOffset) * maxAmp * waveFreq * v1;
        float dz2 = cosf(wave2 + timeMod + timeOffset) * maxAmp * waveFreq * v2;

        glNormal3f(0.0f, -dz1, 1.0f);
        glVertex3f(-width + x1, y1, z1); glVertex3f(width + x1, y1, z1);
        glNormal3f(0.0f, -dz2, 1.0f);
        glVertex3f(width + x2, y2, z2); glVertex3f(-width + x2, y2, z2);
    }
    glEnd();
}



void drawBlindfold()
{
    // Silk material
    glColor3f(0.78f, 0.08f, 0.08f);
    GLfloat silkAmb[] = { 0.35f, 0.04f, 0.04f, 1.0f };
    GLfloat silkDiff[] = { 0.78f, 0.08f, 0.08f, 1.0f };
    GLfloat silkSpec[] = { 0.15f, 0.03f, 0.03f, 1.0f };
    GLfloat silkShin[] = { 6.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, silkAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, silkDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, silkSpec);
    glMaterialfv(GL_FRONT, GL_SHININESS, silkShin);

    //  PART 1 — BAND AS SKULL-SURFACE QUAD STRIP

    const int   SLICES = 32;
    const float EYE_Y = 0.022f;  // band center height (eye level)
    const float BAND_H = 0.055f;  // total band height (top-to-bottom)
    const float LIFT = 0.008f;  // how far band sits off skull surface
    const float LIFT_OUT = 0.011f;  // slightly more lift = visible thickness

    float vyTop = EYE_Y + BAND_H * 0.5f;
    float vyBot = EYE_Y - BAND_H * 0.5f;

    // Build the two rings of skull-surface points
    float topX[SLICES + 1], topY[SLICES + 1], topZ[SLICES + 1];
    float botX[SLICES + 1], botY[SLICES + 1], botZ[SLICES + 1];

    for (int j = 0; j <= SLICES; j++)
    {
        float theta = -PI + 2.0f * PI * (float)j / SLICES;

        float sx, sy, sz;

        // TOP RING
        getSkullPoint(theta, vyTop, sx, sy, sz);
        // Compute outward normal direction (approx = normalize position)
        float len = sqrtf(sx * sx + sy * sy + sz * sz) + 1e-6f;
        topX[j] = sx + (sx / len) * LIFT_OUT;
        topY[j] = sy + (sy / len) * LIFT_OUT;
        topZ[j] = sz + (sz / len) * LIFT_OUT;

        // BOTTOM RING
        getSkullPoint(theta, vyBot, sx, sy, sz);
        len = sqrtf(sx * sx + sy * sy + sz * sz) + 1e-6f;
        botX[j] = sx + (sx / len) * LIFT_OUT;
        botY[j] = sy + (sy / len) * LIFT_OUT;
        botZ[j] = sz + (sz / len) * LIFT_OUT;
    }

    // Draw the band as a quad strip around the full circumference
    glBegin(GL_QUAD_STRIP);
    for (int j = 0; j <= SLICES; j++)
    {
        // Normal: average of top and bot outward directions
        float nx = (topX[j] + botX[j]) * 0.5f;
        float ny = (topY[j] + botY[j]) * 0.5f;
        float nz = (topZ[j] + botZ[j]) * 0.5f;
        float nl = sqrtf(nx * nx + ny * ny + nz * nz) + 1e-6f;
        glNormal3f(nx / nl, ny / nl, nz / nl);

        glVertex3f(topX[j], topY[j], topZ[j]);
        glVertex3f(botX[j], botY[j], botZ[j]);
    }
    glEnd();

    // Top edge cap (thin strip so band doesn't look cut off)
    float inTopX[SLICES + 1], inTopZ[SLICES + 1];
    float inBotX[SLICES + 1], inBotZ[SLICES + 1];
    for (int j = 0; j <= SLICES; j++)
    {
        float theta = -PI + 2.0f * PI * (float)j / SLICES;
        float sx, sy, sz;

        getSkullPoint(theta, vyTop, sx, sy, sz);
        inTopX[j] = sx; inTopZ[j] = sz;

        getSkullPoint(theta, vyBot, sx, sy, sz);
        inBotX[j] = sx; inBotZ[j] = sz;
    }

    // Top edge face (connects outer top ring to inner top ring)
    glBegin(GL_QUAD_STRIP);
    for (int j = 0; j <= SLICES; j++) {
        glNormal3f(0, 1, 0);
        glVertex3f(topX[j], topY[j], topZ[j]);
        glVertex3f(inTopX[j], topY[j], inTopZ[j]);
    }
    glEnd();

    // Bottom edge face
    glBegin(GL_QUAD_STRIP);
    for (int j = 0; j <= SLICES; j++) {
        glNormal3f(0, -1, 0);
        glVertex3f(inBotX[j], botY[j], inBotZ[j]);
        glVertex3f(botX[j], botY[j], botZ[j]);
    }
    glEnd();


    //  PART 2 — FLOWING TAILS

    float bcX, bcY, bcZ;
    getSkullPoint(PI, 0.022f, bcX, bcY, bcZ);

    // Lift off skull surface (same as band's LIFT_OUT)
    float bLen = sqrtf(bcX * bcX + bcY * bcY + bcZ * bcZ) + 1e-6f;
    bcX += (bcX / bLen) * 0.012f;
    bcY += (bcY / bLen) * 0.012f;
    bcZ += (bcZ / bLen) * 0.012f;

    float tailWidth = 0.022f;
    float tailLength = 0.55f;

    // RIGHT tail — Z-roll fans right from band back-center
    glPushMatrix();
    glTranslatef(bcX, bcY, bcZ);          // anchor = band back-center
    glRotatef(20.0f, 0.0f, 0.0f, 1.0f); // fan right
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f); // lean backward against skull

    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);

    drawFlowingTail(tailWidth, tailLength, 0.0f);
    glPopMatrix();

    // LEFT tail — exact mirror
    glPushMatrix();
    glTranslatef(bcX, bcY, bcZ);          // same anchor point
    glRotatef(-20.0f, 0.0f, 0.0f, 1.0f); // fan left
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f); // same backward lean
    drawFlowingTail(tailWidth, tailLength, PI);
    glPopMatrix();
}



void drawFace() {
    bool useTex = (texSkin != 0);
    if (useTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    glPushMatrix();
    glRotatef(0.0f, 1.0f, 0.0f, 0.0f); // global head tilt 
    glPushMatrix();


    // 1. Hair strands

    // 2. Skull skin — covers hair roots naturally
    setSkinMaterial();
    drawBaseHead();

    if (texSkin != 0) glDisable(GL_TEXTURE_2D);
    drawEyebrows();
    drawPolygonalEyes();
    if (texSkin != 0) glEnable(GL_TEXTURE_2D);


    // Nose
    glPushMatrix();
    glScalef(1.4f, 1.4f, 1.4f);
    glTranslatef(0.0f, -0.04f, -0.04f);
    drawNose();
    glPopMatrix();
    // 3. Ears — on top of skull
    drawEar(1.0f);
    drawEar(-1.0f);

    if (useTex) glDisable(GL_TEXTURE_2D);
    //drawMouth();
    drawMouthBottom();
    if (useTex) glEnable(GL_TEXTURE_2D);

    // --- NEW: CRYSTAL SPYKE HORNS ---
    // Disable textures for horns to keep the ice color pure
    if (texSkin != 0) glDisable(GL_TEXTURE_2D);

    drawCrystalHorns();

    if (texSkin != 0) glEnable(GL_TEXTURE_2D);

    glPopMatrix();
    if (useTex) glDisable(GL_TEXTURE_2D);
}


// ============================================================
//  Main Display Loop
// ============================================================
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.15f, 0.15f, 0.20f, 1.0f); // Dark studio background

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();

    if (lightOn) glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // DRAW THE HEAD
    glPushMatrix();
    drawFace();
    drawHairStrands();
    drawHairBandAndBun();
    glPopMatrix();

    SwapBuffers(wglGetCurrentDC());
}

// ============================================================
//  Window Controls & Setup
// ============================================================
LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_DESTROY: PostQuitMessage(0); break;
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE: PostQuitMessage(0); break;
        case 'O': usePersp = false; setProjection(); break;
        case 'P': usePersp = true; setProjection(); break;
        case 'L': lightOn = !lightOn; setLighting(); break;


            // --- KIERA'S TEMP HEAD CONTROLS ---
        case 'H': testRotY -= 5.0f; break; // Spin Left (Y-axis)
        case 'J': testRotY += 5.0f; break; // Spin Right (Y-axis)
        case 'Y': testRotX -= 5.0f; break; // Tilt Left (Z-axis)
        case 'U': testRotX += 5.0f; break; // Tilt Right (Z-axis)
        case VK_SPACE:
            testRotY = 0.0f;
            testRotX = 0.0f;
            break;
        }
        break;
    case WM_LBUTTONDOWN:
        mouseDown = true;
        lastMouseX = LOWORD(lParam); lastMouseY = HIWORD(lParam);
        SetCapture(hWnd); break;
    case WM_LBUTTONUP:
        mouseDown = false; ReleaseCapture(); break;
    case WM_MOUSEMOVE:
        if (mouseDown) {
            int curX = LOWORD(lParam), curY = HIWORD(lParam);
            camYaw += (curX - lastMouseX) * 0.4f;
            camPitch -= (curY - lastMouseY) * 0.3f;
            if (camPitch > 89.0f) camPitch = 89.0f;
            if (camPitch < -89.0f) camPitch = -89.0f;
            lastMouseX = curX; lastMouseY = curY;
        }
        break;
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        camDist -= delta * 0.002f;
        if (camDist < 0.2f) camDist = 0.2f; // Let you zoom in REALLY close
        if (camDist > 10.0f) camDist = 10.0f;
        setProjection();
        break;
    }
    case WM_SIZE:
        glViewport(0, 0, LOWORD(lParam), HIWORD(lParam));
        setProjection(); break;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WindowProcedure, 0, 0,
                      GetModuleHandle(NULL), NULL, NULL, NULL, NULL, WINDOW_TITLE, NULL };
    RegisterClassEx(&wc);
    HWND hWnd = CreateWindow(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 800, NULL, NULL, wc.hInstance, NULL);
    HDC hdc = GetDC(hWnd);

    PIXELFORMATDESCRIPTOR pfd = { sizeof(PIXELFORMATDESCRIPTOR), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 24, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0 };
    SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd);
    HGLRC hglrc = wglCreateContext(hdc);
    wglMakeCurrent(hdc, hglrc);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);

    // --- NEW: Load the skin texture ---
    // Ensure "skin.bmp" is in your project folder or specify the path
    texSkin = loadBMP("Assets/skin.bmp");
    texIce = loadBMP("Assets/IceCrystal.bmp");
    if (texIce != 0) {
        glBindTexture(GL_TEXTURE_2D, texIce);
        // Repeat the ice pattern multiple times across each horn segment
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }

    setLighting();
    setProjection();
    ShowWindow(hWnd, nCmdShow);

    MSG msg;
    while (true) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg); DispatchMessage(&msg);
        }
        display();
    }
    return 0;
}
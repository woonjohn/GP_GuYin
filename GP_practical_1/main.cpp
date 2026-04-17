// ============================================================
//  Gu Yin - BMCS2173 Graphics Programming Assignment
//
//  CONTROLS:
//    Mouse left-drag          : Orbit camera (yaw / pitch)
//    Mouse scroll             : Zoom in / out
//    O                        : Orthographic projection
//    P                        : Perspective projection
//    Arrow Up / Down          : Raise / lower right arm
//    Arrow Left / Right       : Rotate torso left / right
//    1                        : Toggle idle animation (bob + robe sway)
//    2                        : Trigger attack animation (one swing)
//    H                        : Toggle halo spin
//    C                        : Cycle robe colour (white -> red -> blue)
//    T                        : Toggle texture on/off (robe + armour)
//    X                        : Toggle shadow on/off
//    L                        : Toggle lighting on / off
//    Space                    : Reset all poses to default
//    Esc                      : Exit
// ============================================================

#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <math.h>
#include <cmath>

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "GLU32.lib")
#pragma comment(lib, "winmm.lib")    // for timeGetTime()

#define WINDOW_TITLE "Gu Yin - BMCS2173 Graphics Programming"
#define PI 3.14159265f

// ============================================================
//  Camera state  (spherical coordinates)
// ============================================================
float camYaw = 30.0f;   // horizontal angle (degrees)
float camPitch = 20.0f;   // vertical   angle (degrees, clamped)
float camDist = 8.0f;   // distance from origin
bool  usePersp = true;      // true = perspective, false = ortho

// Mouse drag tracking
bool  mouseDown = false;
int   lastMouseX = 0;
int   lastMouseY = 0;

// ============================================================
//  Character pose
// ============================================================
float armAngle = 0.0f;    // right arm  (Arrow Up/Down)
float torsoAngle = 0.0f;    // torso yaw  (Arrow Left/Right)

// ============================================================
//  Animation
// ============================================================
bool  idleOn = true;
bool  attackOn = false;
bool  haloSpinOn = true;    // H key toggles halo rotation
float idleTimer = 0.0f;
float attackTimer = 0.0f;
float haloAngle = 0.0f;

// ============================================================
//  Customisation
// ============================================================
int   robeColour = 0;        // 0=white  1=red  2=blue
bool  lightOn = true;

// ============================================================
//  Texture  (Practical 7)
//  Two BMP textures: fabric for robe, metal for armour
//  Place these .bmp files in the same folder as your .exe
//    robe_fabric.bmp   - any white/silver fabric image
//    armour_metal.bmp  - any metal/steel image
// ============================================================
GLuint texRobe = 0;
GLuint texArmour = 0;
int    texMode = 0;   // 0=textured  1=colour only  (T key cycles)

GLuint loadBMP(const char* filename)
{
    HBITMAP hBMP = (HBITMAP)LoadImageA(
        NULL, filename, IMAGE_BITMAP, 0, 0,
        LR_LOADFROMFILE | LR_CREATEDIBSECTION);

    if (!hBMP) return 0;   // file not found - app still runs untextured

    BITMAP bmp;
    GetObject(hBMP, sizeof(BITMAP), &bmp);

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
        bmp.bmWidth, bmp.bmHeight,
        0, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    DeleteObject(hBMP);
    return texID;
}

// ============================================================
//  Shadow  (Practical 8 - squish projection shadow on y=0)
// ============================================================
GLfloat lightPos[4] = { 3.0f, 6.0f, 4.0f, 1.0f };
bool    shadowOn = false;   // X key toggles shadow //Initially = false

void buildShadowMatrix(GLfloat m[16], float lx, float ly, float lz)
{
    // Plane y=0, squish matrix from Practical 8 notes (column-major)
    m[0] = ly;  m[4] = -lx;  m[8] = 0;   m[12] = 0;
    m[1] = 0;   m[5] = 0;   m[9] = 0;   m[13] = 0;
    m[2] = 0;   m[6] = -lz;  m[10] = ly;  m[14] = 0;
    m[3] = 0;   m[7] = -1;   m[11] = 0;   m[15] = 0;
}

// ============================================================
//  Window dimensions
// ============================================================
int winW = 800;
int winH = 800;

// ============================================================
//  GLU quadric (shared for all spheres / cylinders)
// ============================================================
GLUquadricObj* quad = NULL;

// ============================================================
//  Helper: set robe colour based on current selection
// ============================================================
void applyElementColour()   
{
    switch (robeColour)
    {
    case 0: glColor3f(0.92f, 0.93f, 0.96f); break;  // white-silver
    case 1: glColor3f(0.80f, 0.10f, 0.10f); break;  // antagonist red
    case 2: glColor3f(0.22f, 0.54f, 0.41f); break;  // emerald green
    case 3: glColor3f(0.35f, 0.60f, 0.85f); break;  // ice blue
    }
}

// ============================================================
//  Projection  -  called once on start and on resize / toggle
// ============================================================
void setProjection()
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = (float)winW / (float)winH;

    if (usePersp)
    {
        // Perspective: 45 degree FOV  (Practical 5 - gluPerspective)
        gluPerspective(45.0f, aspect, 0.1f, 100.0f);
    }
    else
    {
        // Orthographic: scale view volume with camera distance
        // so zoom still works in ortho mode  (Practical 5 - glOrtho)
        float halfW = camDist * aspect * 0.4f;
        float halfH = camDist * 0.4f;
        glOrtho(-halfW, halfW, -halfH, halfH, 0.1f, 100.0f);
    }

    glMatrixMode(GL_MODELVIEW);
}

// ============================================================
//  Lighting setup  (Practical 6)
// ============================================================
void setLighting()
{
    if (!lightOn)
    {
        glDisable(GL_LIGHTING);
        return;
    }

    // Cool blue-white key light matching Gu Yin's ice theme
    GLfloat ambLight[] = { 0.15f, 0.15f, 0.25f, 1.0f };
    GLfloat diffLight[] = { 0.85f, 0.90f, 1.00f, 1.0f };
    GLfloat specLight[] = { 1.00f, 1.00f, 1.00f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specLight);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);  // uses global lightPos

    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
}

// ============================================================
//  Camera - convert spherical coords to gluLookAt call
//  (Practical 5 - camera / viewport)
// ============================================================
void applyCamera()
{
    float pitchRad = camPitch * PI / 180.0f;
    float yawRad = camYaw * PI / 180.0f;

    float eyeX = camDist * cosf(pitchRad) * sinf(yawRad);
    float eyeY = camDist * sinf(pitchRad);
    float eyeZ = camDist * cosf(pitchRad) * cosf(yawRad);

    // Look at chest height (y=1.5) so character is nicely centred
    gluLookAt(eyeX, eyeY, eyeZ,
        0.0f, 1.5f, 0.0f,
        0.0f, 1.0f, 0.0f);
}

// ============================================================
//  Draw a quad panel WITH texture coordinates  (Practical 7)
//  w=half-width, h=half-height, z=depth offset
//  Call glBindTexture before this, glDisable(GL_TEXTURE_2D) after.
// ============================================================
void drawPanelTextured(float w, float h, float z)
{
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, -h, z);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(w, -h, z);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(w, h, z);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-w, h, z);
    glEnd();
}

// ============================================================
//  Draw a flat quad panel (no texture, used for trim etc.)
// ============================================================
void drawPanel(float w, float h, float z)
{
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-w, -h, z);
    glVertex3f(w, -h, z);
    glVertex3f(w, h, z);
    glVertex3f(-w, h, z);
    glEnd();
}

// ============================================================
//  Draw one scale plate (small tilted quad, for armour chest)
// ============================================================
void drawScale(float x, float y, float z)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(-20.0f, 1.0f, 0.0f, 0.0f); // slight tilt
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.3f, 1.0f);
    glVertex3f(-0.10f, -0.06f, 0.0f);
    glVertex3f(0.10f, -0.06f, 0.0f);
    glVertex3f(0.08f, 0.06f, 0.0f);
    glVertex3f(-0.08f, 0.06f, 0.0f);
    glEnd();
    glPopMatrix();
}

// ============================================================
//  Draw one floating dagger
//  angle = orbit angle in degrees, radius = orbit radius
// ============================================================
//void drawDagger(float orbitAngle, float radius, bool isRed)
//{
//    glPushMatrix();
//    // Orbit around character's torso
//    glTranslatef(
//        sinf(orbitAngle * PI / 180.0f) * radius,
//        2.2f,
//        cosf(orbitAngle * PI / 180.0f) * radius
//    );
//    glRotatef(orbitAngle + 90.0f, 0.0f, 1.0f, 0.0f); // face tangent
//    glRotatef(30.0f, 1.0f, 0.0f, 0.0f);               // slight tilt
//
//    if (isRed)
//        glColor3f(0.85f, 0.10f, 0.10f);
//    else
//        glColor3f(0.90f, 0.92f, 0.95f);
//
//    // Blade (thin elongated pyramid using triangles)
//    glBegin(GL_TRIANGLES);
//    glNormal3f(0.0f, 0.0f, 1.0f);
//    glVertex3f(0.00f, 0.30f, 0.0f);  // tip
//    glVertex3f(-0.03f, -0.15f, 0.0f);
//    glVertex3f(0.03f, -0.15f, 0.0f);
//    glEnd();
//
//    // Handle
//    glColor3f(0.40f, 0.35f, 0.25f);
//    glBegin(GL_QUADS);
//    glVertex3f(-0.025f, -0.15f, 0.005f);
//    glVertex3f(0.025f, -0.15f, 0.005f);
//    glVertex3f(0.025f, -0.25f, 0.005f);
//    glVertex3f(-0.025f, -0.25f, 0.005f);
//    glEnd();
//    glPopMatrix();
//}

// ============================================================
//  Draw one large floating elemental sword
// ============================================================
void drawSword(float orbitAngle, float radius)
{
    glPushMatrix();

    // 1. Orbit around character's torso (pushed out a bit further)
    glTranslatef(
        sinf(orbitAngle * PI / 180.0f) * radius,
        2.0f, // Slightly lower so it covers more of the body profile
        cosf(orbitAngle * PI / 180.0f) * radius
    );

    // 2. Face tangent to the orbit, then tilt the blade forward
    glRotatef(orbitAngle + 90.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);

    // --- BLADE ---
    applyElementColour(); // Blade glows with the current robe element colour

    glBegin(GL_TRIANGLES);
    // Front face
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.00f, 0.85f, 0.01f);   // Tip (much taller now)
    glVertex3f(-0.07f, 0.00f, 0.01f);  // Base Left
    glVertex3f(0.07f, 0.00f, 0.01f);   // Base Right
    // Back face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(0.00f, 0.85f, -0.01f);
    glVertex3f(0.07f, 0.00f, -0.01f);
    glVertex3f(-0.07f, 0.00f, -0.01f);
    glEnd();

    // --- GUARD (Crossbar) ---
    glColor3f(0.80f, 0.68f, 0.28f); // Gold
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    glScalef(0.25f, 0.05f, 0.05f);
    drawPanel(1.0f, 1.0f, 0.0f); // Re-using your flat quad helper
    glPopMatrix();

    // --- HANDLE (Grip) ---
    glColor3f(0.15f, 0.15f, 0.18f); // Dark grip
    glPushMatrix();
    glTranslatef(0.0f, -0.20f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.025f, 0.025f, 0.20f, 8, 2);
    glPopMatrix();

    // --- POMMEL (Base of handle) ---
    glColor3f(0.80f, 0.68f, 0.28f); // Gold
    glPushMatrix();
    glTranslatef(0.0f, -0.20f, 0.0f);
    gluSphere(quad, 0.04f, 10, 8);
    glPopMatrix();

    glPopMatrix();
}

// ============================================================
//  Draw halo ring (series of rectangular segments)
// ============================================================
void drawHalo()
{
    int   segments = 48;      // more segments = smoother ring
    float innerR = 0.62f;
    float outerR = 0.72f;

    //glColor3f(0.95f, 0.92f, 0.72f); // warm gold
    applyElementColour();

    // Draw as a flat ring (annulus) in the XZ plane
    // using GL_QUADS between inner and outer radius
    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float a1 = (float)i / segments * 2.0f * PI;
        float a2 = (float)(i + 1) / segments * 2.0f * PI;

        float ix1 = cosf(a1) * innerR;  float iz1 = sinf(a1) * innerR;
        float ix2 = cosf(a2) * innerR;  float iz2 = sinf(a2) * innerR;
        float ox1 = cosf(a1) * outerR;  float oz1 = sinf(a1) * outerR;
        float ox2 = cosf(a2) * outerR;  float oz2 = sinf(a2) * outerR;

        glNormal3f(0.0f, 1.0f, 0.0f); // flat horizontal face up

        glVertex3f(ox1, 0.0f, oz1);
        glVertex3f(ox2, 0.0f, oz2);
        glVertex3f(ix2, 0.0f, iz2);
        glVertex3f(ix1, 0.0f, iz1);
    }
    glEnd();

    // Thin rim on the outer edge for a 3D feel
    glColor3f(0.80f, 0.70f, 0.40f);
    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float a1 = (float)i / segments * 2.0f * PI;
        float a2 = (float)(i + 1) / segments * 2.0f * PI;

        float x1 = cosf(a1) * outerR;  float z1 = sinf(a1) * outerR;
        float x2 = cosf(a2) * outerR;  float z2 = sinf(a2) * outerR;

        glNormal3f(cosf(a1), 0.0f, sinf(a1));
        glVertex3f(x1, 0.02f, z1);
        glVertex3f(x2, 0.02f, z2);
        glVertex3f(x2, -0.02f, z2);
        glVertex3f(x1, -0.02f, z1);
    }
    glEnd();
}

// ============================================================
//  Draw a single arm (upper + lower, hinged at shoulder)
//  shoulderAngle: rotation on X axis (negative = raise forward)
//  mirror: -1 for left side, 1 for right side
//  + CLOTHING - Flowing Sleeves
// ============================================================

// ============================================================
//  Custom Geometry: Curved Flowing Sleeve
// ============================================================
void drawSleeve(float rTop, float rFront, float rBack, float hFront, float hBack)
{
    int slices = 32;
    int stacks = 16; // Added vertical segments to allow for curving!

    for (int j = 0; j < stacks; j++)
    {
        // 'v' goes from 0.0 (top of arm) to 1.0 (bottom hem)
        float v1 = (float)j / stacks;
        float v2 = (float)(j + 1) / stacks;

        // EXPONENTIAL CURVE: This is the magic! 
        // Using v^2 means the fabric stays tight on the upper arm, 
        // and aggressively flares out only at the bottom hem!
        float curve1 = v1 * v1;
        float curve2 = v2 * v2;

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++)
        {
            float theta1 = (float)i / slices * 2.0f * PI;
            float theta2 = (float)(i + 1) / slices * 2.0f * PI;

            // Front-to-back blend (0.0 at front, 1.0 at back)
            float t1 = (1.0f - cosf(theta1)) * 0.5f;
            float t2 = (1.0f - cosf(theta2)) * 0.5f;

            // Target bottom radii and target heights
            float rBotTarget1 = rFront + (rBack - rFront) * t1;
            float rBotTarget2 = rFront + (rBack - rFront) * t2;
            float hTarget1 = hFront + (hBack - hFront) * t1;
            float hTarget2 = hFront + (hBack - hFront) * t2;

            // Apply the exponential curve to the radius
            float curR1_top = rTop + (rBotTarget1 - rTop) * curve1;
            float curR2_top = rTop + (rBotTarget2 - rTop) * curve1;
            float curR1_bot = rTop + (rBotTarget1 - rTop) * curve2;
            float curR2_bot = rTop + (rBotTarget2 - rTop) * curve2;

            // Calculate current heights
            float y1_top = -hTarget1 * v1;
            float y2_top = -hTarget2 * v1;
            float y1_bot = -hTarget1 * v2;
            float y2_bot = -hTarget2 * v2;

            // Calculate X and Z coordinates
            float tx1 = sinf(theta1) * curR1_top; float tz1 = cosf(theta1) * curR1_top;
            float tx2 = sinf(theta2) * curR2_top; float tz2 = cosf(theta2) * curR2_top;
            float bx1 = sinf(theta1) * curR1_bot; float bz1 = cosf(theta1) * curR1_bot;
            float bx2 = sinf(theta2) * curR2_bot; float bz2 = cosf(theta2) * curR2_bot;

            // Draw the beautifully curved quad!
            glNormal3f(sinf(theta1), 0.2f, cosf(theta1));
            glTexCoord2f((float)i / slices, 1.0f - v1);
            glVertex3f(tx1, y1_top, tz1);

            glNormal3f(sinf(theta2), 0.2f, cosf(theta2));
            glTexCoord2f((float)(i + 1) / slices, 1.0f - v1);
            glVertex3f(tx2, y2_top, tz2);

            glNormal3f(sinf(theta2), 0.2f, cosf(theta2));
            glTexCoord2f((float)(i + 1) / slices, 1.0f - v2);
            glVertex3f(bx2, y2_bot, bz2);

            glNormal3f(sinf(theta1), 0.2f, cosf(theta1));
            glTexCoord2f((float)i / slices, 1.0f - v2);
            glVertex3f(bx1, y1_bot, bz1);
        }
        glEnd();
    }
}

// ============================================================
//  Draw a single arm (With Flowing Sleeves above function)
// ============================================================

void drawArm(float shoulderAngle, float mirror)
{
    glPushMatrix();
    glTranslatef(mirror * 0.36f, 2.40f, 0.0f); // Shoulder socket position
    glRotatef(shoulderAngle, 1.0f, 0.0f, 0.0f);

    // 1. Upper arm bone (Hidden inside sleeves)
    glColor3f(0.70f, 0.72f, 0.76f);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.08f, 0.07f, 0.30f, 10, 4);
    glPopMatrix();

    // 2. Flowing Sleeves (Outer Layer)
    applyElementColour();
    bool useRobeTex = (texMode == 0 && texRobe != 0);
    if (useRobeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }

    glPushMatrix();
    // Pull the sleeve up to the collarbone height
    glTranslatef(0.0f, 0.13f, 0.0f);

    if (idleOn) {
        glRotatef(sinf(idleTimer * 0.7f) * 1.5f, 0.0f, 0.0f, 1.0f);
    }

    // Very slight outward tilt so it falls naturally
    glRotatef(mirror * 3.0f, 0.0f, 0.0f, 1.0f);

    // TopR: 0.10f (Slim, sit underneath the pauldron without clipping)
    // FrontR: 0.09f (Close to forearm)
    // BackR: 0.26f (Flare at bottom)
    // FrontDrop: 0.35f (Clears the elbow joint so the forearm can emerge)
    // BackDrop: 1.10f (Creates the long, elegant vertical drape)
    drawSleeve(0.10f, 0.09f, 0.26f, 0.35f, 1.10f);
    glPopMatrix();

    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // 3. Elbow joint sphere
    glPushMatrix();
    glTranslatef(0.0f, -0.30f, 0.0f);
    glColor3f(0.70f, 0.72f, 0.76f);
    gluSphere(quad, 0.08f, 10, 8);
    glPopMatrix();

    // 4. Lower arm (Emerges cleanly from the front slit)
    glPushMatrix();
    glTranslatef(0.0f, -0.30f, 0.0f);
    glRotatef(-15.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);

    // Forearm plate
    bool useArmourTex = (texMode == 0 && texArmour != 0);
    if (useArmourTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texArmour);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.60f, 0.65f, 0.72f);
    }
    gluCylinder(quad, 0.08f, 0.07f, 0.40f, 10, 4);
    if (useArmourTex) glDisable(GL_TEXTURE_2D);

    // 5. Hand / Wrist
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.38f);
    glColor3f(0.82f, 0.75f, 0.68f);
    gluSphere(quad, 0.07f, 10, 8);
    glPopMatrix();

    glPopMatrix(); // End lower arm
    glPopMatrix(); // End whole arm
}

// ============================================================
//                   CLOTHING AND TORSO PARTS
// ============================================================

// ============================================================
//  Custom Geometry: Flipped High Collar
// ============================================================
void drawFlippedCollar()
{
    int segments = 24;
    float startAngle = 40.0f; // Leaves the front open in a V-shape
    float endAngle = 320.0f;
    float angleStep = (endAngle - startAngle) / segments;

    float botR = 0.13f; // Hugs the neck
    float topR = 0.22f; // Flares out away from head
    float h = 0.25f;    // Stands up high

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float a1 = (startAngle + i * angleStep) * PI / 180.0f;
        float a2 = (startAngle + (i + 1) * angleStep) * PI / 180.0f;

        float tx1 = sinf(a1) * topR;  float tz1 = cosf(a1) * topR;
        float tx2 = sinf(a2) * topR;  float tz2 = cosf(a2) * topR;
        float bx1 = sinf(a1) * botR;  float bz1 = cosf(a1) * botR;
        float bx2 = sinf(a2) * botR;  float bz2 = cosf(a2) * botR;

        glNormal3f(sinf(a1), -0.2f, cosf(a1));
        glVertex3f(tx1, h, tz1);
        glNormal3f(sinf(a2), -0.2f, cosf(a2));
        glVertex3f(tx2, h, tz2);
        glNormal3f(sinf(a2), -0.2f, cosf(a2));
        glVertex3f(bx2, 0.0f, bz2);
        glNormal3f(sinf(a1), -0.2f, cosf(a1));
        glVertex3f(bx1, 0.0f, bz1);
    }
    glEnd();
}

// ============================================================
//  Custom Geometry: Sharp Wing Pauldrons
// ============================================================
void drawWingPauldron(float expand)
{
    glPushMatrix();
    glScalef(0.32f + expand, 0.015f + expand, 0.40f + expand);

    // 45-degree rotation to make it diamond
    glRotatef(45.0f, 0.0f, 0.0f, 1.0f);

    // Base radius 1.0, Tip 0.0, 4 segments = pyrmaid
    gluCylinder(quad, 1.0f, 0.0f, 1.0f, 4, 1);
    glPopMatrix();
}

// ============================================================
//  Custom Geometry: Shoulder Extensions
// ============================================================
void drawShoulderExtensions()
{
    float tipX = 0.56f;
    float zEdge = 0.23f;

    // --- 1. BACK CAPELET ---
    glPushMatrix();
    glTranslatef(0.0f, 2.53f, 0.0f);

    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, -0.2f, -1.0f);

    // Left Flap (Maps U: 0.0->0.35, V: 1.0->0.6)
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f, 0.05f, -zEdge);
    glTexCoord2f(0.15f, 0.6f); glVertex3f(-0.30f, -0.38f, -0.15f);
    glTexCoord2f(0.00f, 1.0f); glVertex3f(-tipX, 0.0f, 0.0f);

    // Right Flap (Maps U: 0.65->1.0, V: 1.0->0.6)
    glTexCoord2f(1.00f, 1.0f); glVertex3f(tipX, 0.0f, 0.0f);
    glTexCoord2f(0.85f, 0.6f); glVertex3f(0.30f, -0.38f, -0.15f);
    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f, 0.05f, -zEdge);

    // Center Triangle (Maps U: 0.35->0.65, V: 1.0->0.5)
    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f, 0.0f, -zEdge);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f);
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f, 0.0f, -zEdge);

    // Connecting Webs 
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f, 0.05f, -zEdge);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f);
    glTexCoord2f(0.15f, 0.6f); glVertex3f(-0.30f, -0.38f, -0.15f);

    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f, 0.05f, -zEdge);
    glTexCoord2f(0.85f, 0.6f); glVertex3f(0.30f, -0.38f, -0.15f);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f);

    glEnd();
    glPopMatrix();

// --- 2. FRONT LAPELS ---
    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        glTranslatef(side * 0.16f, 2.53f, 0.0f);

        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, -0.2f, 1.0f);

        float relTipX = 0.40f;

        if (side == -1) {
            // Left Chest Lapel
            glTexCoord2f(0.0f, 1.0f);  glVertex3f(-relTipX, 0.0f, 0.0f);
            
            // CHANGED: Pushed X slightly wider (-0.12f) and Z significantly forward (0.26f) 
            // so it acts as an outer cape layer that safely clears the thick sleeve!
            glTexCoord2f(0.2f, 0.65f); glVertex3f(-0.12f, -0.35f, 0.26f); 
            
            glTexCoord2f(0.4f, 1.0f);  glVertex3f(0.0f, 0.05f, zEdge);
        }
        else {
            // Right Chest Lapel
            glTexCoord2f(0.6f, 1.0f);  glVertex3f(0.0f, 0.05f, zEdge);
            
            // CHANGED: Mirrored the new wider, forward-pushed drape
            glTexCoord2f(0.8f, 0.65f); glVertex3f(0.12f, -0.35f, 0.26f);  
            
            glTexCoord2f(1.0f, 1.0f);  glVertex3f(relTipX, 0.0f, 0.0f);
        }
        glEnd();
        glPopMatrix();
    }
}

// ============================================================
//  Helper: Calculate dynamic hemline height based on angle
// ============================================================
float getHemHeight(float angleDegrees, float baseHeight)
{
    float h;
    // Front edge to Right side cutaway (Sweeps UP)
    if (angleDegrees <= 90.0f) {
        float t = (angleDegrees - 45.0f) / 45.0f; // 0.0 to 1.0
        h = 1.0f - (t * 0.35f); // 1.0 down to 0.65
    }
    // Right side cutaway to Back center point (Sweeps DOWN into a long tail)
    else if (angleDegrees <= 180.0f) {
        float t = (angleDegrees - 90.0f) / 90.0f;
        h = 0.65f + (t * 0.45f); // 0.65 up to 1.10
    }
    // Back center point to Left side cutaway (Sweeps UP)
    else if (angleDegrees <= 270.0f) {
        float t = (angleDegrees - 180.0f) / 90.0f;
        h = 1.10f - (t * 0.45f); // 1.10 down to 0.65
    }
    // Left side cutaway to Front edge (Sweeps DOWN)
    else {
        float t = (angleDegrees - 270.0f) / 45.0f;
        h = 0.65f + (t * 0.35f); // 0.65 up to 1.0
    }
    return h * baseHeight; // Multiply by your desired 1.4f height!
}

// ============================================================
//  Custom Geometry: Flared Open Robe + Cutaways
// ============================================================
void drawOpenRobe(float topRadius, float bottomRadius, float maxDrop)
{
    int segments = 64;         // DOUBLED the segments for a smoother physical curve
    float startAngle = 45.0f;
    float endAngle = 315.0f;
    float angleStep = (endAngle - startAngle) / segments;

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float deg1 = startAngle + i * angleStep;
        float deg2 = startAngle + (i + 1) * angleStep;

        float a1 = deg1 * PI / 180.0f;
        float a2 = deg2 * PI / 180.0f;

        float tX1 = sinf(a1) * topRadius; float tZ1 = cosf(a1) * topRadius;
        float tX2 = sinf(a2) * topRadius; float tZ2 = cosf(a2) * topRadius;

        float bX1 = sinf(a1) * bottomRadius; float bZ1 = cosf(a1) * bottomRadius;
        float bX2 = sinf(a2) * bottomRadius; float bZ2 = cosf(a2) * bottomRadius;

        // Pass your maxDrop parameter into the height calculator
        float h1 = getHemHeight(deg1, maxDrop);
        float h2 = getHemHeight(deg2, maxDrop);

        // --- SMOOTH SHADING IMPLEMENTATION ---
        // Notice how glNormal3f is called BEFORE every single vertex,
        // passing the specific angle (a1 or a2) for that exact corner.

        // Vertex 1: Top Left
        glNormal3f(sinf(a1), 0.2f, cosf(a1));
        glTexCoord2f((float)i / segments, 1.0f);
        glVertex3f(tX1, 0.0f, tZ1);

        // Vertex 2: Top Right
        glNormal3f(sinf(a2), 0.2f, cosf(a2));
        glTexCoord2f((float)(i + 1) / segments, 1.0f);
        glVertex3f(tX2, 0.0f, tZ2);

        // Vertex 3: Bottom Right (Uses a2)
        glNormal3f(sinf(a2), 0.2f, cosf(a2));
        glTexCoord2f((float)(i + 1) / segments, 0.0f);
        glVertex3f(bX2, -h2, bZ2);

        // Vertex 4: Bottom Left (Uses a1)
        glNormal3f(sinf(a1), 0.2f, cosf(a1));
        glTexCoord2f((float)i / segments, 0.0f);
        glVertex3f(bX1, -h1, bZ1);
    }
    glEnd();
}

// ============================================================
//  John: Torso Block-out
// ============================================================
void drawTorso()
{
    bool useRobeTex = (texMode == 0 && texRobe != 0);

    glPushMatrix();

    // 1. Base Tunic (Upper Body V-Taper Cylinder)
    applyElementColour();
    glPushMatrix();
    glTranslatef(0.0f, 1.90f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.25f, 0.38f, 0.65f, 32, 6);
    glPopMatrix();

    // Collarbone (Suo Gu) Cap
    glPushMatrix();
    glTranslatef(0.0f, 2.55f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 0.38f, 32, 1);
    glPopMatrix();

    // Flat V-Neck Collar on the chest
    glColor3f(0.85f, 0.87f, 0.90f);
    glPushMatrix();
    glTranslatef(-0.08f, 2.46f, 0.20f);
    glRotatef(35.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
    drawPanel(0.04f, 0.10f, 0.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.08f, 2.46f, 0.20f);
    glRotatef(-35.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
    drawPanel(0.04f, 0.10f, 0.0f);
    glPopMatrix();

    // Chest Medallion
    glColor3f(0.75f, 0.78f, 0.82f);
    glPushMatrix();
    glTranslatef(0.0f, 2.40f, 0.21f);
    glScalef(1.0f, 1.0f, 0.3f);
    gluSphere(quad, 0.07f, 12, 12);
    glPopMatrix();

    // 2. Flipped High Collar (Kept framing the neck)
    glColor3f(0.85f, 0.87f, 0.90f);
    glPushMatrix();
    glTranslatef(0.0f, 2.45f, 0.0f);
    glRotatef(5.0f, 1.0f, 0.0f, 0.0f);
    drawFlippedCollar();
    glPopMatrix();

    // Base Shoulder Joints (Spheres)
    glColor3f(0.60f, 0.65f, 0.75f);
    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        glTranslatef(side * 0.36f, 2.40f, 0.0f);
        glRotatef(side * -25.0f, 0.0f, 0.0f, 1.0f);
        glScalef(1.0f, 0.8f, 1.0f);
        gluSphere(quad, 0.07f, 16, 12);
        glPopMatrix();
    }

    // 4a. Horizontal Wing Pauldrons (Parallel to collarbone, covering sleeves)
    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        // Tucked tightly inwards against the flipped collar (0.16f)
        // Sitting exactly at collarbone height (2.56f)
        glTranslatef(side * 0.16f, 2.56f, 0.0f);

        // 1. Point the plate directly OUTWARD over the top of the sleeves
        glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);

        // DELETED the downward pitch! It now lays perfectly horizontal.
        // Just a tiny 5-degree sweep backward to match his upright posture.
        glRotatef(5.0f, 1.0f, 0.0f, 0.0f);

        // Draw Gold Trim Base 
        glColor3f(0.80f, 0.68f, 0.28f);
        drawWingPauldron(0.015f);

        // Draw Main Element Plate
        applyElementColour();
        if (useRobeTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texRobe);
        }

        drawWingPauldron(0.0f);

        if (useRobeTex) glDisable(GL_TEXTURE_2D);
        glPopMatrix();
    }
    
    // 4b. Shoulder Extensions (Fused Front & Back)
    glPushMatrix();

    applyElementColour(); // Matches the pauldron color perfectly
    bool useRobeTexExt = (texMode == 0 && texRobe != 0);
    if (useRobeTexExt) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }

    drawShoulderExtensions(); // Drawn only once!

    if (useRobeTexExt) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // 5. The Belt
    glColor3f(0.72f, 0.60f, 0.30f); // Gold
    glPushMatrix();
    glTranslatef(0.0f, 1.88f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.28f, 0.28f, 0.08f, 16, 2);
    glPopMatrix();

    // 6. "Wuxia Hanfu" Lower Robes (Cape-like Skirt)
    // Element Colour 'C' switch
    applyElementColour();
    if (useRobeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }

    glPushMatrix();
    glTranslatef(0.0f, 1.88f, 0.0f);

    // Robe Idle Swaying Animation
    if (idleOn) {
        glRotatef(sinf(idleTimer * 0.7f) * 1.5f, 0.0f, 0.0f, 1.0f);
    }

    glScalef(1.0f, 1.0f, 0.50f);
    drawOpenRobe(0.29f, 0.55f, 1.40f);
    glPopMatrix();
    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // 7. Front "Apron" (The overlapping scale armor flap)
    glColor3f(0.75f, 0.78f, 0.82f); // Metallic silver/grey
    glPushMatrix();
    glTranslatef(0.0f, 1.85f, 0.145f);   // Front edge of belt
    glRotatef(-5.0f, 1.0f, 0.0f, 0.0f); // Very slight forward tilt over the legs
    // Instead of drawing 50 individual scales, we draw one solid panel for now.
    // When Member 3 maps the texture later, the 2D image will make it look like scales!
    glTranslatef(0.0f, -0.4f, 0.0f);
    drawPanel(0.18f, 0.4f, 0.0f);
    glPopMatrix();

    glPopMatrix();
}

// ============================================================
//  Draw the full Gu Yin character
// ============================================================
void drawCharacter()
{
    // ---- Compute animation offsets ----
    float idleBob = 0.0f;
    if (idleOn)
    {
        // Gentle up-down breathing bob
        idleBob = sinf(idleTimer) * 0.04f;
    }

    // Attack: right arm swings forward over ~60 frames then returns
    float attackArmOffset = 0.0f;
    if (attackOn && attackTimer < PI)
    {
        attackArmOffset = sinf(attackTimer) * -75.0f;
    }

    // ---- Root transform: idle bob + torso rotation ----
    glPushMatrix();
    glTranslatef(0.0f, idleBob, 0.0f);
    glRotatef(torsoAngle, 0.0f, 1.0f, 0.0f);

    // ================================================
    //  LEGS
    // ================================================
    glColor3f(0.12f, 0.12f, 0.16f); // dark trousers
    // Left leg
    glPushMatrix();
    glTranslatef(-0.14f, 1.10f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.10f, 0.09f, 0.85f, 10, 4);
    glPopMatrix();
    // Right leg
    glPushMatrix();
    glTranslatef(0.14f, 1.10f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.10f, 0.09f, 0.85f, 10, 4);
    glPopMatrix();

    // Foot / sandal blocks
    glColor3f(0.15f, 0.15f, 0.20f);
    glPushMatrix(); glTranslatef(-0.14f, 0.06f, 0.04f);
    glScalef(0.18f, 0.09f, 0.22f);
    glBegin(GL_QUADS);
    // Front
    glVertex3f(-1, -1, 1); glVertex3f(1, -1, 1);
    glVertex3f(1, 1, 1); glVertex3f(-1, 1, 1);
    // Back
    glVertex3f(1, -1, -1); glVertex3f(-1, -1, -1);
    glVertex3f(-1, 1, -1); glVertex3f(1, 1, -1);
    // Top
    glVertex3f(-1, 1, -1); glVertex3f(1, 1, -1);
    glVertex3f(1, 1, 1); glVertex3f(-1, 1, 1);
    // Bottom
    glVertex3f(-1, -1, 1); glVertex3f(1, -1, 1);
    glVertex3f(1, -1, -1); glVertex3f(-1, -1, -1);
    // Left
    glVertex3f(-1, -1, -1); glVertex3f(-1, -1, 1);
    glVertex3f(-1, 1, 1); glVertex3f(-1, 1, -1);
    // Right
    glVertex3f(1, -1, 1); glVertex3f(1, -1, -1);
    glVertex3f(1, 1, -1); glVertex3f(1, 1, 1);
    glEnd();
    glPopMatrix();
    glPushMatrix(); glTranslatef(0.14f, 0.06f, 0.04f);
    glScalef(0.18f, 0.09f, 0.22f);
    glBegin(GL_QUADS);
    glVertex3f(-1, -1, 1); glVertex3f(1, -1, 1);
    glVertex3f(1, 1, 1); glVertex3f(-1, 1, 1);
    glVertex3f(1, -1, -1); glVertex3f(-1, -1, -1);
    glVertex3f(-1, 1, -1); glVertex3f(1, 1, -1);
    glVertex3f(-1, 1, -1); glVertex3f(1, 1, -1);
    glVertex3f(1, 1, 1); glVertex3f(-1, 1, 1);
    glVertex3f(-1, -1, 1); glVertex3f(1, -1, 1);
    glVertex3f(1, -1, -1); glVertex3f(-1, -1, -1);
    glVertex3f(-1, -1, -1); glVertex3f(-1, -1, 1);
    glVertex3f(-1, 1, 1); glVertex3f(-1, 1, -1);
    glVertex3f(1, -1, 1); glVertex3f(1, -1, -1);
    glVertex3f(1, 1, -1); glVertex3f(1, 1, 1);
    glEnd();
    glPopMatrix();

    // ================================================
    //  TORSO / BODY
    // ================================================
    // Core body cylinder
    drawTorso();

    // ================================================
    //  ROBE PANELS  (Practical 7 - texture mapped)
    //  texMode 0 = textured, 1 = colour only
    // ================================================
    applyElementColour();

    bool useRobeTex = (texMode == 0 && texRobe != 0);
    if (useRobeTex)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
        //glColor3f(1.0f, 1.0f, 1.0f); // white so texture shows true colour // OR remove glColor call if texture is GRAYSCALED, so color can override
    }

    //// Front robe
    //glPushMatrix();
    //glTranslatef(0.0f, 1.30f, 0.20f);
    //useRobeTex ? drawPanelTextured(0.30f, 0.90f, 0.0f)
    //    : drawPanel(0.30f, 0.90f, 0.0f);
    //glPopMatrix();
    // Back robe
    //glPushMatrix();
    //glTranslatef(0.0f, 1.30f, -0.20f);
    //glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    //useRobeTex ? drawPanelTextured(0.30f, 0.90f, 0.0f)
    //    : drawPanel(0.30f, 0.90f, 0.0f);
    //glPopMatrix();
    //// Left side robe
    //glPushMatrix();
    //glTranslatef(-0.22f, 1.10f, 0.0f);
    //glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    //useRobeTex ? drawPanelTextured(0.22f, 1.10f, 0.0f)
    //    : drawPanel(0.22f, 1.10f, 0.0f);
    //glPopMatrix();
    //// Right side robe
    //glPushMatrix();
    //glTranslatef(0.22f, 1.10f, 0.0f);
    //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    //useRobeTex ? drawPanelTextured(0.22f, 1.10f, 0.0f)
    //    : drawPanel(0.22f, 1.10f, 0.0f);
    //glPopMatrix();

    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    //// Gold trim on robe edges (never textured - always gold colour)
    //glColor3f(0.80f, 0.68f, 0.28f);
    //glPushMatrix();
    //glTranslatef(0.0f, 0.40f, 0.21f);
    //drawPanel(0.31f, 0.08f, 0.0f);
    //glPopMatrix();
    //glPushMatrix();
    //glTranslatef(0.0f, 0.40f, -0.21f);
    //glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    //drawPanel(0.31f, 0.08f, 0.0f);
    //glPopMatrix();

    // ================================================
    //  ARMS  (Member B: connect interactive rotation)
    // ================================================
    // Right arm: interactive + attack animation
    drawArm(armAngle + attackArmOffset, 1.0f);
    // Left arm: mirrored, slight default drape
    drawArm(armAngle + attackArmOffset, -1.0f);

    // ================================================
    //  NECK + HEAD
    // ================================================
    // Neck
    glColor3f(0.82f, 0.75f, 0.68f);
    glPushMatrix();
    glTranslatef(0.0f, 2.45f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.12f, 0.12f, 0.35f, 16, 3);
    glPopMatrix();

    // Head
    glColor3f(0.84f, 0.77f, 0.70f);
    glPushMatrix();
    glTranslatef(0.0f, 2.80f, 0.0f);
    gluSphere(quad, 0.22f, 14, 12);
    glPopMatrix();

    // Hair bun
    glColor3f(0.85f, 0.87f, 0.90f); // white-silver hair
    glPushMatrix();
    glTranslatef(0.0f, 3.02f, 0.0f);
    gluSphere(quad, 0.12f, 10, 8);
    glPopMatrix();

    // Crown / headpiece spikes
    glColor3f(0.55f, 0.65f, 0.80f); // blue accent
    for (int i = -1; i <= 1; i += 2)
    {
        glPushMatrix();
        glTranslatef(i * 0.12f, 3.00f, 0.0f);
        glRotatef(i * 25.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quad, 0.025f, 0.001f, 0.20f, 6, 3);
        glPopMatrix();
    }

    // ================================================
    //  HALO RING  (always spinning, gold)
    // ================================================
    glPushMatrix();
    glTranslatef(0.0f, 2.50, -0.45f);
    glRotatef(haloAngle, 0.0f, 0.0f, 1.0f); // spin on Z
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);     // slight tilt for 3D look
    drawHalo();
    glPopMatrix();

    // ================================================
    //  FLOATING DAGGERS  (Member C: expand here)
    //  3 daggers orbit at different angles
    // ================================================
    // Dagger orbits use haloAngle so they move with time
    //drawDagger(haloAngle, 0.65f, true);   // red
    //drawDagger(haloAngle + 120.0f, 0.65f, false);  // white
    //drawDagger(haloAngle + 240.0f, 0.65f, true);   // red

    // ================================================
    //  FLOATING SWORDS
    //  2 large swords orbiting exactly opposite each other
    // ================================================
    drawSword(haloAngle, 0.90f);           // Sword 1
    drawSword(haloAngle + 180.0f, 0.90f);  // Sword 2 (Opposite side)

    glPopMatrix(); // end root transform
}

// ============================================================
//  Ground plane
// ============================================================
void drawGround()
{
    glDisable(GL_LIGHTING);
    glColor3f(0.22f, 0.22f, 0.28f);

    glBegin(GL_QUADS);
    glVertex3f(-6.0f, 0.0f, -6.0f);
    glVertex3f(6.0f, 0.0f, -6.0f);
    glVertex3f(6.0f, 0.0f, 6.0f);
    glVertex3f(-6.0f, 0.0f, 6.0f);
    glEnd();

    // Grid lines for visual reference
    glColor3f(0.30f, 0.30f, 0.36f);
    glBegin(GL_LINES);
    for (int i = -6; i <= 6; i++)
    {
        glVertex3f((float)i, 0.01f, -6.0f);
        glVertex3f((float)i, 0.01f, 6.0f);
        glVertex3f(-6.0f, 0.01f, (float)i);
        glVertex3f(6.0f, 0.01f, (float)i);
    }
    glEnd();

    if (lightOn) glEnable(GL_LIGHTING);
}

// ============================================================
//  Delta time - returns seconds elapsed since last call
//  This makes animations frame-rate independent.
//  On a fast PC the loop may run 2000+ times/sec without this.
// ============================================================
float getDeltaTime()
{
    static DWORD lastTime = timeGetTime();
    DWORD now = timeGetTime();         // milliseconds since Windows started
    float delta = (now - lastTime) / 1000.0f;  // convert to seconds
    lastTime = now;

    // Clamp to 100ms max - prevents huge jump if window was minimised
    if (delta > 0.1f) delta = 0.1f;
    return delta;
}

// ============================================================
//  Main display function (called every frame in message loop)
// ============================================================
void display()
{
    float dt = getDeltaTime();   // seconds since last frame (~0.016 at 60fps)

    // --- Update animation timers (all scaled by real elapsed time) ---
    if (idleOn)
        idleTimer += dt * 2.0f;          // one full bob cycle every ~3 seconds

    if (attackOn)
    {
        attackTimer += dt * 3.0f;        // full swing takes ~1 second
        if (attackTimer >= PI)
        {
            attackTimer = 0.0f;
            attackOn = false;
        }
    }

    if (haloSpinOn)
    {
        haloAngle += dt * 60.0f;            // 60 degrees per second = one full spin per 6s
        if (haloAngle >= 360.0f) haloAngle -= 360.0f;
    }

    // --- Clear buffers ---
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f); // dark scene background

    // --- Set up modelview ---
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();

    // --- Re-place light in world space after camera ---
    if (lightOn)
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    drawGround();

    // ---- Shadow  (Practical 8 - squish projection) ----
    if (shadowOn)
    {
        GLfloat shadowMat[16];
        buildShadowMatrix(shadowMat, lightPos[0], lightPos[1], lightPos[2]);

        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);

        glPushMatrix();
        glTranslatef(0.0f, 0.01f, 0.0f); // tiny lift to avoid z-fighting with ground
        glMultMatrixf(shadowMat);         // apply squish transform

        glColor4f(0.0f, 0.0f, 0.0f, 0.5f); // semi-transparent black shadow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        drawCharacter();   // draw character again - squished flat = shadow

        glDisable(GL_BLEND);
        glPopMatrix();

        if (lightOn) glEnable(GL_LIGHTING);
    }

    drawCharacter();
}

// ============================================================
//  Window procedure - keyboard + mouse handling
// ============================================================
LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

        // ---- Keyboard ----
    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            PostQuitMessage(0);
            break;

            // Projection toggle  (Practical 5)
        case 'O':
            usePersp = false;
            setProjection();
            break;
        case 'P':
            usePersp = true;
            setProjection();
            break;

            // Right arm pose  (Practical 3 - isolated transform)
        case VK_UP:
            armAngle -= 5.0f;
            if (armAngle < -90.0f) armAngle = -90.0f;
            break;
        case VK_DOWN:
            armAngle += 5.0f;
            if (armAngle > 30.0f) armAngle = 30.0f;
            break;

            // Torso rotation
        case VK_LEFT:
            torsoAngle -= 5.0f;
            break;
        case VK_RIGHT:
            torsoAngle += 5.0f;
            break;

            // Animations
        case 0x31: // 1 - toggle idle
            idleOn = !idleOn;
            break;
        case 0x32: // 2 - trigger attack (one swing)
            attackOn = true;
            attackTimer = 0.0f;
            break;
        case 'H':  // H - toggle halo spin
            haloSpinOn = !haloSpinOn;
            break;

            // Customisation
        case 'C':
            robeColour = (robeColour + 1) % 4;
            break;
        case 'T':   // cycle texture mode (Practical 7)
            texMode = (texMode + 1) % 2;
            break;
        case 'X':   // toggle shadow (Practical 8)
            shadowOn = !shadowOn;
            break;
        case 'L':
            lightOn = !lightOn;
            setLighting();
            break;

            // Reset everything
        case VK_SPACE:
            armAngle = 0.0f;
            torsoAngle = 0.0f;
            attackOn = false;
            attackTimer = 0.0f;
            idleTimer = 0.0f;
            idleOn = true;
            haloSpinOn = true;
            robeColour = 0;
            texMode = 0;
            shadowOn = false; //Setted false cuz buggy now 10.33am 14/4
            camYaw = 30.0f;
            camPitch = 20.0f;
            camDist = 8.0f;
            usePersp = true;
            setProjection();
            break;
        }
        break;

        // ---- Mouse button: start / stop drag ----
    case WM_LBUTTONDOWN:
        mouseDown = true;
        lastMouseX = LOWORD(lParam);
        lastMouseY = HIWORD(lParam);
        SetCapture(hWnd);  // keep receiving mouse events even outside window
        break;

    case WM_LBUTTONUP:
        mouseDown = false;
        ReleaseCapture();
        break;

        // ---- Mouse move: orbit camera ----
    case WM_MOUSEMOVE:
        if (mouseDown)
        {
            int curX = LOWORD(lParam);
            int curY = HIWORD(lParam);

            int dx = curX - lastMouseX;
            int dy = curY - lastMouseY;

            // Horizontal drag  -> yaw   (0.4 degrees per pixel)
            camYaw += dx * 0.4f;

            // Vertical drag    -> pitch (0.3 degrees per pixel)
            camPitch -= dy * 0.3f;

            // Clamp pitch so camera never flips upside-down
            if (camPitch > 89.0f) camPitch = 89.0f;
            if (camPitch < -10.0f) camPitch = -10.0f;

            lastMouseX = curX;
            lastMouseY = curY;
        }
        break;

        // ---- Mouse wheel: zoom ----
    case WM_MOUSEWHEEL:
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam); // +120 = scroll up
        camDist -= delta * 0.005f;
        if (camDist < 2.0f) camDist = 2.0f;  // min zoom
        if (camDist > 20.0f) camDist = 20.0f;  // max zoom
        setProjection(); // update ortho bounds if in ortho mode
        break;
    }

    // ---- Window resize ----
    case WM_SIZE:
        winW = LOWORD(lParam);
        winH = HIWORD(lParam);
        if (winH == 0) winH = 1;
        glViewport(0, 0, winW, winH);
        setProjection();
        break;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ============================================================
//  Pixel format helper (from course template)
// ============================================================
bool initPixelFormat(HDC hdc)
{
    PIXELFORMATDESCRIPTOR pfd;
    ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));

    pfd.cAlphaBits = 8;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 0;
    pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;
    pfd.iLayerType = PFD_MAIN_PLANE;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;

    int n = ChoosePixelFormat(hdc, &pfd);
    return SetPixelFormat(hdc, n, &pfd);
}

// ============================================================
//  WinMain  (same structure as course template)
// ============================================================
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    WNDCLASSEX wc;
    ZeroMemory(&wc, sizeof(WNDCLASSEX));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpfnWndProc = WindowProcedure;
    wc.lpszClassName = WINDOW_TITLE;
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassEx(&wc)) return false;

    HWND hWnd = CreateWindow(
        WINDOW_TITLE, WINDOW_TITLE,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 800,
        NULL, NULL, wc.hInstance, NULL);

    HDC   hdc = GetDC(hWnd);
    initPixelFormat(hdc);
    HGLRC hglrc = wglCreateContext(hdc);
    if (!wglMakeCurrent(hdc, hglrc)) return false;

    // --- One-time OpenGL setup ---
    glEnable(GL_DEPTH_TEST);
    quad = gluNewQuadric();
    gluQuadricDrawStyle(quad, GLU_FILL);
    gluQuadricNormals(quad, GLU_SMOOTH);  // essential for lighting
    gluQuadricTexture(quad, GL_TRUE); //allow textures map onto cylinders and spheres

    // Load BMP textures 
    // App runs fine without them - just untextured
    glEnable(GL_TEXTURE_2D);
    texRobe = loadBMP("Assets/robe_fabric.bmp");
    texArmour = loadBMP("Assets/armour_metal.bmp");
    glDisable(GL_TEXTURE_2D);

    setLighting();
    setProjection();

    ShowWindow(hWnd, nCmdShow);

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    while (true)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        display();
        SwapBuffers(hdc);
    }

    // Cleanup
    if (texRobe)   glDeleteTextures(1, &texRobe);
    if (texArmour) glDeleteTextures(1, &texArmour);
    gluDeleteQuadric(quad);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hglrc);
    UnregisterClass(WINDOW_TITLE, wc.hInstance);
    return true;
}
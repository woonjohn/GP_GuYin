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
//  Character pose + animation
// ============================================================
float headBob = 0.0f;
float armAngle = 0.0f;    // right arm  (Arrow Up/Down)
float torsoAngle = 0.0f;    // torso yaw  (Arrow Left/Right)
float palmAngle = 0.0f;     // Wrist twisting angle
float charX = 0.0f;         // Character X Position
float charZ = 0.0f;         // Character Z Position
float charFacing = 0.0f;    // Direction of Character Facing
float walkTimer = 0.0f;     // Drives the forward/backward sine wave
float walkBlend = 0.0f;     // Smoothly transitions from standing to walking
bool isSprinting = false;
float sprintLean = 0.0f;
float charY = 0.0f;         // Character's vertical height
float velocityY = 0.0f;     // How fast he is moving up or down
bool isJumping = false;     // Tracks if he is in the air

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
int   robeColour = 0;
int savedRobeColour = 0;
bool  lightOn = true;

// Color change effect
bool  colourChangeEffect = false;
float colourChangeTimer = 0.0f;
float colourChangeFlash = 0.0f;

//===================
// Sword
// ==================
float bobAngle = 0.0f;

// ============================================================
//  Attack animation state
// ============================================================
int   attackPhase = 0;      // which sword attacks next (0=right, 1=left)
float attackWindUp = 0.0f;   // 0->1: arm raises + sword moves to front
float attackStab = 0.0f;   // 0->1->0: sword thrusts forward and returns
bool  attackWindingUp = false;  // true during wind-up phase
bool  attackStabbing = false;  // true during stab phase

// ============================================================
//  Ultimate Attack state
// ============================================================
bool  ultimateAttackOn = false;
float ultimateTimer = 0.0f;
int   currentUltimateIndex = -1; // Tracks which sword is currently being drawn

// ============================================================
//  Summon Animation State
// ============================================================
int   summonPhase = 0;     // 0=off 1=arm raising 2=wait for I 3=swords flying 4=orbiting
float summonArmAngle = 0.0f;  // 0->90 degrees, raised by U key
float summonPalmAngle = 0.0f;  // 0->90 degrees, raised by I key (auto after 90)

// Per-sword state
float sum_angle[4] = { 0,0,0,0 };   // current orbit angle
float sum_radius[4] = { 0,0,0,0 };   // current radius
bool  sum_active[4] = { false,false,false,false };
bool  sum_parked[4] = { false,false,false,false };
int   sum_count = 0;           // how many swords launched so far
float sum_timer = 0.0f;        // delay between launching swords
// Final evenly-spaced parking angles
float sum_final[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
float sum_selfAngle[4] = { 0.0f, 0.0f, 0.0f, 0.0f };  // self-rotation (earth spin)

// ============================================================
//  Texture  (Practical 7)
//  Two BMP textures: fabric for robe, metal for armour
//  Place these .bmp files in the same folder as your .exe
//    robe_fabric.bmp   - any white/silver fabric image
//    armour_metal.bmp  - any metal/steel image
// ============================================================
GLuint texRobe = 0;
GLuint texLapel = 0;
GLuint texArmour = 0;
GLuint texApron = 0;
GLuint texScale = 0;
GLuint texJewelry = 0;
GLuint texSkin = 0;
GLuint texGauntlet = 0;
GLuint texIce = 0;

GLuint texPants = 0;
GLuint texBoot = 0;

GLuint texWhiteSword = 0;
GLuint texWhiteHandle = 0;

GLuint texRedSword = 0;
GLuint texRedHandle = 0;
GLuint texGoldSword = 0;

GLuint texBlueSword = 0;
GLuint texBlueHandle = 0;
GLuint texLightBlueSword = 0;
GLuint texSeaSword = 0;

GLuint texGreenSword = 0;
GLuint texGreenHandle = 0;
GLuint texDarkGreenSword = 0;
GLuint texSilverSword = 0;
int    texMode = 0;   // 0=textured  1=colour only  (T key cycles)

GLuint loadBMP(const char* filename)
{
    HBITMAP hBMP = (HBITMAP)LoadImageA(NULL, filename, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);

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
GLfloat lightPos[4] = { 5.0f, 10.0f, 8.0f, 0.0f };
bool    shadowOn = true;   // X key toggles shadow 
bool    isDrawingShadow = false;  // Internal flag to prevent recursion when drawing shadow

void buildShadowMatrix(GLfloat m[16], float lx, float ly, float lz)
{
    // Plane y=0, squish matrix from Practical 8 notes (column-major)
    m[0] = ly;  m[4] = -lx;  m[8] = 0;   m[12] = 0;
    m[1] = 0;   m[5] = 0;   m[9] = 0;   m[13] = 0;
    m[2] = 0;   m[6] = -lz;  m[10] = ly;  m[14] = 0;
    m[3] = 0;   m[7] = -1;   m[11] = 0;   m[15] = ly;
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
//  Helper: Smoothly interpolate RGB values for the Ultimate
// ============================================================
void getCurrentRGB(float& r, float& g, float& b)
{
    // The 4 element colors: 0=White, 1=Red, 2=Green, 3=Blue
    float colors[4][3] = {
        {0.92f, 0.93f, 0.96f},
        {0.80f, 0.10f, 0.10f},
        {0.22f, 0.54f, 0.41f},
        {0.53f, 0.75f, 0.85f}
    };

    if (ultimateAttackOn) {
        // Cycle smoothly based on the timer (adjust 1.5f for faster/slower colour morphing)
        float time = ultimateTimer * 1.5f;

        int idx1 = (int)time % 4;        // Current colour
        int idx2 = (idx1 + 1) % 4;       // Next colour to blend into
        float blend = time - floorf(time); // The fractional percentage between them

        r = colors[idx1][0] + (colors[idx2][0] - colors[idx1][0]) * blend;
        g = colors[idx1][1] + (colors[idx2][1] - colors[idx1][1]) * blend;
        b = colors[idx1][2] + (colors[idx2][2] - colors[idx1][2]) * blend;
    }
    else {
        // Just use the standard static colour
        r = colors[robeColour][0];
        g = colors[robeColour][1];
        b = colors[robeColour][2];
        b = colors[robeColour][2];
    }
}

// ============================================================
//  Helper: set robe colour based on current selection
// ============================================================
void applyElementColour()
{
    float r, g, b;
    getCurrentRGB(r, g, b);
    glColor3f(r, g, b);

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
        // Perspective: 45 degree FOV 
        gluPerspective(45.0f, aspect, 0.1f, 500.0f);
    }
    else
    {
        // Orthographic: scale view volume with camera distance
        // so zoom still works in ortho mode
        float halfW = camDist * aspect * 0.4f;
        float halfH = camDist * 0.4f;
        glOrtho(-halfW, halfW, -halfH, halfH, 0.1f, 500.0f);
    }

    glMatrixMode(GL_MODELVIEW);
}

// ============================================================
//  Lighting setup
// ============================================================
void setLighting()
{
    if (!lightOn)
    {
        glDisable(GL_LIGHTING);
        return;
    }

    // 1. AMBIENT: Soft sky-blue bounce light for the shadows
    GLfloat ambLight[] = { 0.35f, 0.38f, 0.45f, 1.0f };

    // 2. DIFFUSE: Bright, slightly warm golden sunlight hitting the front
    GLfloat diffLight[] = { 1.00f, 0.95f, 0.85f, 1.0f };

    // 3. SPECULAR: A crisp, warm shine for metallic edges
    GLfloat specLight[] = { 0.30f, 0.30f, 0.25f, 1.0f };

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

// ============================================================
//  Helper: Draw a Light Source Sun
// ============================================================
void drawSun()
{
    float sunDist = 50.0f;
    float lx = lightPos[0], ly = lightPos[1], lz = lightPos[2];
    float mag = sqrtf(lx * lx + ly * ly + lz * lz);
    if (mag < 0.01f) mag = 1.0f;

    float sx = (lx / mag) * sunDist;
    float sy = (ly / mag) * sunDist;
    float sz = (lz / mag) * sunDist;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glPushMatrix();
    glTranslatef(sx, sy, sz);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_FALSE);

    GLUquadric* sunQuad = gluNewQuadric();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glColor4f(1.0f, 0.5f, 0.1f, 0.5f);
    // 2. Scale down the spheres so it still looks far away
    gluSphere(sunQuad, 2.5f, 24, 24);

    glColor4f(1.0f, 1.0f, 0.3f, 0.7f);
    gluSphere(sunQuad, 1.8f, 24, 24);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(1.0f, 1.0f, 1.0f);
    gluSphere(sunQuad, 0.9f, 24, 24);

    gluDeleteQuadric(sunQuad);
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

// ============================================================
//  Camera - convert spherical coords to gluLookAt call
// ============================================================
void applyCamera()
{
    float pitchRad = camPitch * PI / 180.0f;
    float yawRad = camYaw * PI / 180.0f;

    // Add charX and charZ to the eye position so the camera orbits character instead of center
    float eyeX = charX + camDist * cosf(pitchRad) * sinf(yawRad);
    float eyeY = camDist * sinf(pitchRad);
    float eyeZ = charZ + camDist * cosf(pitchRad) * cosf(yawRad);

    // Tell the camera to Look At character chest coordinates (charX, 1.5f, charZ)
    gluLookAt(eyeX, eyeY, eyeZ,
        charX, 1.5f, charZ,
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
//  Draw one large floating elemental sword
// ============================================================
// ============================================================
//  3D SWORD DRAWING FUNCTIONS
//  All swords now use proper 3D geometry with side faces.
//  Tip points DOWNWARD (blade extends in -Y direction).
//  Kept all 4 elemental concepts: Fire, Nature, Ice, Wind.
// ============================================================

// Helper: draw a 3D box centered at origin, dimensions w x h x d
void drawBox(float w, float h, float d)
{
    float hw = w * 0.5f, hh = h * 0.5f, hd = d * 0.5f;
    glBegin(GL_QUADS);
    // Front
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-hw, -hh, hd); glTexCoord2f(1, 0); glVertex3f(hw, -hh, hd);
    glTexCoord2f(1, 1); glVertex3f(hw, hh, hd);   glTexCoord2f(0, 1); glVertex3f(-hw, hh, hd);
    // Back
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f(hw, -hh, -hd); glTexCoord2f(1, 0); glVertex3f(-hw, -hh, -hd);
    glTexCoord2f(1, 1); glVertex3f(-hw, hh, -hd); glTexCoord2f(0, 1); glVertex3f(hw, hh, -hd);
    // Left
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, -hh, -hd); glTexCoord2f(1, 0); glVertex3f(-hw, -hh, hd);
    glTexCoord2f(1, 1); glVertex3f(-hw, hh, hd);   glTexCoord2f(0, 1); glVertex3f(-hw, hh, -hd);
    // Right
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(hw, -hh, hd);  glTexCoord2f(1, 0); glVertex3f(hw, -hh, -hd);
    glTexCoord2f(1, 1); glVertex3f(hw, hh, -hd);  glTexCoord2f(0, 1); glVertex3f(hw, hh, hd);
    // Top
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, hh, hd);  glTexCoord2f(1, 0); glVertex3f(hw, hh, hd);
    glTexCoord2f(1, 1); glVertex3f(hw, hh, -hd);  glTexCoord2f(0, 1); glVertex3f(-hw, hh, -hd);
    // Bottom
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, -hh, -hd); glTexCoord2f(1, 0); glVertex3f(hw, -hh, -hd);
    glTexCoord2f(1, 1); glVertex3f(hw, -hh, hd);   glTexCoord2f(0, 1); glVertex3f(-hw, -hh, hd);
    glEnd();
}

// Helper: draw a 3D tapered prism (blade shape) - base at y=0, tip at y=length
//   baseW/baseD = width/depth at base, tipW/tipD = width/depth at tip
//void drawBladePrism(float baseW, float baseD, float tipW, float tipD, float length)
//{
//    float bx = baseW * 0.5f, bz = baseD * 0.5f;
//    float tx = tipW * 0.5f, tz = tipD * 0.5f;
//    glBegin(GL_QUADS);
//    // Front face
//    glNormal3f(0, 0, 1);
//    glVertex3f(-bx, 0, bz); glVertex3f(bx, 0, bz);
//    glVertex3f(tx, length, tz); glVertex3f(-tx, length, tz);
//    // Back face
//    glNormal3f(0, 0, -1);
//    glVertex3f(bx, 0, -bz); glVertex3f(-bx, 0, -bz);
//    glVertex3f(-tx, length, -tz); glVertex3f(tx, length, -tz);
//    // Left face
//    glNormal3f(-1, 0, 0);
//    glVertex3f(-bx, 0, -bz); glVertex3f(-bx, 0, bz);
//    glVertex3f(-tx, length, tz); glVertex3f(-tx, length, -tz);
//    // Right face
//    glNormal3f(1, 0, 0);
//    glVertex3f(bx, 0, bz); glVertex3f(bx, 0, -bz);
//    glVertex3f(tx, length, -tz); glVertex3f(tx, length, tz);
//    glEnd();
//    // Base cap
//    glBegin(GL_QUADS);
//    glNormal3f(0, -1, 0);
//    glVertex3f(-bx, 0, bz); glVertex3f(-bx, 0, -bz);
//    glVertex3f(bx, 0, -bz); glVertex3f(bx, 0, bz);
//    glEnd();
//    // Tip cap
//    glBegin(GL_QUADS);
//    glNormal3f(0, 1, 0);
//    glVertex3f(-tx, length, tz); glVertex3f(tx, length, tz);
//    glVertex3f(tx, length, -tz); glVertex3f(-tx, length, -tz);
//    glEnd();
//}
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

// Helper: draw a 3D diamond-tapered blade (widest in middle)
//   goes from y=0 to y=length, widest at y=midY
void drawLeafBlade(float baseW, float midW, float baseD, float length, float midY)
{
    // Lower half: base -> mid
    float bx = baseW * 0.5f, mx = midW * 0.5f, bz = baseD * 0.5f;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-bx, 0, bz); glVertex3f(bx, 0, bz);
    glVertex3f(mx, midY, bz); glVertex3f(-mx, midY, bz);
    glNormal3f(0, 0, -1);
    glVertex3f(bx, 0, -bz); glVertex3f(-bx, 0, -bz);
    glVertex3f(-mx, midY, -bz); glVertex3f(mx, midY, -bz);
    glNormal3f(-1, 0, 0);
    glVertex3f(-bx, 0, -bz); glVertex3f(-bx, 0, bz);
    glVertex3f(-mx, midY, bz); glVertex3f(-mx, midY, -bz);
    glNormal3f(1, 0, 0);
    glVertex3f(bx, 0, bz); glVertex3f(bx, 0, -bz);
    glVertex3f(mx, midY, -bz); glVertex3f(mx, midY, bz);
    glEnd();
    // Upper half: mid -> tip
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0, 1);
    glVertex3f(-mx, midY, bz); glVertex3f(mx, midY, bz); glVertex3f(0, length, 0);
    glNormal3f(0, 0, -1);
    glVertex3f(mx, midY, -bz); glVertex3f(-mx, midY, -bz); glVertex3f(0, length, 0);
    glNormal3f(-1, 0, 0);
    glVertex3f(-mx, midY, -bz); glVertex3f(-mx, midY, bz); glVertex3f(0, length, 0);
    glNormal3f(1, 0, 0);
    glVertex3f(mx, midY, bz); glVertex3f(mx, midY, -bz); glVertex3f(0, length, 0);
    glEnd();
    // Base cap
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glVertex3f(-bx, 0, bz); glVertex3f(-bx, 0, -bz);
    glVertex3f(bx, 0, -bz); glVertex3f(bx, 0, bz);
    glEnd();
}

// ============================================================
//  Draw swirling 3D energy particles around the attacking sword
// ============================================================
void drawSwordParticles(float attackEnergy)
{
    if (isDrawingShadow) return;

    // Match the element colours, but push them to bright neon values
    float r = 0.92f, g = 0.93f, b = 0.96f;
    switch (robeColour) {
    case 1: r = 1.00f; g = 0.40f; b = 0.10f; break; // Fire: Bright Orange/Red
    case 2: r = 0.30f; g = 1.00f; b = 0.50f; break; // Nature: Neon Green
    case 3: r = 0.20f; g = 0.60f; b = 1.00f; break; // Water: Deep Cyan/Blue
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for pure light
    glDepthMask(GL_FALSE);

    int numParticles = 45;
    glBegin(GL_QUADS);
    for (int i = 0; i < numParticles; i++)
    {
        // streamTime flows smoothly from 0.0 to 1.0
        float streamTime = fmodf((idleTimer * 2.5f) + (i * 0.137f), 1.0f);

        // Rapid swirling angle (spins 720 degrees as it travels)
        float angle = (i * 45.0f + streamTime * 720.0f) * PI / 180.0f;

        // Travel down the blade (Local Y = 0 at the guard, 1.6 at the tip)
        float pY = streamTime * 1.6f;

        // Swirl radius starts tight at the guard and flares outward
        float pRadius = 0.06f + (streamTime * 0.30f * attackEnergy);

        float pX = cosf(angle) * pRadius;
        float pZ = sinf(angle) * pRadius;

        // Size grows slightly, Alpha fades out as it hits the tip
        float pSize = 0.012f + (streamTime * 0.015f);
        float pAlpha = (1.0f - streamTime) * attackEnergy;

        glColor4f(r, g, b, pAlpha);

        // --- 3D STAR TRICK ---
        // 1. Draw diamond on the XY Plane
        glVertex3f(pX, pY + pSize, pZ);
        glVertex3f(pX + pSize, pY, pZ);
        glVertex3f(pX, pY - pSize, pZ);
        glVertex3f(pX - pSize, pY, pZ);

        // 2. Draw intersecting diamond on the ZY Plane
        glVertex3f(pX, pY + pSize, pZ);
        glVertex3f(pX, pY, pZ + pSize);
        glVertex3f(pX, pY - pSize, pZ);
        glVertex3f(pX, pY, pZ - pSize);
    }
    glEnd();

    glPopAttrib(); // Restore normal rendering
}

void applySwordTransform(float bobAngle, float side)
{
    // SUMMON MODE phases 1+2: completely skip drawing back swords
    if (summonPhase >= 1 && !ultimateAttackOn)
        return;

    float bobY = sinf(bobAngle * PI / 180.0f) * 0.28f;

    // =========================================================
    //  THE ULTIMATE GATLING GUN ATTACK
    // =========================================================
    if (ultimateAttackOn && currentUltimateIndex != -1)
    {
        int swordIndex = currentUltimateIndex; // 0 through 7

        // 1. Calculate the overhead Fan Shape (-70 to +70 degrees)
        float fanAngle = (swordIndex - 3.5f) * 20.0f * PI / 180.0f;

        float idleX = sinf(fanAngle) * 3.0f;                      // Fan out 3 units wide
        float idleY = 3.5f + cosf(fanAngle) * 2.0f + bobY;        // Arch over chracter head
        float idleZ = -1.2f - fabsf(swordIndex - 3.5f) * 0.3f;    // Curve backwards like a cape

        float stabX = 0.0f;
        float stabY = 2.60f;
        float stabZ = 4.0f; // Thrust massive distance forward

        // 2. STAGGER THE TIMING: Each sword waits 0.15 seconds before firing!
        float rawTime = ultimateTimer - (swordIndex * 0.15f);

        float cx = idleX, cy = idleY, cz = idleZ;
        float pitch = 15.0f;
        float yaw = (swordIndex - 3.5f) * -10.0f; // Aim inwards towards center
        float roll = (swordIndex - 3.5f) * -15.0f; // Flare outwards
        float attackEnergy = 0.0f;

        // 3. THE CONTINUOUS RAPID THRUST LOOP
        if (rawTime > 0.0f)
        {
            // fmodf forces the time to loop every 1.2 timer units!
            // This means the sword fires, pulls back, and fires again infinitely.
            float localTime = fmodf(rawTime, 1.2f);

            if (localTime < 1.0f) // The thrust takes 1.0 unit of time
            {
                float stabProgress = sinf(localTime * PI);
                stabProgress = powf(stabProgress, 0.6f);

                float rotProgress = stabProgress * 5.0f;
                if (rotProgress > 1.0f) rotProgress = 1.0f;

                cx = idleX + (stabX - idleX) * stabProgress;
                cy = idleY + (stabY - idleY) * stabProgress;
                cz = idleZ + (stabZ - idleZ) * stabProgress;

                pitch = 15.0f + (90.0f - 15.0f) * rotProgress; // Horizontal forward aim
                yaw = yaw * (1.0f - rotProgress);
                roll = roll * (1.0f - rotProgress);

                attackEnergy = stabProgress * 3.0f;
            }
        }

        glTranslatef(cx, cy, cz);
        glRotatef(yaw, 0.0f, 1.0f, 0.0f);
        glRotatef(roll, 0.0f, 0.0f, 1.0f);
        glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(pitch, 1.0f, 0.0f, 0.0f);

        // Explode into elemental particles when firing!
        if (attackEnergy > 0.01f) drawSwordParticles(attackEnergy);
    }
    // =========================================================
    //  NORMAL SINGLE ATTACK / IDLE
    // =========================================================
    else
    {
        // 1. Figure out if THIS specific sword is the one attacking
        int s = (side > 0.0f) ? 0 : 1;
        bool isAttackingSword = attackOn && ((attackPhase == 0 && s == 0) || (attackPhase == 1 && s == 1));

        if (isAttackingSword)
        {
            // Smoothly map the wind-up phase
            float tPull = attackWindUp * attackWindUp * (3.0f - 2.0f * attackWindUp);
            float stabProgress = attackStab;

            // --- ANIMATION POSITIONS ---
            // 1. Idle rest position (Start)
            float idleX = -side * 1.3f;
            float idleY = 3.0f + bobY / 2;
            float idleZ = -0.6f;

            // 2. Ready position (Winds backwards and slightly up)
            float readyX = -side * 1.3f;
            float readyY = 3.80f;
            float readyZ = -1.50f; // Pulls back behind the character

            // 3. Stab target (Thrust towards the front)
            float stabX = 0.0f;       // Centers on the chest
            float stabY = 2.60f;      // Lowers to stab height
            float stabZ = 2.50f;      // Thrusts far forward

            // Interpolate the positions
            float cx = idleX + (readyX - idleX) * tPull + (stabX - readyX) * stabProgress;
            float cy = idleY + (readyY - idleY) * tPull + (stabY - readyY) * stabProgress;
            float cz = idleZ + (readyZ - idleZ) * tPull + (stabZ - readyZ) * stabProgress;

            glTranslatef(cx, cy, cz);

            // --- ANIMATION ROTATIONS ---
            // Pitch: idle=15 (tip down), ready=-60 (tip pointing up/back), stab=-60
            float idlePitch = 15.0f;
            float readyPitch = -60.0f;
            float stabPitch = -60.0f;
            float pitch = idlePitch + (readyPitch - idlePitch) * tPull + (stabPitch - readyPitch) * stabProgress;

            // Yaw: Twist outward during windup, snap to center on stab
            float idleYaw = side * 18.0f;
            float readyYaw = side * 40.0f;
            float stabYaw = side * -5.0f;
            float yaw = idleYaw + (readyYaw - idleYaw) * tPull + (stabYaw - readyYaw) * stabProgress;

            // Apply rotations in correct order
            glRotatef(yaw, 0.0f, 1.0f, 0.0f);
            glRotatef(pitch, 1.0f, 0.0f, 0.0f);
            glRotatef(180.0f, 0.0f, 0.0f, 1.0f); // Base flip so tip points down

            // SWORD AURA PARTICLES
            // Calculate the same explosive attack energy used by the halo
            float attackEnergy = attackWindUp + (attackStab * 1.5f);
            if (attackEnergy > 0.01f) {
                drawSwordParticles(attackEnergy);
            }
        }
        else
        {
            // Non-attacking sword: push it backwards out of the way if an attack is happening
            float pushBackZ = attackOn ? -1.0f : 0.0f;

            glTranslatef(-side * 1.3f, 3.0f + bobY / 2, -0.6f);
            glRotatef(side * 18.0f, 0.0f, 0.0f, 1.0f);
            glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
            glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
        }
    }
}

// ============================================================
//  FIRE SWORD - texture on blade + handle only
// ============================================================
void drawFireSword(float bobAngle, float side)
{
    glPushMatrix();
    applySwordTransform(bobAngle, side);

    // =====================================================
    // BLADE: textured deep red
    // =====================================================
    bool useBladeTex = (texMode == 0 && texRedSword != 0);
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    if (useBladeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRedSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.80f, 0.08f, 0.02f);
    }
    drawBladePrism(0.06f, 0.025f, 0.002f, 0.002f, 1.40f);
    if (useBladeTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // =====================================================
    // RED OVAL GLOW AROUND BLADE
    // A stretched ellipsoid sitting along the blade length
    // =====================================================
// Fire glow   animated like a living flame
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    int   numLayers = 100;
    float baseY = -0.1f;
    float baseScaleX = 0.05f;
    float baseScaleY = 0.3f;

    for (int i = 0; i < numLayers; i++)
    {
        float t = (float)i / (numLayers - 1);

        // Phase offset for layers
        float layerPhase = t * 2.5f;

        // 1. Moderate pulse   Increased from 0.6f to 1.1f
        float breathe = sinf(idleTimer * 1.1f + layerPhase) * 0.11f;

        // 2. Faster flicker   Increased from 2.2f/3.5f to 4.2f/6.0f
        // This gives back that "fire" energy without being too jittery
        float flicker = sinf(idleTimer * 4.2f + layerPhase * 1.8f) * 0.05f
            + sinf(idleTimer * 6.0f + layerPhase * 0.7f) * 0.025f;

        // 3. Upward drift   Increased from 0.8f to 1.4f
        float drift = sinf(idleTimer * 1.4f + layerPhase * 1.2f) * 0.035f * t;

        // 4. Side sway   Increased from 0.4f to 0.9f
        float sway = sinf(idleTimer * 0.9f + layerPhase * 0.5f) * 0.010f * t;

        // Apply animation to scale
        float sX = (baseScaleX + t * 0.15f) * (1.0f + breathe * 0.4f + flicker * 0.2f);
        float sY = (baseScaleY + t * 0.3f) * 2.0f * (1.0f + breathe * 0.9f + flicker * 0.4f);
        float sZ = 0.05f;

        // Alpha intensity
        float alpha = 0.10f * (1.0f - t) * (0.80f + breathe * 0.4f + flicker * 0.6f);
        if (alpha < 0.0f) alpha = 0.0f;


        glPushMatrix();
        glTranslatef(sway, baseY + 0.65f + drift, 0.0f);
        glScalef(sX * 1.2f, sY, sZ);
        glColor4f(0.9, 0.1, 0, alpha / 8);
        gluSphere(quad, 1.0f, 16, 16);
        glPopMatrix();
    }

    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);



    // =====================================================
    // Blade center ridge glow
    // =====================================================
    glColor3f(1.00f, 0.50f, 0.08f);
    glPushMatrix(); glTranslatef(0, 0.05f, 0);
    drawBladePrism(0.008f, 0.030f, 0.001f, 0.030f, 1.40f); glPopMatrix();

    // =====================================================
    // FIRE TONGUES + glow per tongue
    // =====================================================
    struct FlameData { float y, side, lean, w, h; };
    FlameData flames[] = {
        { 0.10f,  1.0f, -38.0f, 0.072f, 0.200f },
        { 0.13f, -1.0f, -35.0f, 0.068f, 0.185f },
        { 0.22f,  1.0f, -42.0f, 0.065f, 0.175f },
        { 0.30f, -1.0f, -36.0f, 0.060f, 0.160f },
        { 0.38f,  1.0f, -44.0f, 0.058f, 0.155f },
        { 0.46f, -1.0f, -38.0f, 0.055f, 0.145f },
        { 0.55f,  1.0f, -40.0f, 0.050f, 0.130f },
        { 0.62f, -1.0f, -36.0f, 0.046f, 0.120f },
        { 0.70f,  1.0f, -42.0f, 0.040f, 0.105f },
        { 0.78f, -1.0f, -35.0f, 0.034f, 0.090f },
        { 0.86f,  1.0f, -40.0f, 0.028f, 0.075f },
        { 0.93f, -1.0f, -38.0f, 0.022f, 0.058f },
    };
    int numFlames = sizeof(flames) / sizeof(flames[0]);

    for (int f = 0; f < numFlames; f++)
    {
        float fy = flames[f].y;
        float fs = flames[f].side;
        float lean = flames[f].lean * fs;
        float w = flames[f].w;
        float h = flames[f].h;

        // Solid flame layers
        glColor3f(0.85f, 0.12f, 0.02f);
        glPushMatrix(); glTranslatef(fs * w * 0.85f, fy, 0); glRotatef(lean, 0, 0, 1);
        drawBladePrism(w, 0.022f, 0.001f, 0.012f, h); glPopMatrix();

        glColor3f(1.00f, 0.38f, 0.05f);
        glPushMatrix(); glTranslatef(fs * w * 0.65f, fy + h * 0.06f, 0); glRotatef(lean * 0.85f, 0, 0, 1);
        drawBladePrism(w * 0.68f, 0.020f, 0.001f, 0.010f, h * 0.80f); glPopMatrix();

        glColor3f(1.00f, 0.82f, 0.28f);
        glPushMatrix(); glTranslatef(fs * w * 0.45f, fy + h * 0.12f, 0); glRotatef(lean * 0.70f, 0, 0, 1);
        drawBladePrism(w * 0.36f, 0.014f, 0.001f, 0.007f, h * 0.58f); glPopMatrix();

        glColor3f(1.00f, 0.96f, 0.70f);
        glPushMatrix(); glTranslatef(fs * w * 0.30f, fy + h * 0.20f, 0); glRotatef(lean * 0.55f, 0, 0, 1);
        drawBladePrism(w * 0.18f, 0.007f, 0.001f, 0.004f, h * 0.36f); glPopMatrix();

        glColor3f(0.90f, 0.22f, 0.04f);
        glPushMatrix(); glTranslatef(-fs * w * 0.30f, fy + h * 0.05f, 0); glRotatef(-lean * 0.45f, 0, 0, 1);
        drawBladePrism(w * 0.30f, 0.014f, 0.001f, 0.008f, h * 0.48f); glPopMatrix();

        // Flame glow halo
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glColor4f(1.00f, 0.42f, 0.04f, 0.64f);
        glPushMatrix(); glTranslatef(fs * w * 0.85f, fy - h * 0.05f, 0); glRotatef(lean, 0, 0, 1);
        drawBladePrism(w * 1.60f, 0.038f, 0.002f, 0.018f, h * 1.20f); glPopMatrix();
        glColor4f(1.00f, 0.18f, 0.02f, 0.32f);
        glPushMatrix(); glTranslatef(fs * w * 0.85f, fy - h * 0.08f, 0); glRotatef(lean, 0, 0, 1);
        drawBladePrism(w * 2.20f, 0.055f, 0.002f, 0.025f, h * 1.40f); glPopMatrix();
        glColor4f(1.00f, 0.90f, 0.60f, 0.40f);
        glPushMatrix(); glTranslatef(fs * w * 0.35f, fy + h * 0.15f, 0); glRotatef(lean * 0.6f, 0, 0, 1);
        drawBladePrism(w * 0.50f, 0.020f, 0.001f, 0.008f, h * 0.55f); glPopMatrix();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // Base bloom
    glColor3f(0.88f, 0.15f, 0.02f);
    glPushMatrix(); glTranslatef(0.06f, 0.05f, 0); glRotatef(-20, 0, 0, 1);
    drawBladePrism(0.08f, 0.028f, 0.001f, 0.014f, 0.22f); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.06f, 0.05f, 0); glRotatef(20, 0, 0, 1);
    drawBladePrism(0.08f, 0.028f, 0.001f, 0.014f, 0.22f); glPopMatrix();
    glColor3f(1.00f, 0.45f, 0.06f);
    glPushMatrix(); glTranslatef(0.04f, 0.08f, 0); glRotatef(-16, 0, 0, 1);
    drawBladePrism(0.050f, 0.018f, 0.001f, 0.009f, 0.16f); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.04f, 0.08f, 0); glRotatef(16, 0, 0, 1);
    drawBladePrism(0.050f, 0.018f, 0.001f, 0.009f, 0.16f); glPopMatrix();
    glColor3f(1.00f, 0.85f, 0.30f);
    glPushMatrix(); glTranslatef(0, 0.10f, 0);
    drawBladePrism(0.022f, 0.012f, 0.001f, 0.006f, 0.10f); glPopMatrix();

    // Base bloom glow
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glColor4f(1.00f, 0.40f, 0.05f, 0.8f);
    glPushMatrix(); glTranslatef(0, 0.0f, 0);
    drawBladePrism(0.28f, 0.08f, 0.002f, 0.008f, 0.30f); glPopMatrix();
    glColor4f(1.00f, 0.20f, 0.02f, 0.8f);
    glPushMatrix(); glTranslatef(0, -0.02f, 0);
    drawBladePrism(0.38f, 0.10f, 0.002f, 0.010f, 0.38f); glPopMatrix();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // =====================================================
    // GUARD: gold texture on entire guard area
    // (collar + scroll wings + knobs)
    // =====================================================
    bool useGoldTex = (texMode == 0 && texGoldSword != 0);
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.75f, 0.52f, 0.08f);
    }

    // Central collar
    glPushMatrix(); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.055f, 0.048f, 0.07f, 12, 2);
    gluDisk(quad, 0, 0.055f, 12, 1);
    glTranslatef(0, 0, 0.07f); gluDisk(quad, 0, 0.048f, 12, 1);
    glPopMatrix();

    // Left scroll wing
    if (!useGoldTex) glColor3f(0.85f, 0.62f, 0.10f);
    for (int s = 0; s < 5; s++) {
        float t = s / 4.0f; float ang = -10 + t * 70;
        float rx = -0.10f - t * 0.18f; float ry = 0.02f + t * 0.14f;
        float sz = 0.048f * (1 - t * 0.4f);
        glPushMatrix(); glTranslatef(rx, ry, 0); glRotatef(ang, 0, 0, 1);
        drawBox(sz * 1.6f, sz, sz); glPopMatrix();
    }
    // Right scroll wing
    for (int s = 0; s < 5; s++) {
        float t = s / 4.0f; float ang = 10 - t * 70;
        float rx = 0.10f + t * 0.18f; float ry = 0.02f + t * 0.14f;
        float sz = 0.048f * (1 - t * 0.4f);
        glPushMatrix(); glTranslatef(rx, ry, 0); glRotatef(ang, 0, 0, 1);
        drawBox(sz * 1.6f, sz, sz); glPopMatrix();
    }

    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    // Scroll tip knobs (gold texture too)
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.96f, 0.78f, 0.22f);
    }
    glPushMatrix(); glTranslatef(-0.30f, 0.16f, 0); gluSphere(quad, 0.032f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(0.30f, 0.16f, 0); gluSphere(quad, 0.032f, 8, 8); glPopMatrix();
    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    // Center gem (no texture - keep red gem)
    glColor3f(1.00f, 0.12f, 0.04f);
    gluSphere(quad, 0.050f, 10, 10);

    // =====================================================
    // HANDLE: textured
    // =====================================================
    bool useHandleTex = (texMode == 0 && texRedHandle != 0);
    if (useHandleTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRedHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.32f, 0.12f, 0.03f);
    }
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.036f, 0.028f, 0.32f, 10, 4); glPopMatrix();
    if (useHandleTex) glDisable(GL_TEXTURE_2D);

    glColor3f(0.22f, 0.08f, 0.02f);
    glPushMatrix(); glTranslatef(0, -0.01f, 0); glRotatef(90, 1, 0, 0);
    gluDisk(quad, 0, 0.036f, 10, 1); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glRotatef(-90, 1, 0, 0);
    gluDisk(quad, 0, 0.028f, 10, 1); glPopMatrix();

    // Gold grip bands - gold texture
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.88f, 0.66f, 0.12f);
    }
    for (int b = 0; b < 4; b++) {
        glPushMatrix(); glTranslatef(0, -0.07f - b * 0.07f, 0); glRotatef(-90, 1, 0, 0);
        gluCylinder(quad, 0.042f, 0.042f, 0.014f, 10, 1);
        gluDisk(quad, 0, 0.042f, 10, 1);
        glTranslatef(0, 0, 0.014f); gluDisk(quad, 0, 0.042f, 10, 1);
        glPopMatrix();
    }
    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // POMMEL - gold texture on sphere, red on spike
    // =====================================================
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.85f, 0.62f, 0.10f);
    }
    glPushMatrix(); glTranslatef(0, -0.3f, 0); glScalef(1, 0.55f, 1);
    gluSphere(quad, 0.052f, 12, 10); glPopMatrix();
    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    glColor3f(1.0f, 0.30f, 0.04f);
    glPushMatrix(); glTranslatef(0, -0.31f, 0); glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0.018f, 0.001f, 0.18f, 8, 2); glPopMatrix();
    glColor3f(1.0f, 0.80f, 0.25f);
    glPushMatrix(); glTranslatef(0, -0.31f, 0); glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0.007f, 0.001f, 0.12f, 6, 1); glPopMatrix();

    glPopMatrix();
}

// ============================================================
//  NATURE SWORD 
// ============================================================
void drawNatureSword(float bobAngle, float side)
{
    glPushMatrix();
    applySwordTransform(bobAngle, side);

    // Texture flags
    bool useBladeTex = (texMode == 0 && texGreenSword != 0);
    bool useDarkGreenTex = (texMode == 0 && texDarkGreenSword != 0);
    bool useSilverTex = (texMode == 0 && texSilverSword != 0);
    bool useHandleTex = (texMode == 0 && texGreenHandle != 0);

    // =====================================================
    // BLADE: green texture
    // =====================================================
    glPushMatrix(); glTranslatef(0, 0.05f, 0);
    if (useBladeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.10f, 0.72f, 0.35f); }
    drawBladePrism(0.11f, 0.030f, 0.11f, 0.030f, 1.05f);
    glPopMatrix();

    glPushMatrix(); glTranslatef(0, 1.10f, 0);
    if (!useBladeTex) glColor3f(0.10f, 0.72f, 0.35f);
    drawBladePrism(0.11f, 0.030f, 0.002f, 0.002f, 0.35f);
    glPopMatrix();
    if (useBladeTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
// OVAL GLOW AROUND BLADE
// A stretched ellipsoid sitting along the blade length
// =====================================================
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);             // Prevents layers from clipping each other

    int numLayers = 100;
    float baseY = -0.1f;
    float baseScaleX = 0.05f;
    float baseScaleY = 0.3f;

    for (int i = 0; i < numLayers; i++)
    {
        float t = (float)i / (numLayers - 1);

        // Phase offset for layers
        float layerPhase = t * 2.5f;

        // 1. Moderate pulse   Increased from 0.6f to 1.1f
        float breathe = sinf(idleTimer * 1.1f + layerPhase) * 0.11f;

        // 2. Faster flicker   Increased from 2.2f/3.5f to 4.2f/6.0f
        // This gives back that "fire" energy without being too jittery
        float flicker = sinf(idleTimer * 4.2f + layerPhase * 1.8f) * 0.05f
            + sinf(idleTimer * 6.0f + layerPhase * 0.7f) * 0.025f;

        // 3. Upward drift   Increased from 0.8f to 1.4f
        float drift = sinf(idleTimer * 1.4f + layerPhase * 1.2f) * 0.035f * t;

        // 4. Side sway   Increased from 0.4f to 0.9f
        float sway = sinf(idleTimer * 0.9f + layerPhase * 0.5f) * 0.010f * t;

        // Apply animation to scale
        float sX = (baseScaleX + t * 0.15f) * (1.0f + breathe * 0.4f + flicker * 0.2f);
        float sY = (baseScaleY + t * 0.3f) * 2.0f * (1.0f + breathe * 0.9f + flicker * 0.4f);
        float sZ = 0.05f;

        // Alpha intensity
        float alpha = 0.10f * (1.0f - t) * (0.80f + breathe * 0.4f + flicker * 0.6f);
        if (alpha < 0.0f) alpha = 0.0f;


        glPushMatrix();
        glTranslatef(sway, baseY + 0.65f + drift, 0.0f);

        // Apply the scales to the sphere to make it an oval
        glScalef(sX, sY, sZ);

        // Pure intense Red
        glColor4f(0.30f, 1.00f, 0.50f, alpha / 10);

        // Back to the oval glow
        gluSphere(quad, 1.0f, 16, 16);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);




    // =====================================================
    // INNER LIGHTER GREEN ACCENT: darkGreenSword texture
    // =====================================================
    if (useDarkGreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texDarkGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.30f, 0.90f, 0.55f); }
    glPushMatrix(); glTranslatef(0, 0.05f, 0.002f);
    drawBladePrism(0.055f, 0.010f, 0.055f, 0.010f, 1.05f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.10f, 0.002f);
    drawBladePrism(0.055f, 0.010f, 0.001f, 0.001f, 0.35f); glPopMatrix();
    if (useDarkGreenTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // DARK SPINE: darkGreenSword texture
    // =====================================================
    if (useDarkGreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texDarkGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.04f, 0.35f, 0.14f); }
    glPushMatrix(); glTranslatef(0, 0.05f, 0);
    drawBladePrism(0.008f, 0.032f, 0.008f, 0.032f, 1.05f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.10f, 0);
    drawBladePrism(0.008f, 0.032f, 0.001f, 0.002f, 0.35f); glPopMatrix();
    if (useDarkGreenTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // GREEN DIAMOND: darkGreenSword texture
    // =====================================================
    glPushMatrix();
    if (useDarkGreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texDarkGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.1f, 0.5f, 0.15f); }
    glTranslatef(0, 0.04f, 0); glScalef(1.2f, 1.2f, 1.2f);
    // Bottom cone
    glPushMatrix(); glTranslatef(0, 0.18f, 0); glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0, 0.045f, 0.08f, 12, 2); glPopMatrix();
    // Top cone
    glPushMatrix(); glTranslatef(0, 0.02f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0, 0.045f, 0.08f, 12, 2); glPopMatrix();
    // Equator band
    glPushMatrix(); glTranslatef(0, 0.1f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.047f, 0.047f, 0.008f, 12, 1);
    gluDisk(quad, 0, 0.047f, 12, 1);
    glTranslatef(0, 0, 0.008f); gluDisk(quad, 0, 0.047f, 12, 1);
    glPopMatrix();
    if (useDarkGreenTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // =====================================================
    // RING: silver texture on tube + beads + border
    //       darkGreen texture on filled center disc + gem
    // =====================================================
    glPushMatrix();
    glRotatef(180, 1, 0, 0); glScalef(0.8f, 0.55f, 1); glTranslatef(0, -0.15f, 0);
    float ringR = 0.12f, tubeR = 0.020f; int ringSegs = 20;

    // Ring tube - silver
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.78f, 0.80f, 0.84f); }
    for (int i = 0; i < ringSegs; i++) {
        float a0 = (float)i / ringSegs * 2 * PI;
        float a1 = (float)(i + 1) / ringSegs * 2 * PI;
        float x0 = cosf(a0) * ringR, y0 = sinf(a0) * ringR;
        float x1 = cosf(a1) * ringR, y1 = sinf(a1) * ringR;
        float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
        float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        float ang = atan2f(y1 - y0, x1 - x0) * 180 / PI;
        glPushMatrix(); glTranslatef(mx, my, 0); glRotatef(ang, 0, 0, 1); glRotatef(90, 0, 1, 0);
        gluCylinder(quad, tubeR, tubeR, len, 6, 1);
        gluDisk(quad, 0, tubeR, 6, 1); glTranslatef(0, 0, len); gluDisk(quad, 0, tubeR, 6, 1);
        glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Bead decorations - silver
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.88f, 0.90f, 0.95f); }
    for (int i = 0; i < 10; i++) {
        float a = (float)i / 10 * 2 * PI;
        glPushMatrix(); glTranslatef(cosf(a) * ringR, sinf(a) * ringR, 0);
        gluSphere(quad, 0.013f, 6, 6); glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Filled center disc - darkGreen
    if (useDarkGreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texDarkGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.10f, 0.68f, 0.30f); }
    glPushMatrix(); glTranslatef(0, 0, tubeR * 0.5f);
    gluDisk(quad, 0, ringR - tubeR, 20, 3); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 0, -tubeR * 0.5f); glRotatef(180, 1, 0, 0);
    gluDisk(quad, 0, ringR - tubeR, 20, 3); glPopMatrix();

    // Center gem sphere + cylinder - darkGreen
    glPushMatrix();
    if (!useDarkGreenTex) glColor3f(0.1f, 0.5f, 0.15f);
    glScalef(1, 1.2f, 0.8f);
    gluSphere(quad, 0.04f, 15, 15);
    glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0.04f, 0.04f, 0.05f, 20, 1);
    glPopMatrix();
    if (useDarkGreenTex) glDisable(GL_TEXTURE_2D);

    // Inner border ring - darkGreen
    if (useDarkGreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texDarkGreenSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.05f, 0.40f, 0.18f); }
    glPushMatrix(); glTranslatef(0, 0, tubeR * 0.5f);
    gluDisk(quad, ringR - tubeR - 0.008f, ringR - tubeR, 20, 1); glPopMatrix();
    if (useDarkGreenTex) glDisable(GL_TEXTURE_2D);

    glPopMatrix(); // end ring

    // =====================================================
    // CONNECTOR: silver texture
    // =====================================================
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.72f, 0.74f, 0.78f); }
    glPushMatrix(); glTranslatef(0, -0.02f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.025f, 0.025f, 0.040f, 10, 1);
    gluDisk(quad, 0, 0.025f, 10, 1);
    glTranslatef(0, 0, 0.040f); gluDisk(quad, 0, 0.025f, 10, 1);
    glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // HANDLE: green handle texture
    // =====================================================
    if (useHandleTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGreenHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.1f, 0.5f, 0.15f); }
    glPushMatrix(); glTranslatef(0, -0.3f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.028f, 0.048f, 0.32f, 5, 4);
    gluDisk(quad, 0, 0.028f, 10, 1);
    glTranslatef(0, 0, 0.32f); gluDisk(quad, 0, 0.018f, 10, 1);
    glPopMatrix();
    glPushMatrix(); glTranslatef(0, -0.4f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.048f, 0.018f, 0.32f, 5, 4);
    gluDisk(quad, 0, 0.028f, 10, 1);
    glTranslatef(0, 0, 0.32f); gluDisk(quad, 0, 0.018f, 10, 1);
    glPopMatrix();
    if (useHandleTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // SILVER GRIP BANDS: silver texture
    // =====================================================
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.76f, 0.78f, 0.82f); }
    glPushMatrix(); glTranslatef(0, -0.25f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.035f, 0.035f, 0.08f, 10, 1);
    gluDisk(quad, 0, 0.035f, 10, 1);
    glTranslatef(0, 0, 0.030f); gluDisk(quad, 0, 0.035f, 10, 1);
    glPopMatrix();

    glPushMatrix(); glTranslatef(0, -0.03f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.040f, 10, 1);
    gluDisk(quad, 0, 0.06f, 10, 1);
    glTranslatef(0, 0, 0.030f); gluDisk(quad, 0, 0.06f, 10, 1);
    glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // POMMEL: silver texture
    // =====================================================
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else { glColor3f(0.76f, 0.78f, 0.82f); }
    glPushMatrix(); glTranslatef(0, -0.4f, 0); glScalef(1, 0.35f, 1);
    gluSphere(quad, 0.048f, 10, 8); glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

// ============================================================
//  WATER SWORD
// ============================================================
void drawWaterSword(float bobAngle, float side)
{
    glPushMatrix();
    applySwordTransform(bobAngle, side);

    // Texture flags
    bool useBladeTex = (texMode == 0 && texBlueSword != 0);
    bool useLightBlueTex = (texMode == 0 && texLightBlueSword != 0);
    bool useSilverTex = (texMode == 0 && texSilverSword != 0);
    bool useSeaTex = (texMode == 0 && texSeaSword != 0);
    bool useHandleTex = (texMode == 0 && texBlueHandle != 0);

    // =====================================================
    // BLADE: texBlueSword (translucent)
    // =====================================================
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (useBladeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBlueSword);
        glColor4f(1.0f, 1.0f, 1.0f, 0.85f);
    }
    else {
        glColor4f(0.50f, 0.78f, 1.00f, 0.85f);
    }
    glPushMatrix(); glTranslatef(0, 0.2f, 0);
    drawBladePrism(0.13f, 0.032f, 0.13f, 0.032f, 0.95f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.15f, 0);
    drawBladePrism(0.13f, 0.032f, 0.003f, 0.003f, 0.38f); glPopMatrix();
    if (useBladeTex) glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);


    // =====================================================
    // OVAL GLOW AROUND BLADE
    // A stretched ellipsoid sitting along the blade length
    // =====================================================
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);             // Prevents layers from clipping each other

    int numLayers = 100;
    float baseY = -0.1f;
    float baseScaleX = 0.05f;
    float baseScaleY = 0.3f;

    for (int i = 0; i < numLayers; i++)
    {
        float t = (float)i / (numLayers - 1);

        // Phase offset for layers
        float layerPhase = t * 2.5f;

        // 1. Moderate pulse   Increased from 0.6f to 1.1f
        float breathe = sinf(idleTimer * 1.1f + layerPhase) * 0.11f;

        // 2. Faster flicker   Increased from 2.2f/3.5f to 4.2f/6.0f
        // This gives back that "fire" energy without being too jittery
        float flicker = sinf(idleTimer * 4.2f + layerPhase * 1.8f) * 0.05f
            + sinf(idleTimer * 6.0f + layerPhase * 0.7f) * 0.025f;

        // 3. Upward drift   Increased from 0.8f to 1.4f
        float drift = sinf(idleTimer * 1.4f + layerPhase * 1.2f) * 0.035f * t;

        // 4. Side sway   Increased from 0.4f to 0.9f
        float sway = sinf(idleTimer * 0.9f + layerPhase * 0.5f) * 0.010f * t;

        // Apply animation to scale
        float sX = (baseScaleX + t * 0.15f) * (1.0f + breathe * 0.4f + flicker * 0.2f);
        float sY = (baseScaleY + t * 0.3f) * 2.0f * (1.0f + breathe * 0.9f + flicker * 0.4f);
        float sZ = 0.05f;

        // Alpha intensity
        float alpha = 0.10f * (1.0f - t) * (0.80f + breathe * 0.4f + flicker * 0.6f);
        if (alpha < 0.0f) alpha = 0.0f;


        glPushMatrix();
        glTranslatef(sway, baseY + 0.65f + drift, 0.0f);

        // Apply the scales to the sphere to make it an oval
        glScalef(sX, sY, sZ);

        glColor4f(0.10f, 0.40f, 1.00f, alpha / 8);

        // Back to the oval glow
        gluSphere(quad, 1.0f, 16, 16);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);




    // =====================================================
    // INNER CRYSTAL LAYER: texLightBlueSword
    // =====================================================
    glPushMatrix(); glTranslatef(0, 0.2f, 0); drawBox(0.09f, 0.03f, 0.038f); glPopMatrix();

    if (useLightBlueTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texLightBlueSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.82f, 0.94f, 1.00f);
    }
    glPushMatrix(); glTranslatef(0, 0.2f, 0);
    drawBladePrism(0.065f, 0.038f, 0.065f, 0.038f, 0.95f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.15f, 0);
    drawBladePrism(0.065f, 0.038f, 0.001f, 0.001f, 0.38f); glPopMatrix();
    if (useLightBlueTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // WAVE RIBBONS: texLightBlueSword
    // =====================================================
    int waveSegs = 32; float waveLen = 0.25f;

    if (useLightBlueTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texLightBlueSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.60f, 0.88f, 1.00f);
    }
    for (int s = 0; s < waveSegs; s++) {
        float t0 = (float)s / waveSegs, t1 = (float)(s + 1) / waveSegs;
        float angle0 = t0 * 2.25f * PI, angle1 = t1 * 2.25f * PI;
        float rx0 = 0.045f - t0 * 0.02f, rx1 = 0.045f - t1 * 0.02f;
        float x0 = cosf(angle0) * rx0, z0 = sinf(angle0) * rx0 * 0.5f;
        float x1 = cosf(angle1) * rx1, z1 = sinf(angle1) * rx1 * 0.5f;
        float y0 = t0 * waveLen, y1 = t1 * waveLen;
        glPushMatrix(); glTranslatef(x0, y0, z0);
        glRotatef(90, 1, 0, 0); glRotatef(135, 0, 0, 1);
        float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        float len = sqrtf(dx * dx + dy * dy + dz * dz);
        if (len > 0.0001f) { float ax = -dz, az = dx; float angDeg = acosf(dy / len) * 180 / PI; glRotatef(angDeg, ax, 0, az); }
        float st = 0.020f - t0 * 0.008f;
        gluCylinder(quad, st, st, len, 6, 1); gluDisk(quad, 0, st, 6, 1);
        glTranslatef(0, 0, len); gluDisk(quad, 0, st, 6, 1); glPopMatrix();
    }
    for (int s = 0; s < waveSegs; s++) {
        float t0 = (float)s / waveSegs, t1 = (float)(s + 1) / waveSegs;
        float angle0 = t0 * 2.25f * PI + PI, angle1 = t1 * 2.25f * PI + PI;
        float rx0 = 0.045f - t0 * 0.02f, rx1 = 0.045f - t1 * 0.02f;
        float x0 = cosf(angle0) * rx0, z0 = sinf(angle0) * rx0 * 0.5f;
        float x1 = cosf(angle1) * rx1, z1 = sinf(angle1) * rx1 * 0.5f;
        float y0 = t0 * waveLen, y1 = t1 * waveLen;
        glPushMatrix(); glTranslatef(x0, y0, z0);
        glRotatef(90, 1, 0, 0); glRotatef(135, 0, 0, 1);
        float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        float len = sqrtf(dx * dx + dy * dy + dz * dz);
        if (len > 0.0001f) { float ax = -dz, az = dx; float angDeg = acosf(dy / len) * 180 / PI; glRotatef(angDeg, ax, 0, az); }
        float st = 0.016f - t0 * 0.006f;
        gluCylinder(quad, st, st, len, 6, 1); gluDisk(quad, 0, st, 6, 1);
        glTranslatef(0, 0, len); gluDisk(quad, 0, st, 6, 1); glPopMatrix();
    }
    if (useLightBlueTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // GUARD WINGS: texLightBlueSword
    // =====================================================
    if (useLightBlueTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texLightBlueSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor4f(0.50f, 0.78f, 1.00f, 0.85f);
    }
    // Left wing
    glPushMatrix(); glRotatef(180, 1, 0, 0); glTranslatef(0.05f, -0.3f, 0);
    glPushMatrix(); glTranslatef(-0.08f, 0.05f, 0); glRotatef(50, 0, 0, 1);
    drawBladePrism(0.06f, 0.022f, 0.008f, 0.012f, 0.22f); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.20f, 0.18f, 0); glRotatef(30, 0, 0, 1);
    drawBladePrism(0.04f, 0.018f, 0.003f, 0.008f, 0.18f); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.30f, 0.30f, 0); gluSphere(quad, 0.025f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.12f, 0.09f, 0); glRotatef(70, 0, 0, 1);
    drawBladePrism(0.035f, 0.015f, 0.002f, 0.008f, 0.14f); glPopMatrix();
    glPopMatrix();
    // Right wing
    glPushMatrix(); glRotatef(180, 1, 0, 0); glTranslatef(-0.05f, -0.3f, 0);
    glPushMatrix(); glTranslatef(0.08f, 0.05f, 0); glRotatef(-50, 0, 0, 1);
    drawBladePrism(0.06f, 0.022f, 0.008f, 0.012f, 0.22f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.20f, 0.18f, 0); glRotatef(-30, 0, 0, 1);
    drawBladePrism(0.04f, 0.018f, 0.003f, 0.008f, 0.18f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.30f, 0.30f, 0); gluSphere(quad, 0.028f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(0.14f, 0.10f, 0); glRotatef(-70, 0, 0, 1);
    drawBladePrism(0.035f, 0.015f, 0.002f, 0.008f, 0.14f); glPopMatrix();
    glPopMatrix();
    if (useLightBlueTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // CENTER CONNECTOR: texLightBlueSword
    // =====================================================
    if (useLightBlueTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texLightBlueSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.72f, 0.86f, 1.00f);
    }
    glPushMatrix(); glTranslatef(0, -0.02f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.050f, 10, 1);
    gluDisk(quad, 0, 0.06f, 10, 1);
    glTranslatef(0, 0, 0.030f); gluDisk(quad, 0, 0.06f, 10, 1);
    glPopMatrix();
    if (useLightBlueTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // HANDLE: texBlueHandle (blue grip)
    // =====================================================
    if (useHandleTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBlueHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.16f, 0.30f, 0.68f);
    }
    glPushMatrix(); glTranslatef(0, -0.28f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.02f, 0.035f, 0.32f, 5, 4);
    gluDisk(quad, 0, 0.02f, 10, 1);
    glTranslatef(0, 0, 0.32f); gluDisk(quad, 0, 0.035f, 10, 1);
    glPopMatrix();
    glPushMatrix(); glTranslatef(0, -0.38f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.035f, 0.02f, 0.32f, 5, 4);
    gluDisk(quad, 0, 0.035f, 10, 1);
    glTranslatef(0, 0, 0.32f); gluDisk(quad, 0, 0.02f, 10, 1);
    glPopMatrix();
    if (useHandleTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // POMMEL SPHERE (was white/glColor3f(1,1,1)): texSilverSword
    // =====================================================
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    glPushMatrix(); glTranslatef(0, -0.38f, 0); glScalef(1, 0.55f, 1);
    gluSphere(quad, 0.038f, 10, 8); glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);


    // =====================================================
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSilverSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.30f, 0.55f, 0.90f);
    }
    for (int b = 0; b < 3; b++) {
        glPushMatrix(); glTranslatef(0, -0.08f - b * 0.1f, 0); glRotatef(-90, 1, 0, 0);
        gluCylinder(quad, 0.044f, 0.044f, 0.013f, 10, 1);
        gluDisk(quad, 0, 0.044f, 10, 1);
        glTranslatef(0, 0, 0.013f); gluDisk(quad, 0, 0.044f, 10, 1);
        glPopMatrix();
    }
    if (useSeaTex) glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

// ============================================================
//  WIND SWORD 
// ============================================================
void drawWindSword(float bobAngle, float side)
{
    glPushMatrix();
    applySwordTransform(bobAngle, side);

    // BLADE: whiteSword texture
    bool useBladeTex = (texMode == 0 && texWhiteSword != 0);
    if (useBladeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.92f, 0.94f, 0.98f);
    }
    glPushMatrix(); glTranslatef(0, 0.05f, 0);
    drawBladePrism(0.022f, 0.016f, 0.001f, 0.001f, 1.55f); glPopMatrix();
    if (useBladeTex) glDisable(GL_TEXTURE_2D);


    // =====================================================
    // OVAL GLOW AROUND BLADE
    // A stretched ellipsoid sitting along the blade length
    // =====================================================
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);             // Prevents layers from clipping each other

    int numLayers = 100;
    float baseY = -0.1f;
    float baseScaleX = 0.05f;
    float baseScaleY = 0.3f;

    for (int i = 0; i < numLayers; i++)
    {
        float t = (float)i / (numLayers - 1);

        // Phase offset for layers
        float layerPhase = t * 2.5f;

        // 1. Moderate pulse   Increased from 0.6f to 1.1f
        float breathe = sinf(idleTimer * 1.1f + layerPhase) * 0.11f;

        // 2. Faster flicker   Increased from 2.2f/3.5f to 4.2f/6.0f
        // This gives back that "fire" energy without being too jittery
        float flicker = sinf(idleTimer * 4.2f + layerPhase * 1.8f) * 0.05f
            + sinf(idleTimer * 6.0f + layerPhase * 0.7f) * 0.025f;

        // 3. Upward drift   Increased from 0.8f to 1.4f
        float drift = sinf(idleTimer * 1.4f + layerPhase * 1.2f) * 0.035f * t;

        // 4. Side sway   Increased from 0.4f to 0.9f
        float sway = sinf(idleTimer * 0.9f + layerPhase * 0.5f) * 0.010f * t;

        // Apply animation to scale
        float sX = (baseScaleX + t * 0.15f) * (1.0f + breathe * 0.4f + flicker * 0.2f);
        float sY = (baseScaleY + t * 0.3f) * 2.0f * (1.0f + breathe * 0.9f + flicker * 0.4f);
        float sZ = 0.05f;

        // Alpha intensity
        float alpha = 0.10f * (1.0f - t) * (0.80f + breathe * 0.4f + flicker * 0.6f);
        if (alpha < 0.0f) alpha = 0.0f;


        glPushMatrix();
        glTranslatef(sway, baseY + 0.65f + drift, 0.0f);
        // Apply the scales to the sphere to make it an oval
        glScalef(sX, sY, sZ);

        glColor4f(0.80f, 0.80f, 0.80f, alpha / 12);

        // Back to the oval glow
        gluSphere(quad, 1.0f, 16, 16);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);




    // Blade highlight
    glColor3f(1, 1, 1);
    glPushMatrix(); glTranslatef(0, 0.05f, 0);
    drawBladePrism(0.004f, 0.018f, 0.001f, 0.018f, 1.55f); glPopMatrix();

    // =====================================================
    // GUARD ring   silverSword texture on the ring tubes
    // =====================================================
    bool useSilverTex = (texMode == 0 && texWhiteHandle != 0);

    float ringR = 0.072f, tubeR = 0.010f, ringR2 = 0.055f, tubeR2 = 0.006f;
    int ringSegs = 20;

    // Outer ring   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.82f, 0.84f, 0.90f);
    }
    for (int i = 0; i < ringSegs; i++) {
        float a0 = (float)i / ringSegs * 2 * PI, a1 = (float)(i + 1) / ringSegs * 2 * PI;
        float x0 = cosf(a0) * ringR, y0 = sinf(a0) * ringR;
        float x1 = cosf(a1) * ringR, y1 = sinf(a1) * ringR;
        float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
        float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        float angDeg = atan2f(y1 - y0, x1 - x0) * 180 / PI;
        glPushMatrix(); glTranslatef(mx, my, 0); glRotatef(angDeg, 0, 0, 1); glRotatef(90, 0, 1, 0);
        gluCylinder(quad, tubeR, tubeR, len, 7, 1); glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Inner ring   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.90f, 0.92f, 0.97f);
    }
    for (int i = 0; i < ringSegs; i++) {
        float a0 = (float)i / ringSegs * 2 * PI, a1 = (float)(i + 1) / ringSegs * 2 * PI;
        float x0 = cosf(a0) * ringR2, y0 = sinf(a0) * ringR2;
        float x1 = cosf(a1) * ringR2, y1 = sinf(a1) * ringR2;
        float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
        float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        float angDeg = atan2f(y1 - y0, x1 - x0) * 180 / PI;
        glPushMatrix(); glTranslatef(mx, my, 0); glRotatef(angDeg, 0, 0, 1); glRotatef(90, 0, 1, 0);
        gluCylinder(quad, tubeR2, tubeR2, len, 6, 1); glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Wings   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.80f, 0.82f, 0.88f);
    }
    int wingSegs = 7;
    for (int s = 0; s < wingSegs; s++) {
        float t = s / (float)(wingSegs - 1);
        float wx = -ringR * 0.6f - t * 0.066f, wy = ringR * 0.8f + t * 0.077f, sz = 0.009f * (1 - t * 0.5f);
        float a0 = PI * 0.55f + (t - 0.05f) * PI * 0.38f, a1 = PI * 0.55f + (t + 0.05f) * PI * 0.38f;
        float angD = atan2f(sinf(a1) - sinf(a0), cosf(a1) - cosf(a0)) * 180 / PI;
        glPushMatrix(); glTranslatef(wx, wy, 0); glRotatef(angD, 0, 0, 1); drawBox(0.023f, sz, sz); glPopMatrix();
    }
    for (int s = 0; s < wingSegs; s++) {
        float t = s / (float)(wingSegs - 1);
        float wx = ringR * 0.6f + t * 0.066f, wy = ringR * 0.8f + t * 0.077f, sz = 0.009f * (1 - t * 0.5f);
        float angD = -(atan2f(wy - (ringR * 0.8f), wx - (ringR * 0.6f)) * 180 / PI) + 10;
        glPushMatrix(); glTranslatef(wx, wy, 0); glRotatef(-angD + 5 * t, 0, 0, 1); drawBox(0.023f, sz, sz); glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Wing tips   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.92f, 0.94f, 1.0f);
    }
    glPushMatrix(); glTranslatef(-0.121f, 0.132f, 0); gluSphere(quad, 0.009f, 7, 7); glPopMatrix();
    glPushMatrix(); glTranslatef(0.121f, 0.132f, 0); gluSphere(quad, 0.009f, 7, 7); glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Lower wings   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.78f, 0.80f, 0.86f);
    }
    int dSegs = 6;
    for (int s = 0; s < dSegs; s++) {
        float t = s / (float)(dSegs - 1);
        float wx = -0.044f - t * 0.077f, wy = -ringR * 0.75f - t * 0.066f, sz = 0.008f * (1 - t * 0.45f);
        glPushMatrix(); glTranslatef(wx, wy, 0); glRotatef(-20 - t * 30, 0, 0, 1); drawBox(0.021f, sz, sz); glPopMatrix();
    }
    for (int s = 0; s < dSegs; s++) {
        float t = s / (float)(dSegs - 1);
        float wx = 0.044f + t * 0.077f, wy = -ringR * 0.75f - t * 0.066f, sz = 0.008f * (1 - t * 0.45f);
        glPushMatrix(); glTranslatef(wx, wy, 0); glRotatef(20 + t * 30, 0, 0, 1); drawBox(0.021f, sz, sz); glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Lower wing tips   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.92f, 0.94f, 1.0f);
    }
    glPushMatrix(); glTranslatef(-0.132f, -0.121f, 0); gluSphere(quad, 0.008f, 7, 7); glPopMatrix();
    glPushMatrix(); glTranslatef(0.132f, -0.121f, 0); gluSphere(quad, 0.008f, 7, 7); glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // GEM   blueSword texture on the blue oval gem
    // =====================================================
    bool useGemTex = (texMode == 0 && texBlueSword != 0);
    if (useGemTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBlueSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.55f, 0.72f, 0.95f);
    }
    glPushMatrix(); glScalef(0.9f, 1.5f, 0.45f);
    gluSphere(quad, 0.032f, 10, 10); glPopMatrix();
    if (useGemTex) glDisable(GL_TEXTURE_2D);

    // Gem highlight (no texture)
    glColor3f(0.82f, 0.92f, 1.0f);
    glPushMatrix(); glTranslatef(0, 0.008f, 0.016f); glScalef(0.5f, 0.7f, 0.3f);
    gluSphere(quad, 0.019f, 8, 8); glPopMatrix();

    // Gold accent ring around gem (no texture)
    glColor3f(0.80f, 0.68f, 0.28f);
    glPushMatrix(); glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0.037f, 0.037f, 0.006f, 14, 1);
    gluDisk(quad, 0.032f, 0.037f, 14, 1);
    glTranslatef(0, 0, 0.006f); gluDisk(quad, 0.032f, 0.037f, 14, 1);
    glPopMatrix();

    // =====================================================
    // HANDLE   whiteSwordHandle texture
    // =====================================================
    bool useHandleTex = (texMode == 0 && texWhiteHandle != 0);
    if (useHandleTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.78f, 0.80f, 0.86f);
    }
    glPushMatrix(); glTranslatef(0, -0.16f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.034f, 0.028f, 0.16f, 8, 3); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, 0.028f, 0.022f, 0.16f, 8, 3); glPopMatrix();
    if (useHandleTex) glDisable(GL_TEXTURE_2D);

    // Handle caps
    glColor3f(0.65f, 0.67f, 0.72f);
    glPushMatrix(); glTranslatef(0, -0.01f, 0); glRotatef(90, 1, 0, 0);
    gluDisk(quad, 0, 0.034f, 8, 1); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glRotatef(-90, 1, 0, 0);
    gluDisk(quad, 0, 0.022f, 8, 1); glPopMatrix();

    // Handle rings   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.90f, 0.92f, 0.97f);
    }
    float ringPos[] = { -0.08f, -0.16f, -0.24f };
    for (int b = 0; b < 3; b++) {
        glPushMatrix(); glTranslatef(0, ringPos[b], 0); glRotatef(-90, 1, 0, 0);
        gluCylinder(quad, 0.036f, 0.036f, 0.011f, 8, 1);
        gluDisk(quad, 0, 0.036f, 8, 1);
        glTranslatef(0, 0, 0.011f); gluDisk(quad, 0, 0.036f, 8, 1);
        glPopMatrix();
    }
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // POMMEL   silverSword texture
    if (useSilverTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texWhiteHandle);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.82f, 0.84f, 0.90f);
    }
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glScalef(1, 0.4f, 1);
    gluSphere(quad, 0.055f, 10, 8); glPopMatrix();
    if (useSilverTex) glDisable(GL_TEXTURE_2D);

    // Pommel needle tip   no texture
    glColor3f(0.86f, 0.88f, 0.94f);
    glPushMatrix(); glTranslatef(0, -0.32f, 0); glRotatef(90, 1, 0, 0);
    gluCylinder(quad, 0.014f, 0.001f, 0.12f, 8, 2); glPopMatrix();

    glPopMatrix();
}


//=======
//Sword effect
//========
void drawSwordChangeEffect()
{
    if (!colourChangeEffect) return;
    if (isDrawingShadow)     return;

    float r, g, b;
    getCurrentRGB(r, g, b);

    float pulse = sinf(colourChangeTimer * PI * 8.0f) * 0.5f + 0.5f;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    // Draw effect on BOTH sword positions (left and right)
    float swordSides[2] = { 1.0f, -1.0f };

    for (int s = 0; s < 2; s++)
    {
        float side = swordSides[s];

        // Match exact sword idle position from applySwordTransform()
        float bobY = sinf(bobAngle * PI / 180.0f) * 0.28f;
        float swordX = -side * 1.3f;
        float swordY = 3.0f + bobY / 2.0f;
        float swordZ = -0.6f;

        // --- 1. SPINNING RING around the sword ---
        int   segments = 32;
        float ringRadius = 0.15f + colourChangeTimer * 0.4f;
        float ringAlpha = colourChangeFlash * 0.8f;

        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= segments; i++)
        {
            float angle = (float)i / segments * 2.0f * PI
                + colourChangeTimer * 6.0f; // spinning

            float cx = cosf(angle);
            float cy = sinf(angle);

            glColor4f(r + 0.3f, g + 0.3f, b + 0.3f, 0.0f);
            glVertex3f(swordX + cx * (ringRadius + 0.08f),
                swordY + cy * (ringRadius + 0.08f),
                swordZ);

            glColor4f(r, g, b, ringAlpha);
            glVertex3f(swordX + cx * ringRadius,
                swordY + cy * ringRadius,
                swordZ);
        }
        glEnd();

        // --- 2. BURST PARTICLES shooting out from sword ---
        int numParticles = 24;
        glBegin(GL_QUADS);
        for (int i = 0; i < numParticles; i++)
        {
            float angle = (float)i / numParticles * 2.0f * PI;
            float pRadius = colourChangeTimer * 1.8f;
            float pX = swordX + cosf(angle) * pRadius;
            float pY = swordY + sinf(angle) * pRadius;
            float pSize = 0.05f * colourChangeFlash;
            float pAlpha = colourChangeFlash * (0.6f + pulse * 0.4f);
            if (pAlpha < 0.0f) pAlpha = 0.0f;

            glColor4f(r + 0.3f, g + 0.3f, b + 0.3f, pAlpha);
            glVertex3f(pX, pY + pSize, swordZ);
            glVertex3f(pX + pSize, pY, swordZ);
            glVertex3f(pX, pY - pSize, swordZ);
            glVertex3f(pX - pSize, pY, swordZ);
        }
        glEnd();

        // --- 3. VERTICAL FLASH along blade length ---
        glBegin(GL_TRIANGLE_STRIP);
        int bladeSegs = 16;
        for (int i = 0; i <= bladeSegs; i++)
        {
            float t = (float)i / bladeSegs;
            float alpha = colourChangeFlash * (1.0f - t) * pulse;
            float width = 0.12f * (1.0f - t) * colourChangeFlash;

            glColor4f(r + 0.4f, g + 0.4f, b + 0.4f, alpha);
            glVertex3f(swordX - width, swordY - t * 1.6f, swordZ);

            glColor4f(r, g, b, alpha * 0.3f);
            glVertex3f(swordX + width, swordY - t * 1.6f, swordZ);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void drawSwords(float bobAngle)
{
    drawSwordChangeEffect();
    switch (robeColour)
    {
    case 1:
        drawFireSword(bobAngle, 1.0f);   // right of screen = character's left
        drawFireSword(bobAngle, -1.0f);   // left  of screen = character's right
        break;
    case 2:
        drawNatureSword(bobAngle, 1.0f);
        drawNatureSword(bobAngle, -1.0f);
        break;
    case 3:
        drawWaterSword(bobAngle, 1.0f);
        drawWaterSword(bobAngle, -1.0f);
        break;
    default:
        drawWindSword(bobAngle, 1.0f);
        drawWindSword(bobAngle, -1.0f);
        break;
    }
}
void drawSummonSwords()
{
    // 1. Blend Factor
    float t = sum_timer / 2.0f;
    if (t > 1.0f) t = 1.0f;

    // 2. POSITION BLENDING (Relative to character 0,0,0)
    // Removed charX, charY, charZ from here!

    // Start Center (Body - relative to character root)
    float bodyX = 0.0f;
    float bodyY = 1.2f;
    float bodyZ = 0.0f;

    // End Center (Hand - relative to character root)
    float armRaiseFactor = summonArmAngle / 90.0f;
    float handX = 0.36f + 0.2f;
    float handY = (2.40f + (0.74f * armRaiseFactor)) - 0.8f;
    float handZ = 1.0f;

    // Current center
    float curX = bodyX + (handX - bodyX) * t;
    float curY = bodyY + (handY - bodyY) * t;
    float curZ = bodyZ + (handZ - bodyZ) * t;

    for (int i = 0; i < 4; i++)
    {
        // If the sword isn't active yet, don't draw anything
        if (!sum_active[i]) continue;

        float angleRad = sum_angle[i] * PI / 180.0f;
        float orbitR = sum_radius[i];

        if (orbitR <= 0.01f) continue;

        glPushMatrix();
        glTranslatef(curX, curY, curZ);

        float sx, sy, sz;
        if (t < 0.9f) {
            sx = sinf(angleRad) * orbitR;
            sy = 0.0f;
            sz = cosf(angleRad) * orbitR;
        }
        else {
            sx = cosf(angleRad) * orbitR;
            sy = sinf(angleRad) * orbitR;
            sz = 0.0f;
        }

        glTranslatef(sx, sy, sz);

        // If the sword is at 0,0,0 relative to the center, 
        // skip drawing it to prevent the "between legs" sword.
        if (sx == 0.0f && sy == 0.0f && sz == 0.0f && orbitR == 0.0f) {
            glPopMatrix();
            continue;
        }

        glRotatef(sum_selfAngle[i], 0.0f, 1.0f, 0.0f);
        glScalef(0.5f, 0.5f, 0.5f);

        if (i == 0)      drawWindSword(0, 1);
        else if (i == 1) drawFireSword(0, 1);
        else if (i == 2) drawNatureSword(0, 1);
        else if (i == 3) drawWaterSword(0, 1);

        glPopMatrix();
    }
}
// ============================================================
//  Draw halo ring (series of rectangular segments)
// ============================================================
void drawHalo()
{
    if (isDrawingShadow) return;

    int segments = 48;      // smoothness of circle

    // Sizes of the glow layers
    float coreR = 0.70f;        // Center of the ring
    float baseCoreWidth = 0.03f;    // Thickness of the solid bright line
    float baseGlowWidth = 0.16f;    // How far the soft light bleeds outwards

    // Manually fetch the current element colors so can use them with Alpha (opacity)
    float r, g, b;
    getCurrentRGB(r, g, b);

    // --- 1. CALCULATE ATTACK ENERGY ---
    float attackEnergy = 0.0f;
    if (attackOn) {
        // Normal single stab energy
        attackEnergy = attackWindUp + (attackStab * 1.5f);
    }
    else if (ultimateAttackOn) {
        // HALO RECOIL
        // A sword fires exactly every 0.15 timer units. 
        // use fmodf to create a sharp 1.0 -> 0.0 pulse that perfectly matches the firing rate!
        float firePulse = 1.0f - (fmodf(ultimateTimer, 0.15f) / 0.15f);
        // Keeps the halo massive (1.2f) and adds a violent, rapid throbbing effect (sinf)
        attackEnergy = 1.2f + (sinf(ultimateTimer * 15.0f) * 0.3f);
    }

    // Dynamically expand the halo during the attack
    float coreWidth = baseCoreWidth + (attackEnergy * 0.02f);
    float glowWidth = baseGlowWidth + (attackEnergy * 0.35f); // Massive flare outward
    float glowAlpha = 0.6f + (attackEnergy * 0.4f);           // Gets more opaque
    float coreBright = 0.2f + (attackEnergy * 0.6f);          // Core flashes pure white

    // Save current states and set up "Glow Mode"
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);     // since Halos emit light, turn off lighting so that it doesnt get darkened by shadows
    glEnable(GL_BLEND);         // Turn on transparency
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);      // Prevent the invisible parts of the glow from cutting out the swords/background

    // Draw as a flat ring (annulus) in the XZ plane
    // using GL_QUADS between inner and outer radius
    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        // Calculate angles
        float a1 = (float)i / segments * 2.0f * PI;
        float a2 = (float)(i + 1) / segments * 2.0f * PI;

        // Pre-calculate trigonometric values
        float cos1 = cosf(a1), sin1 = sinf(a1);
        float cos2 = cosf(a2), sin2 = sinf(a2);

        // Pre-calculate radius limits
        float rInnerGlow = coreR - glowWidth;
        float rInnerCore = coreR - coreWidth;
        float rOuterCore = coreR + coreWidth;
        float rOuterGlow = coreR + glowWidth;

        // --- LAYER 1: INNER GLOW ---
        // Fades from completely transparent (0.0) outwards to semi-transparent (0.6)
        glColor4f(r, g, b, 0.0f);
        glVertex3f(cos1 * rInnerGlow, 0.0f, sin1 * rInnerGlow);
        glVertex3f(cos2 * rInnerGlow, 0.0f, sin2 * rInnerGlow);
        glColor4f(r, g, b, 0.6f);
        glVertex3f(cos2 * rInnerCore, 0.0f, sin2 * rInnerCore);
        glVertex3f(cos1 * rInnerCore, 0.0f, sin1 * rInnerCore);

        // --- LAYER 2: SOLID CORE ---
        // An ultra-bright solid band at the center of the halo
        glColor4f(r + 0.2f, g + 0.2f, b + 0.2f, 1.0f);
        glVertex3f(cos1 * rInnerCore, 0.0f, sin1 * rInnerCore);
        glVertex3f(cos2 * rInnerCore, 0.0f, sin2 * rInnerCore);
        glVertex3f(cos2 * rOuterCore, 0.0f, sin2 * rOuterCore);
        glVertex3f(cos1 * rOuterCore, 0.0f, sin1 * rOuterCore);

        // --- LAYER 3: OUTER GLOW ---
        // Fades from semi-transparent (0.6) outwards to completely transparent (0.0)
        glColor4f(r, g, b, 0.6f);
        glVertex3f(cos1 * rOuterCore, 0.0f, sin1 * rOuterCore);
        glVertex3f(cos2 * rOuterCore, 0.0f, sin2 * rOuterCore);
        glColor4f(r, g, b, 0.0f);
        glVertex3f(cos2 * rOuterGlow, 0.0f, sin2 * rOuterGlow);
        glVertex3f(cos1 * rOuterGlow, 0.0f, sin1 * rOuterGlow);
    }
    glEnd();

    // --- 3. ELEMENTAL PARTICLES DURING ATTACK ---
    if (attackEnergy > 0.01f)
    {
        int numParticles = 40;
        glBegin(GL_QUADS);
        for (int i = 0; i < numParticles; i++)
        {
            // fmodf creates a continuous looping 0.0 to 1.0 value for each particle
            float streamTime = fmodf((idleTimer * 2.0f) + (i * 0.137f), 1.0f);

            // Swirling angle around the halo
            float angle = (i * 15.0f + streamTime * 45.0f) * PI / 180.0f;

            // Explode outwards from the core!
            float pRadius = coreR + (streamTime * 1.5f * attackEnergy);

            // Jitter for magic chaotic flutter
            float pY = sinf(idleTimer * 15.0f + i) * 0.15f * attackEnergy;

            float pX = cosf(angle) * pRadius;
            float pZ = sinf(angle) * pRadius;

            // Size grows and opacity fades as they drift away
            float pSize = 0.015f + (streamTime * 0.03f);
            float pAlpha = (1.0f - streamTime) * attackEnergy;

            glColor4f(r + 0.2f, g + 0.2f, b + 0.2f, pAlpha);

            // Draw floating glowing diamonds
            glVertex3f(pX, pY + pSize, pZ);
            glVertex3f(pX + pSize, pY, pZ);
            glVertex3f(pX, pY - pSize, pZ);
            glVertex3f(pX - pSize, pY, pZ);
        }
        glEnd();
    }

    // 3. Restore all normal rendering states (Lighting, Depth, Blending)
    glPopAttrib();
}

// ============================================================
//  PROCEDURAL HEAD MESH
// ============================================================
void drawBaseHead() {
    const int stacks = 30;
    const int slices = 30;
    const float radius = 0.20f;

    bool useTex = (texMode == 0 && texSkin != 0);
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
                    crownBlend = vy / (radius * 1.2f); // 0?1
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
    bool useTex = (texMode == 0 && texSkin != 0);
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

void drawNose()
{
    // ---- BRIDGE: slim ridge from brow down to tip ----
    bool useTex = (texMode == 0 && texSkin != 0);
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

void drawCrystalHorns() {
    // Icy Blue Crystal Color
    glColor3f(0.65f, 0.85f, 1.0f);

    for (int side = -1; side <= 1; side += 2) {
        if (side == 0) continue;

        glPushMatrix();

        glScalef(1.7f, 1.7f, 1.7f);

        // 1. POSITIONING: On the forehead, aligned with the eyebrows
        glTranslatef(side * 0.07f, 0.10f, 0.00f);


        // 2. THE UPWARD GROWTH: Tilt them to point towards the sky
        glRotatef(side * -20.0f, 0.0f, 0.0f, 1.0f); // Tilt outward slightly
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
    if (isDrawingShadow) return;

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
    if (isDrawingShadow) return;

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
    if (isDrawingShadow) return;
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
    if (isDrawingShadow) return;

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

// ============================================================
//  HAIR DATA STRUCTURE (Teammate's Revamp)
// ============================================================
struct HairStrand {
    float yaw;    // Position around the head (-90 is left, 0 is center, 90 is right)
    float pitch;  // Lift off the neck (Higher = more outward flare)
    float sweep;  // Sideways tilt (Pushes the tips inward toward the spine)
    float length; // How far the leaf drops
};

// Hand-pick the exact angles for the back layer
HairStrand lowerHairLayer[] = {
    // Yaw,   Pitch,  Sweep,  Length
    {  0.0f,  9.4f,  0.0f,  0.55f }, // Dead Center
    {  15.0f, 9.2f,  -4.0f,  0.53f }, // Right Inner
    { -15.0f, 9.2f,   4.0f,  0.53f }, // Left Inner
    {  25.0f, 9.1f,  -8.0f,  0.52f },
    { -25.0f, 9.1f,   8.0f,  0.52f },
    {  35.0f,  6.0f, -15.0f,  0.53f },
    { -35.0f,  6.0f,  15.0f,  0.53f },
    {  45.0f,  6.5f, -15.0f,  0.54f },
    { -45.0f,  6.5f,  15.0f,  0.54f },
    {  50.0f, 0.05f, -15.0f,  0.50f }, // Right Outer 
    { -50.0f, 0.05f,  15.0f,  0.50f }, // Left Outer  
    {  75.0f,  8.1f, -15.0f,  0.38f },
    { -75.0f,  8.1f,  15.0f,  0.38f },
    {  75.0f,  2.0f, -15.0f,  0.65f },
    { -75.0f,  2.0f,  15.0f,  0.65f }
};

// ============================================================
//  COMBINED HAIR GENERATION
// ============================================================
void drawHairStrands() {
    setHairMaterial(); //

    // =========================================================
    // PROCEDURAL CROWN & FRONT BANGS
    // =========================================================
    int numChunks = 36;         
    float startAngle = 0.0f;
    float endAngle = 360.0f;

    for (int i = 0; i <= numChunks; i++) {
        float percent = (float)i / numChunks;
        float currentAngle = startAngle + (percent * (endAngle - startAngle));

        glPushMatrix();
        glTranslatef(0.0f, 0.3f, 0.0f); // Crown Anchor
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
            // MODIFIED: Shortened your original back hair from 0.55 to 0.25 
            // so it acts as a short top layer blending into your teammate's new ponytail
            length = 0.25f;
            tiltHair = 30.0f;
        }

        glRotatef(tiltHair, 1.0f, 0.0f, 0.0f);

        float shade = (i % 2 == 0) ? 0.90f : 0.84f;
        glColor3f(shade, shade * 1.02f, shade * 1.05f); //

        drawHairLeaf(length, 0.07f, 0.15f, 0.03f); //
        glPopMatrix();
    }

    // =========================================================
    // LAYER 2: LOWER BACK PONYTAIL
    // =========================================================
    float anchorY = 0.25f;
    float anchorZ = -0.12f;
    int numStrands = sizeof(lowerHairLayer) / sizeof(lowerHairLayer[0]);

    for (int i = 0; i < numStrands; i++) {
        glPushMatrix();

        // 1. Move to the back of the head
        glTranslatef(0.0f, anchorY, anchorZ);

        // 2. Apply the specific rotation for THIS strand from the array
        glRotatef(lowerHairLayer[i].yaw, 0.0f, 1.0f, 0.0f);
        glRotatef(lowerHairLayer[i].pitch, 1.0f, 0.0f, 0.0f);
        glRotatef(lowerHairLayer[i].sweep, 0.0f, 0.0f, 1.0f);

        // 3. Draw it with alternating lighting shades
        float shade = (i % 2 == 0) ? 0.90f : 0.84f;
        glColor3f(shade, shade * 1.02f, shade * 1.05f);

        drawHairLeaf(lowerHairLayer[i].length, 0.06f, 0.12f, 0.03f);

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

// ============================================================
// Custom Geometry: Simple Block Hand
// ============================================================
void drawHand(float mirror, float castBlend)
{
    glColor3f(0.96f, 0.90f, 0.85f);
    bool useSkinTex = (texMode == 0 && texSkin != 0);
    if (useSkinTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
    }

    glPushMatrix(); drawBox(0.16f, 0.16f, 0.06f); glPopMatrix(); // Palm

    // 2. Four Fingers
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        float startX = -mirror * 0.06f;
        float spacing = mirror * 0.04f;
        float fingerLen = (i == 1 || i == 2) ? 0.12f : 0.10f;

        glTranslatef(startX + (i * spacing), 0.08f, 0.0f);

        // --- NEW: SMOOTH SWORD FINGERS BLEND ---
        float curlAngle = 15.0f; // Default relaxed angle
        if (castBlend > 0.0f) {
            if (i == 0 || i == 1) {
                // Index and Middle straighten out
                curlAngle = 15.0f + (-5.0f - 15.0f) * castBlend;
            }
            else {
                // Ring and Pinky curl inward tightly
                curlAngle = 15.0f + (85.0f - 15.0f) * castBlend;
            }
        }

        glRotatef(curlAngle, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, fingerLen * 0.5f, 0.0f);
        drawBox(0.030f, fingerLen, 0.030f);
        glPopMatrix();
    }

    // 3. Thumb
    glPushMatrix();
    glTranslatef(-mirror * 0.10f, 0.0f, 0.02f);
    glRotatef(mirror * 45.0f, 0.0f, 0.0f, 1.0f);

    // Smoothly fold the thumb over the curled fingers
    if (castBlend > 0.0f) {
        glRotatef(60.0f * castBlend, 1.0f, 0.0f, 0.0f);
    }

    drawBox(0.030f, 0.10f, 0.030f);
    glPopMatrix();

    if (useSkinTex) glDisable(GL_TEXTURE_2D);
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
    int stacks = 16;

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
// Custom Geometry: Dark Metal Gauntlet & Hand Plate
// ============================================================
void drawGauntlet(float rTop, float rBot, float h, float mirror)
{
    //Base Forearm Sleeve (NavyGrey)
    glColor3f(0.45f, 0.52f, 0.65f);

    bool useGauntletTex = (texMode == 0 && texGauntlet != 0);

    glPushMatrix();
    if (useGauntletTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGauntlet);
    }

    gluCylinder(quad, rTop, rBot, h, 12, 4);

    // Gold Elbow and Wrist
    glColor3f(0.82f, 0.78f, 0.55f); // Champagne Gold

    // Top Ring
    gluCylinder(quad, rTop + 0.003f, rTop + 0.003f, 0.02f, 12, 1);

    // Bottom Ring
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, h - 0.02f);
    gluCylinder(quad, rBot + 0.003f, rBot + 0.003f, 0.02f, 12, 1);
    glPopMatrix();

    // Triangular Hand Plate
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, h); // Move to the wrist joint

    glRotatef(mirror * -90.0f, 0.0f, 0.0f, 1.0f);

    // Polygon Stacking: Draw Gold Outline first, then Dark Metal outer layer
    float plateTrims[2] = { 0.012f, 0.0f };

    for (int i = 0; i < 2; i++) {
        if (i == 0) glColor3f(0.82f, 0.78f, 0.55f);      // Gold Outline
        else glColor3f(0.12f, 0.15f, 0.20f);             // Dark Metal outer layer

        float exp = plateTrims[i]; //expansion for layers drawing

        glPushMatrix();

        if (i == 1) {
            glTranslatef(0.0f, 0.015f, 0.005f);
        }

        glBegin(GL_TRIANGLES);
        // The Tip (Points down over the knuckles)
        glNormal3f(0.0f, 1.0f, 0.2f);
        glVertex3f(0.0f, rBot + exp, 0.12f + exp);

        // Left Base (Wraps around the wrist ring)
        glNormal3f(-0.8f, 0.6f, 0.0f);
        glVertex3f(-rBot - exp, (rBot * 0.3f) + exp, -0.05f);

        // Right Base (Wraps around the wrist ring)
        glNormal3f(0.8f, 0.6f, 0.0f);
        glVertex3f(rBot + exp, (rBot * 0.3f) + exp, -0.05f);
        glEnd();

        glPopMatrix();
    }
    glPopMatrix();

    // 4. Gold Stripe running up the outside of the arm
    glColor3f(0.82f, 0.78f, 0.55f);
    glPushMatrix();
    glRotatef(mirror * -45.0f, 0.0f, 0.0f, 1.0f); // Align with the plate

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    float stripW = 0.008f;
    glVertex3f(-stripW, rTop + 0.004f, 0.0f);
    glVertex3f(stripW, rTop + 0.004f, 0.0f);
    glVertex3f(stripW, rBot + 0.004f, h);
    glVertex3f(-stripW, rBot + 0.004f, h);
    glEnd();

    glPopMatrix();
    if (useGauntletTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

// ============================================================
// Custom Geometry: Simple Block Hand
// ============================================================
void drawCharacterHead() {
    glPushMatrix();

    // 1. Skin & Base Skull
    setSkinMaterial();
    drawBaseHead();

    // 2. Features (Disable textures for sharp colors)
    if (texSkin != 0) glDisable(GL_TEXTURE_2D);

    drawEyebrows();
    drawPolygonalEyes();
    drawMouth();

    drawCrystalHorns();

    if (texSkin != 0) glEnable(GL_TEXTURE_2D);

    // 3. Ears & Nose
    drawEar(1.0f);
    drawEar(-1.0f);

    glPushMatrix();
    glScalef(1.4f, 1.4f, 1.4f);
    glTranslatef(0.0f, -0.04f, -0.04f);
    drawNose();
    glPopMatrix();

    glPopMatrix();
}

// ============================================================
//  Draw a single arm (With Flowing Sleeves above function)
// ============================================================

void drawArm(float shoulderAngle, float mirror, bool castBlend, float spreadAngle = 0.0f)
{
    glPushMatrix();
    glTranslatef(mirror * 0.36f, 2.40f, 0.0f); // Shoulder socket position

    //X-axis shoulder animation rotation
    glRotatef(shoulderAngle, 1.0f, 0.0f, 0.0f);

    //Z-axis Flare the arm outward away from the body
    glRotatef(mirror * (12.0f + spreadAngle), 0.0f, 0.0f, 1.0f);

    // 1. Upper arm bone (Hidden inside sleeves)
    glColor3f(0.70f, 0.72f, 0.76f);
    glPushMatrix();
    glScalef(0.7f, 1.0f, 1.05f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.08f, 0.07f, 0.30f, 10, 4);
    glPopMatrix();

    // 2. Flowing Sleeves (Outer Layer)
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

    // Pass 0: Gold - innermost (drawn first, smallest radius)
    glColor3f(0.85f, 0.75f, 0.45f);
    glPushMatrix();
    glTranslatef(0.0f, -0.04f, 0.0f);
    drawSleeve(0.10f - 0.016f, 0.09f - 0.016f, 0.26f - 0.016f, 0.35f, 1.10f);
    glPopMatrix();

    // Pass 1: Blue - middle
    glColor3f(0.52f, 0.68f, 0.85f);
    glPushMatrix();
    glTranslatef(0.0f, -0.02f, 0.0f);
    drawSleeve(0.10f - 0.008f, 0.09f - 0.008f, 0.26f - 0.008f, 0.35f, 1.10f);
    glPopMatrix();

    // Pass 2: Element colour - outermost (drawn last, largest, dominates)
    applyElementColour();
    drawSleeve(0.10f, 0.09f, 0.26f, 0.35f, 1.10f);

    glPopMatrix();

    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // 3. Elbow joint sphere
    glPushMatrix();
    glScalef(0.7f, 1.0f, 1.05f);
    glTranslatef(0.0f, -0.30f, 0.0f);
    glColor3f(0.70f, 0.72f, 0.76f);
    gluSphere(quad, 0.08f, 10, 8);
    glPopMatrix();

    // 4. Lower arm (Emerges cleanly from the front slit)
    glPushMatrix();
    glScalef(0.7f, 1.0f, 1.05f);
    glTranslatef(0.0f, -0.30f, 0.0f);

    // During Naruto sprint: straighten the elbow completely
    // Normal: -15 degrees (slight natural bend)
    // Sprint:  +20 degrees (arm fully extended backward)
    float elbowAngle = -15.0f;
    if (isSprinting && walkBlend > 0.0f)
        elbowAngle = 20.0f * walkBlend;  // smoothly straightens as sprint kicks in

    glRotatef(elbowAngle, 1.0f, 0.0f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    drawGauntlet(0.08f, 0.065f, 0.40f, mirror);
    glPopMatrix(); // End lower arm

    // 5. Hand / Wrist
    glPushMatrix();
    glTranslatef(0.0f, -0.74f, 0.13f);
    glRotatef(160.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(mirror * (-80.0f + palmAngle), 0.0f, 1.0f, 0.0f);

    // Summon: tilt right palm upward + Z-tilt hand when palm raises
    if (mirror > 0.0f && summonPhase >= 2) {
        glRotatef(-summonPalmAngle, 1.0f, 0.0f, 0.0f);
        // Rotate hand -45 degrees on Z as palm raises (0->-45 as palmAngle goes 0->90)
        float handTilt = (summonPalmAngle / 90.0f) * 45.0f;
        glRotatef(handTilt, 0.0f, 0.0f, 1.0f);
    }

    glScalef(0.8f, 0.8f, 0.8f);
    drawHand(mirror, castBlend);
    glPopMatrix();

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
    float startAngle = 40.0f;
    float endAngle = 320.0f;
    float angleStep = (endAngle - startAngle) / segments;

    float botR = 0.13f;
    float topR = 0.22f;
    float totalH = 0.25f;

    // Define the heights of horizontal stripes (trim thickness)
    float hBase = 0.19f;  // 0.0 to 0.19 is the main White fabric
    float hBlue = 0.23f;  // 0.19 to 0.23 is the inner Light Blue line
    // 0.23 to 0.25 is the outer Gold edge

// Calculate radius at these specific heights to keep the slant straight
    float rBase = botR + (topR - botR) * (hBase / totalH);
    float rBlue = botR + (topR - botR) * (hBlue / totalH);

    // Calculate the V-axis (Vertical) texture coordinates for each band
    float v0 = 0.0f;
    float v1 = hBase / totalH;
    float v2 = hBlue / totalH;
    float v3 = 1.0f;

    float tileX = 2.0f; // Repeats the texture twice around the collar

    for (int i = 0; i < segments; i++)
    {
        float a1 = (startAngle + i * angleStep) * PI / 180.0f;
        float a2 = (startAngle + (i + 1) * angleStep) * PI / 180.0f;

        float cos1 = cosf(a1); float sin1 = sinf(a1);
        float cos2 = cosf(a2); float sin2 = sinf(a2);

        // Calculate the U-axis (Horizontal) texture coordinates
        float u1 = ((float)i / segments) * tileX;
        float u2 = ((float)(i + 1) / segments) * tileX;

        glBegin(GL_QUADS);

        // --- BAND 1: Main White/Silver Fabric (Bottom to hBase) ---
        applyElementColour();
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v1); glVertex3f(sin1 * rBase, hBase, cos1 * rBase);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v1); glVertex3f(sin2 * rBase, hBase, cos2 * rBase);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v0); glVertex3f(sin2 * botR, 0.0f, cos2 * botR);
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v0); glVertex3f(sin1 * botR, 0.0f, cos1 * botR);

        // --- BAND 2: Light Blue Inner Trim (hBase to hBlue) ---
        glColor3f(0.55f, 0.65f, 0.80f);
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v2); glVertex3f(sin1 * rBlue, hBlue, cos1 * rBlue);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v2); glVertex3f(sin2 * rBlue, hBlue, cos2 * rBlue);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v1); glVertex3f(sin2 * rBase, hBase, cos2 * rBase);
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v1); glVertex3f(sin1 * rBase, hBase, cos1 * rBase);

        // --- BAND 3: Gold Outer Edge (hBlue to totalH) ---
        glColor3f(0.85f, 0.75f, 0.45f);
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v3); glVertex3f(sin1 * topR, totalH, cos1 * topR);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v3); glVertex3f(sin2 * topR, totalH, cos2 * topR);
        glNormal3f(sin2, -0.2f, cos2); glTexCoord2f(u2, v2); glVertex3f(sin2 * rBlue, hBlue, cos2 * rBlue);
        glNormal3f(sin1, -0.2f, cos1); glTexCoord2f(u1, v2); glVertex3f(sin1 * rBlue, hBlue, cos1 * rBlue);

        glEnd();
    }
}

// ============================================================
//  Custom Geometry: Curved V-Neck Lapel
// ============================================================
void drawCurvedLapel(float w, float h, float zPush, float topTiltZ, float botTiltZ)
{
    int segments = 12; // Enough slices for a smooth drape

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float t1 = (float)i / segments;
        float t2 = (float)(i + 1) / segments;

        // Y maps from -h (bottom) to h (top)
        float y1 = -h + (t1 * 2.0f * h);
        float y2 = -h + (t2 * 2.0f * h);

        // Z Apply Sine Wave Bulge + Top Tilt (t) + Bottom Tilt (1.0 - t)
        float z1 = (sinf(t1 * PI) * zPush) + (t1 * topTiltZ) + ((1.0f - t1) * botTiltZ);
        float z2 = (sinf(t2 * PI) * zPush) + (t2 * topTiltZ) + ((1.0f - t2) * botTiltZ);

        // Calcualte for accurate normal due to curve
        float dy = 2.0f * h;
        float dz1 = zPush * PI * cosf(t1 * PI) + topTiltZ - botTiltZ;
        float dz2 = zPush * PI * cosf(t2 * PI) + topTiltZ - botTiltZ;

        // Bottom Left
        glNormal3f(0.0f, -dz1, dy); glTexCoord2f(0.0f, t1); glVertex3f(-w, y1, z1);
        // Bottom Right
        glNormal3f(0.0f, -dz1, dy); glTexCoord2f(1.0f, t1); glVertex3f(w, y1, z1);
        // Top Right
        glNormal3f(0.0f, -dz2, dy); glTexCoord2f(1.0f, t2); glVertex3f(w, y2, z2);
        // Top Left
        glNormal3f(0.0f, -dz2, dy); glTexCoord2f(0.0f, t2); glVertex3f(-w, y2, z2);
    }
    glEnd();
}

// ============================================================
//  Custom Geometry: Front Draped Torso Sash
// ============================================================
void drawFrontDrapedSash(float w, float h, float tuckX, float bulgeZ, float tuckZ, float sagY)
{
    int segments = 16;

    // Wind billowing effect (tied to global idle timer)
    float billow = 0.0f;
    if (idleOn) billow = sinf(idleTimer * 2.0f) * 0.02f;

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float t1 = (float)i / segments;
        float t2 = (float)(i + 1) / segments;

        // Y drops down from shoulder to waist, but 'sagY' forces it to dip lower in the middle!
        float y1 = (-h * t1) - (sinf(t1 * PI) * sagY);
        float y2 = (-h * t2) - (sinf(t2 * PI) * sagY);

        // X curves inwards towards the belt. (t^2 makes it tuck sharply at the very end)
        float x1 = tuckX * (t1 * t1);
        float x2 = tuckX * (t2 * t2);

        // Z bulges outward over the chest. We add the 'billow' animation here!
        float currentBulge = bulgeZ + billow;
        float z1 = (sinf(t1 * PI) * currentBulge) + (t1 * tuckZ);
        float z2 = (sinf(t2 * PI) * currentBulge) + (t2 * tuckZ);

        float dy = h;
        float dz1 = (cosf(t1 * PI) * PI * currentBulge) + tuckZ;
        float dz2 = (cosf(t2 * PI) * PI * currentBulge) + tuckZ;

        glNormal3f(0.0f, -dz1, dy); glVertex3f(-w + x1, y1, z1);
        glNormal3f(0.0f, -dz1, dy); glVertex3f(w + x1, y1, z1);
        glNormal3f(0.0f, -dz2, dy); glVertex3f(w + x2, y2, z2);
        glNormal3f(0.0f, -dz2, dy); glVertex3f(-w + x2, y2, z2);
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
    float goldOut = 0.02f; // How much the gold outline extends beyond the main fabric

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

    //Gold outline for LEFT FLAP
    glColor3f(0.85f, 0.75f, 0.45f);
    glVertex3f(-0.16f - goldOut, 0.05f, -zEdge + goldOut);
    glVertex3f(-0.30f - goldOut, -0.38f, -0.15f + goldOut);
    glVertex3f(-tipX - goldOut, 0.0f, 0.0f + goldOut);

    //Gold outline for RIGHT FLAP
    glVertex3f(tipX + goldOut, 0.0f, 0.0f + goldOut);
    glVertex3f(0.30f + goldOut, -0.38f, -0.15f + goldOut);
    glVertex3f(0.16f + goldOut, 0.05f, -zEdge + goldOut);
    applyElementColour();

    // Center Triangle
    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.11f, 0.0f, -zEdge);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.45f, -0.20f);
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.11f, 0.0f, -zEdge);

    // Center Triangle Gold Outline
    glColor3f(0.85f, 0.75f, 0.45f);
    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f, 0.0f, -zEdge + 0.01f);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f + 0.01f);
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f, 0.0f, -zEdge + 0.01f);
    applyElementColour();

    // Connecting Webs 
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f, 0.05f, -zEdge);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f);
    glTexCoord2f(0.15f, 0.6f); glVertex3f(-0.30f, -0.38f, -0.15f);

    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f, 0.05f, -zEdge);
    glTexCoord2f(0.85f, 0.6f); glVertex3f(0.30f, -0.38f, -0.15f);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f, -0.20f);

    // Connecting Webs Gold Outline
    glColor3f(0.85f, 0.75f, 0.45f);
    glTexCoord2f(0.35f, 1.0f); glVertex3f(-0.16f - goldOut, 0.05f, -zEdge + goldOut);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f - goldOut, -0.20f + goldOut);
    glTexCoord2f(0.15f, 0.6f); glVertex3f(-0.30f - 0.03f, -0.38f, -0.15f + goldOut);

    glTexCoord2f(0.65f, 1.0f); glVertex3f(0.16f + goldOut, 0.05f, -zEdge + goldOut);
    glTexCoord2f(0.85f, 0.6f); glVertex3f(0.30f + goldOut, -0.38f, -0.15f + goldOut);
    glTexCoord2f(0.50f, 0.5f); glVertex3f(0.0f, -0.50f - goldOut, -0.20f + goldOut);
    applyElementColour();

    glEnd();
    glPopMatrix();

    // --- 2. FRONT LAPELS ---
    for (int side = -1; side <= 1; side += 2)
    {
        //Main element lapel (outer layer)
        glPushMatrix();
        glTranslatef(side * 0.16f, 2.53f, 0.0f);

        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, -0.2f, 1.0f);

        float relTipX = 0.40f;

        if (side == -1) {
            // Left Chest Lapel
            glTexCoord2f(0.0f, 1.0f);  glVertex3f(-relTipX, 0.0f, 0.0f);

            glTexCoord2f(0.2f, 0.65f); glVertex3f(-0.12f, -0.35f, 0.26f);

            glTexCoord2f(0.4f, 1.0f);  glVertex3f(0.0f, 0.05f, zEdge);
        }
        else {
            // Right Chest Lapel
            glTexCoord2f(0.6f, 1.0f);  glVertex3f(0.0f, 0.05f, zEdge);

            glTexCoord2f(0.8f, 0.65f); glVertex3f(0.12f, -0.35f, 0.26f);

            glTexCoord2f(1.0f, 1.0f);  glVertex3f(relTipX, 0.0f, 0.0f);
        }
        glEnd();
        glPopMatrix();

        //Gold outline lapel (inner layer)
        glPushMatrix();
        glTranslatef(side * 0.16f, 2.53f, 0.0f);

        glColor3f(0.85f, 0.75f, 0.45f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, -0.2f, 1.0f);

        if (side == -1) {
            // Left Chest Lapel
            glVertex3f(-relTipX - 0.02f, 0.0f, 0.0f - 0.02f);

            glVertex3f(-0.12f - 0.02f, -0.35f, 0.26f - 0.02);

            glVertex3f(0.0f - 0.02f, 0.05f, zEdge - 0.02f);
        }
        else {
            // Right Chest Lapel
            glVertex3f(0.0f + 0.02f, 0.05f, zEdge - 0.02f);

            glVertex3f(0.12f + 0.02f, -0.35f, 0.26f - 0.02f);

            glVertex3f(relTipX + 0.02f, 0.0f, 0.0f - 0.02f);
        }
        glEnd();
        applyElementColour();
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
    int   segments = 64;
    float startAngle = 45.0f;
    float endAngle = 315.0f;
    float angleStep = (endAngle - startAngle) / segments;

    // We draw this loop 3 times with different radius offsets and colours.
    // A small struct drives all 3 passes cleanly.
    struct Pass { float dTop; float dBot; float r; float g; float b; bool useElement; };
    Pass passes[4] = {
        { -0.010f, -0.018f, 0.00f, 0.00f, 0.00f, true  }, // element inner (smallest, inner)
        {  0.000f,  0.000f, 0.80f, 0.66f, 0.25f, false }, // gold
        {  0.018f,  0.022f, 0.52f, 0.68f, 0.85f, false }, // blue
        {  0.035f,  0.041f, 0.00f, 0.00f, 0.00f, true  }, // element outer (largest, outside)
    };

    for (int p = 0; p < 4; p++)
    {
        if (passes[p].useElement)
            applyElementColour();
        else
            glColor3f(passes[p].r, passes[p].g, passes[p].b);

        float tR = topRadius + passes[p].dTop;
        float bR = bottomRadius + passes[p].dBot;

        glBegin(GL_QUADS);
        for (int i = 0; i < segments; i++)
        {
            float deg1 = startAngle + i * angleStep;
            float deg2 = startAngle + (i + 1) * angleStep;
            float a1 = deg1 * PI / 180.0f;
            float a2 = deg2 * PI / 180.0f;

            float tX1 = sinf(a1) * tR;  float tZ1 = cosf(a1) * tR;
            float tX2 = sinf(a2) * tR;  float tZ2 = cosf(a2) * tR;
            float bX1 = sinf(a1) * bR;  float bZ1 = cosf(a1) * bR;
            float bX2 = sinf(a2) * bR;  float bZ2 = cosf(a2) * bR;

            float h1 = getHemHeight(deg1, maxDrop);
            float h2 = getHemHeight(deg2, maxDrop);

            glNormal3f(sinf(a1), 0.2f, cosf(a1));
            glTexCoord2f((float)i / segments, 1.0f);
            glVertex3f(tX1, 0.0f, tZ1);

            glNormal3f(sinf(a2), 0.2f, cosf(a2));
            glTexCoord2f((float)(i + 1) / segments, 1.0f);
            glVertex3f(tX2, 0.0f, tZ2);

            glNormal3f(sinf(a2), 0.2f, cosf(a2));
            glTexCoord2f((float)(i + 1) / segments, 0.0f);
            glVertex3f(bX2, -h2, bZ2);

            glNormal3f(sinf(a1), 0.2f, cosf(a1));
            glTexCoord2f((float)i / segments, 0.0f);
            glVertex3f(bX1, -h1, bZ1);
        }
        glEnd();
    }
}

void drawRobeBackTrim(float topRadius, float bottomRadius, float maxDrop)
{
    // Draws 3 vertical trim strips down the back center of the robe
    // matching the gold/blue/element layering on the front edges.
    // Each strip is a narrow quad running from belt to hemline.

    float backAngle = 180.0f * PI / 180.0f; // exact back center

    // How far each strip sits from the back center angle (in radius units)
    // Gold is outermost, blue inside it, then element colour fills center
    struct Strip { float rOff; float r; float g; float b; bool useElement; };
    Strip strips[3] = {
        { 0.008f, 0.85f, 0.75f, 0.45f, false }, // gold   - outermost
        { 0.004f, 0.52f, 0.68f, 0.85f, false }, // blue   - middle  
        { 0.001f, 0.00f, 0.00f, 0.00f, true  }, // element- innermost
    };

    // Width of each visible strip in angle degrees
    float stripHalfDeg = 8.0f;  // increase = wider strips

    for (int s = 0; s < 3; s++)
    {
        if (strips[s].useElement)
            applyElementColour();
        else
            glColor3f(strips[s].r, strips[s].g, strips[s].b);

        float r = bottomRadius + strips[s].rOff;

        // Draw a narrow arc of quads centred at 180 degrees back
        int   segs = 16;
        float spanDeg = stripHalfDeg * 2.0f * (1.0f - (float)s * 0.3f); // gold widest
        float stepDeg = spanDeg / segs;
        float startDeg = 180.0f - spanDeg * 0.5f;

        glBegin(GL_QUADS);
        for (int i = 0; i < segs; i++)
        {
            float d1 = startDeg + i * stepDeg;
            float d2 = startDeg + (i + 1) * stepDeg;
            float a1 = d1 * PI / 180.0f;
            float a2 = d2 * PI / 180.0f;

            float tR = topRadius + strips[s].rOff;

            float tX1 = sinf(a1) * tR;   float tZ1 = cosf(a1) * tR;
            float tX2 = sinf(a2) * tR;   float tZ2 = cosf(a2) * tR;
            float bX1 = sinf(a1) * r;    float bZ1 = cosf(a1) * r;
            float bX2 = sinf(a2) * r;    float bZ2 = cosf(a2) * r;

            float h1 = getHemHeight(d1, maxDrop);
            float h2 = getHemHeight(d2, maxDrop);

            glNormal3f(sinf(a1), 0.1f, cosf(a1));
            glVertex3f(tX1, 0.0f, tZ1);
            glNormal3f(sinf(a2), 0.1f, cosf(a2));
            glVertex3f(tX2, 0.0f, tZ2);
            glNormal3f(sinf(a2), 0.1f, cosf(a2));
            glVertex3f(bX2, -h2, bZ2);
            glNormal3f(sinf(a1), 0.1f, cosf(a1));
            glVertex3f(bX1, -h1, bZ1);
        }
        glEnd();
    }
}

// ============================================================
//  Custom Geometry: Asymmetric Front Apron (Scale Armor)
// ============================================================
void drawAsymmetricApron()
{
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);

    // Top Right (Tucked under the belt)
    glTexCoord2f(1.0f, 1.0f);
    glVertex3f(0.18f, 0.0f, 0.0f);

    // Top Left (Tucked under the belt)
    glTexCoord2f(0.0f, 1.0f);
    glVertex3f(-0.18f, 0.0f, 0.0f);

    // Bottom Left (The longest point plunging downward)
    // UV is shifted slightly (0.08f) so the texture doesn't warp
    glTexCoord2f(0.08f, 0.0f);
    glVertex3f(-0.15f, -0.85f, 0.0f);

    // Bottom Right (Sweeps dramatically upwards and inwards)
    // UV is calculated mathematically to match the cut
    glTexCoord2f(0.64f, 0.47f);
    glVertex3f(0.05f, -0.45f, 0.0f);

    glEnd();
}

// ============================================================
//  Custom Geometry: Single 3D Teardrop Scale
// ============================================================
void draw3DScale()
{
    glPushMatrix();
    glScalef(0.06f, 0.12f, 0.02f);

    bool useScaleTex = (texMode == 0 && texScale != 0);

    if (useScaleTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texScale);
    }

    gluSphere(quad, 0.5f, 10, 10);

    if (useScaleTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

// ============================================================
//  Custom Geometry: Cascading Scale Cluster
// ============================================================
void drawScaleCluster()
{
    //glColor3f(0.50f, 0.55f, 0.62f);
    glColor3f(1.0f, 1.0f, 1.0f);

    // Draw 4 rows of overlapping scales
    for (int row = 0; row < 4; row++)
    {
        float yDrop = -0.08f * row;      // Drops lower each row
        float zPush = 0.0075f * row;      // Pushes outwards slightly so they overlap nicely

        // Alternate between 3 scales and 2 scales per row to interlock them
        int numScales = (row % 2 == 0) ? 3 : 2;
        float xStart = (numScales == 3) ? -0.06f : -0.03f;

        for (int col = 0; col < numScales; col++)
        {
            glPushMatrix();
            glTranslatef(xStart + (col * 0.06f), -0.05f + yDrop, 0.01f + zPush);

            // Tilt the bottom of the scale slightly outward
            glRotatef(10.0f, 1.0f, 0.0f, 0.0f);

            // Fan them out slightly depending on which side they are on
            float fanAngle = (xStart + (col * 0.06f)) * 100.0f;
            glRotatef(-fanAngle, 0.0f, 0.0f, 1.0f);

            draw3DScale();
            glPopMatrix();
        }
    }
}

// ============================================================
//  Custom Geometry: Animated Flowing Ribbon
// ============================================================
void drawFlowingRibbon(float width, float length, float timeOffset)
{
    int segments = 24; // High resolution for smooth bending

    // Animation control variables
    float waveSpeed = 1.75f;       // How fast the wind blows
    float waveFreq = 3.0f;        // How many curves fit on the ribbon length
    float maxAmplitude = 0.20f;   // How far the bottom tip swings on the Z-axis

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++)
    {
        float maxAmplitude = 0.15f;
        float outwardDrape = 0.25f;

        float v1 = (float)i / segments;       // 0.0 at anchor, 1.0 at tip
        float v2 = (float)(i + 1) / segments;

        float y1 = -length * v1;
        float y2 = -length * v2;

        // --- TRAVELING SINE WAVE MATH ---
        // (Position * Frequency) + (Time * Speed) creates a wave that moves downwards
        float wave1 = (v1 * waveFreq);
        float wave2 = (v2 * waveFreq);

        float timeMod = 0.0f;
        if (idleOn) timeMod = idleTimer * waveSpeed;

        // Calculate Z offset (Swinging forward and back)
        // Multiply by 'v' so the amplitude grows as we go down!
        float z1 = (outwardDrape * v1) + (sinf(wave1 + timeMod + timeOffset) * (maxAmplitude * v1));
        float z2 = (outwardDrape * v2) + (sinf(wave2 + timeMod + timeOffset) * (maxAmplitude * v2));

        // Calculate slight X offset (Twisting left and right)
        float x1 = cosf((wave1 * 0.5f) + (timeMod * 0.8f) + timeOffset) * (0.1f * v1);
        float x2 = cosf((wave2 * 0.5f) + (timeMod * 0.8f) + timeOffset) * (0.1f * v2);

        // Calculate normals for lighting based on the Z slope
        float dz1 = cosf(wave1 + timeMod + timeOffset) * maxAmplitude * waveFreq * v1;
        float dz2 = cosf(wave2 + timeMod + timeOffset) * maxAmplitude * waveFreq * v2;

        glNormal3f(0.0f, -dz1, 1.0f); glTexCoord2f(0.0f, v1); glVertex3f(-width + x1, y1, z1);
        glNormal3f(0.0f, -dz1, 1.0f); glTexCoord2f(1.0f, v1); glVertex3f(width + x1, y1, z1);
        glNormal3f(0.0f, -dz2, 1.0f); glTexCoord2f(1.0f, v2); glVertex3f(width + x2, y2, z2);
        glNormal3f(0.0f, -dz2, 1.0f); glTexCoord2f(0.0f, v2); glVertex3f(-width + x2, y2, z2);
    }
    glEnd();
}

// ============================================================
//  John: Torso Block-out
// ============================================================
void drawTorso()
{
    bool useRobeTex = (texMode == 0 && texRobe != 0);
    bool useLapelTex = (texMode == 0 && texLapel != 0);
    bool useJewelTex = (texMode == 0 && texJewelry != 0);

    glPushMatrix();

    // 1. Base Tunic (Upper Body V-Taper Cylinder)
    applyElementColour();
    if (useRobeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }
    glPushMatrix();
    glTranslatef(0.0f, 1.90f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.25f, 0.38f, 0.65f, 32, 6);
    glPopMatrix();
    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // Collarbone (Suo Gu) Cap
    glPushMatrix();
    glTranslatef(0.0f, 2.55f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 0.38f, 32, 1);
    glPopMatrix();

    // Curved V-Neck Collar on the chest
    glColor3f(0.85f, 0.87f, 0.90f);
    glPushMatrix();
    //if (useLapelTex) {
    //    glEnable(GL_TEXTURE_2D);
    //    glBindTexture(GL_TEXTURE_2D, texLapel);
    //}
    glPushMatrix();
    // Left Lapel
    glTranslatef(-0.08f, 2.46f, 0.20f);
    glRotatef(35.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
    drawCurvedLapel(0.04f, 0.10f, 0.025f, -0.05f, 0.0f);
    glPopMatrix();

    // Right Lapel
    glPushMatrix();
    glTranslatef(0.08f, 2.46f, 0.20f);
    glRotatef(-35.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
    drawCurvedLapel(0.04f, 0.10f, 0.025f, -0.05f, 0.0f);
    glPopMatrix();

    // Torso Wrap Lapel
    glPushMatrix();
    glTranslatef(-0.09f, 2.17f, 0.18f);
    glRotatef(-25.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(-15.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
    drawCurvedLapel(0.04f, 0.26f, 0.01f, -0.05f, -0.02f);
    glPopMatrix();
    //if (useLapelTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // Chest Medallion & Teardrop Pendants
    glPushMatrix();
    if (useJewelTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texJewelry);
    }
    glTranslatef(0.0f, 2.40f, 0.24f);

    // 1. Main Medallion Body
    glColor3f(0.85f, 0.87f, 0.90f); // Bright Silver
    glPushMatrix();
    glScalef(1.0f, 1.0f, 0.3f);
    gluSphere(quad, 0.06f, 16, 16);
    glPopMatrix();

    // Inner Gold Rim
    glColor3f(0.82f, 0.78f, 0.55f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.01f);
    glScalef(1.0f, 1.0f, 0.3f);
    gluSphere(quad, 0.045f, 12, 12);
    glPopMatrix();

    // 2. Teardrop Pendants
    glColor3f(0.70f, 0.75f, 0.80f); // darker silver

    // Bottom Pendant
    glPushMatrix();
    glTranslatef(0.0f, -0.08f, 0.0f);
    glScalef(0.02f, 0.04f, 0.02f);
    gluSphere(quad, 1.0f, 10, 10);
    glPopMatrix();

    // Top-Left Pendant
    glPushMatrix();
    glTranslatef(-0.055f, 0.045f, 0.0f);
    glRotatef(35.0f, 0.0f, 0.0f, 1.0f);
    glScalef(0.015f, 0.035f, 0.015f);
    gluSphere(quad, 1.0f, 10, 10);
    glPopMatrix();

    // Top-Right Pendant
    glPushMatrix();
    glTranslatef(0.055f, 0.045f, 0.0f);
    glRotatef(-35.0f, 0.0f, 0.0f, 1.0f);
    glScalef(0.015f, 0.035f, 0.015f);
    gluSphere(quad, 1.0f, 10, 10);
    glPopMatrix();

    if (useJewelTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // 2. Flipped High Collar (Single Banded Layer)
    glPushMatrix();
    if (useRobeTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }
    glTranslatef(0.0f, 2.45f, 0.0f);
    glRotatef(5.0f, 1.0f, 0.0f, 0.0f);

    drawFlippedCollar(); // Automatically draws White -> Blue -> Gold!
    if (useRobeTex) glDisable(GL_TEXTURE_2D);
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

        // Just a tiny 5-degree sweep backward to match his upright posture.
        glRotatef(5.0f, 1.0f, 0.0f, 0.0f);

        // Draw Gold Trim Base 
        glPushMatrix();
        glTranslatef(0.0f, -0.015f, 0.0f);
        glColor3f(0.82f, 0.78f, 0.55f);
        drawWingPauldron(0.015f);
        glPopMatrix();

        // Draw Main Element Plate
        applyElementColour();
        bool useArmourTex = (texMode == 0 && texRobe != 0);
        if (useArmourTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texArmour);
        }
        glPushMatrix();
        glTranslatef(0.0f, 0.01f, 0.0f);
        drawWingPauldron(0.0f);
        glPopMatrix();

        if (useArmourTex) glDisable(GL_TEXTURE_2D);
        glPopMatrix();
    }

    // 4b. Shoulder Extensions (Fused Front & Back)
    glPushMatrix();

    applyElementColour(); // Matches the pauldron color perfectly
    bool useArmourTex = (texMode == 0 && texRobe != 0);
    if (useArmourTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texArmour);
    }

    drawShoulderExtensions(); // Drawn only once!

    if (useArmourTex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // --- 4c. Front Draped Sashes (Blue with Gold Outline) ---
    float sashTrims[2] = { 0.015f, 0.0f };
    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        // Anchor at the collarbone, just under the shoulder lapels
        glTranslatef(side * 0.18f, 2.50f, 0.15f);

        // Tilt them slightly outward to match the chest slope
        glRotatef(side * 10.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(5.0f, 1.0f, 0.0f, 0.0f);

        for (int i = 0; i < 2; i++) {
            if (i == 0) glColor3f(0.82f, 0.78f, 0.55f);      // Gold Outline
            else glColor3f(0.55f, 0.65f, 0.80f);             // Light Blue Main

            glPushMatrix();
            glScalef(1.0f + sashTrims[i], 1.0f, 1.0f + sashTrims[i]);

            // Parameters: 
            // tuckX = side * -0.13f (Pulls them powerfully inward to the center buckle)
            // bulgeZ = 0.10f (Pushes them out so they drape over the chest clothes)
            // tuckZ = -0.05f (Tucks them deep into the belt at the end)
            // sagY = 0.05f (Adds that heavy gravity loop at the bottom)
            drawFrontDrapedSash(0.035f, 0.62f, side * -0.13f, 0.15f, -0.05f, 0.05f);

            glPopMatrix();
        }
        glPopMatrix();
    }

    // 5. The Belt
    glColor3f(0.85f, 0.75f, 0.45f);
    glPushMatrix();
    glTranslatef(0.0f, 1.88f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.28f, 0.28f, 0.08f, 16, 2);
    glPopMatrix();

    // --- Animated Waist Ribbons (Blue with Gold outline logic) ---
    float ribbonTrims[2] = { 0.015f, 0.0f }; // Expansion for Gold Outline

    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        // Anchor them to the sides of the belt
        glTranslatef(side * 0.26f, 1.89f, 0.10f);

        // Tilt them slightly outward
        glRotatef(side * 15.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(side * 30.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-20.0f, 1.0f, 0.0f, 0.0f);

        // Offset the animation phase for left vs right
        float phase = (side == -1) ? 0.0f : PI;

        // Draw Layered Outline (Gold under Blue)
        for (int i = 0; i < 2; i++) {
            if (i == 0) glColor3f(0.82f, 0.78f, 0.55f);      // Gold
            else glColor3f(0.55f, 0.65f, 0.80f);             // Light Blue

            glPushMatrix();
            // Scale outwards for the trim
            glScalef(1.0f + ribbonTrims[i], 1.0f, 1.0f + ribbonTrims[i]);
            // Call our new animated function!
            drawFlowingRibbon(0.04f, 1.20f, phase);
            glPopMatrix();
        }

        glPopMatrix();
    }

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

    // --- COMBINED WIND & GRAVITY LOGIC ---
    float robeXRot = 0.0f;

    // Walking Billow and bouncing animation
    if (walkBlend > 0.0f) {
        // During sprint: robe is lifted much more to match torso and legs
        float baseWind = isSprinting ? -55.0f : -15.0f;  // sprint lifts robe hard
        float windResistance = -baseWind * walkBlend;
        float stepBounce = sinf(walkTimer * 2.0f) * (isSprinting ? 12.0f : 2.5f) * walkBlend;
        robeXRot += (windResistance + stepBounce);

    }

    // Jumping Billow
    if (isJumping) {
        // charY pushes the robe upward on the X axis
        robeXRot -= (charY * -20.0f);
    }

    glRotatef(robeXRot, 1.0f, 0.0f, 0.0f);
    glScalef(1.0f, 1.0f, 0.50f);
    drawOpenRobe(0.29f, 0.55f, 1.40f);
    drawRobeBackTrim(0.29f, 0.55f, 1.40f);
    glPopMatrix();
    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // 7. Front "Apron" (The overlapping scale armor flap)
    glPushMatrix();
    glTranslatef(0.0f, 2.28f, 0.09f);   // Front edge of belt
    glRotatef(-5.0f, 1.0f, 0.0f, 0.0f); // Very slight forward tilt over the legs
    glTranslatef(0.0f, -0.4f, 0.0f);

    // --- LAYER 1: Translucent Textured Apron ---
    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(1.0f, 1.0f, 1.0f, 0.85); // Silver, 0.85 opacity

    // Binding apron texture
    bool useApronTex = (texMode == 0 && texApron != 0);
    if (useApronTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texApron);
    }

    drawAsymmetricApron();

    if (useApronTex) glDisable(GL_TEXTURE_2D); // Unbind

    // Turn off blending so the rest of the body is solid
    glDisable(GL_BLEND);

    // --- LAYER 2: The 3D Dark Scale Cluster ---
    drawScaleCluster();

    glPopMatrix();

    glPopMatrix(); //end of torso
}

// ============================================================
//  Draw one complete leg + boot  
// ============================================================
void drawLeg(float xPos, float mirror, float kneeAngle)
{
    glPushMatrix();
    glTranslatef(xPos, 1.85f, 0.0f);

    bool usePantsTex = (texMode == 0 && texPants != 0);

    // =====================================================
    //  THIGH
    // =====================================================
    if (usePantsTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texPants);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.12f, 0.12f, 0.18f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -0.7f, 0.01f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.15f, 0.12f, 0.70f, 12, 5);
    gluDisk(quad, 0, 0.108f, 12, 1);
    glTranslatef(0, 0, 0.70f); gluDisk(quad, 0, 0.090f, 12, 1);
    glPopMatrix();
    if (usePantsTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    //  KNEE JOINT
    // =====================================================
    if (usePantsTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texPants);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.18f, 0.20f, 0.28f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -0.70f, 0.02f);
    glScalef(1.0f, 0.82f, 1.0f);
    gluSphere(quad, 0.12f, 12, 10);
    glPopMatrix();
    if (usePantsTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    // ---KNEE PIVOT---
    // =====================================================
    // Move down to the knee's exact Y position (-0.70f)
    glTranslatef(0.0f, -0.70f, 0.0f);

    // Bend the knee backward
    glRotatef(kneeAngle, 1.0f, 0.0f, 0.0f);

    // Move back up so the Calf coordinates still draw correctly
    glTranslatef(0.0f, 0.70f, 0.0f);

    // =====================================================
    //  CALF / SHIN  (knee y=-0.74 down to ankle y=-1.49)
    //  Length = 0.75 units
    // =====================================================
    if (usePantsTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texPants);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.12f, 0.12f, 0.18f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -1.3f, 0.01f);
    glRotatef(1.5f, 1.0f, 0.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glColor3f(0.12f, 0.12f, 0.18f);
    gluCylinder(quad, 0.085f, 0.115f, 0.75f, 12, 5);
    gluDisk(quad, 0, 0.086f, 12, 1);
    glTranslatef(0, 0, 0.75f);
    gluDisk(quad, 0, 0.072f, 12, 1);
    glPopMatrix();
    if (usePantsTex) glDisable(GL_TEXTURE_2D);

    // =====================================================
    //  ANKLE
    // =====================================================
    if (usePantsTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texPants);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.14f, 0.16f, 0.24f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -1.2f, 0.015f);
    glScalef(1.0f, 0.72f, 1.0f);
    gluSphere(quad, 0.085f, 12, 8);
    glPopMatrix();
    if (usePantsTex) glDisable(GL_TEXTURE_2D);

    // Gold ankle trim band (no texture   always gold)
    // Gold ankle trim band   goldSword texture
    bool useGoldTex = (texMode == 0 && texGoldSword != 0);
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.78f, 0.62f, 0.22f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -1.2f, 0.015f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.095f, 0.095f, 0.026f, 12, 1);
    gluDisk(quad, 0, 0.088f, 12, 1);
    glTranslatef(0, 0, 0.026f);
    gluDisk(quad, 0, 0.095f, 12, 1);
    glPopMatrix();
    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    // Thin second gold ring   goldSword texture
    if (useGoldTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texGoldSword);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.78f, 0.62f, 0.22f);
    }
    glPushMatrix();
    glTranslatef(0.0f, -1.18f, 0.015f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.090f, 0.090f, 0.013f, 12, 1);
    gluDisk(quad, 0, 0.084f, 12, 1);
    glTranslatef(0, 0, 0.013f);
    gluDisk(quad, 0, 0.090f, 12, 1);
    glPopMatrix();
    if (useGoldTex) glDisable(GL_TEXTURE_2D);

    glPopMatrix(); // end leg
}

void drawBoot(float mirror)
{
    glPushMatrix();
    glTranslatef(mirror * 0.14f, 0.0f, 0.0f);
    if (mirror < 0.0f) glScalef(-1.0f, 1.0f, 1.0f);

    bool useBootTex = (texMode == 0 && texBoot != 0);

    // =============================================
    //  SHAPE 1: SOLE   no texture, kept very dark
    // =============================================
    float soleW = 0.115f;
    float soleF = 0.30f;
    float soleB = 0.090f;
    float soleY0 = 0.010f;
    float soleY1 = 0.040f;

    glColor3f(0.10f, 0.10f, 0.14f); // sole always dark, no texture
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glVertex3f(-soleW, soleY0, -soleB); glVertex3f(soleW, soleY0, -soleB);
    glVertex3f(soleW, soleY0, soleF);   glVertex3f(-soleW, soleY0, soleF);

    glNormal3f(0, 1, 0);
    glVertex3f(-soleW, soleY1, -soleB); glVertex3f(-soleW, soleY1, soleF);
    glVertex3f(soleW, soleY1, soleF);   glVertex3f(soleW, soleY1, -soleB);

    glNormal3f(0, 0, -1);
    glVertex3f(-soleW, soleY0, -soleB); glVertex3f(-soleW, soleY1, -soleB);
    glVertex3f(soleW, soleY1, -soleB);  glVertex3f(soleW, soleY0, -soleB);

    glNormal3f(-1, 0, 0);
    glVertex3f(-soleW, soleY0, -soleB); glVertex3f(-soleW, soleY0, soleF);
    glVertex3f(-soleW, soleY1, soleF);  glVertex3f(-soleW, soleY1, -soleB);

    glNormal3f(1, 0, 0);
    glVertex3f(soleW, soleY0, -soleB); glVertex3f(soleW, soleY1, -soleB);
    glVertex3f(soleW, soleY1, soleF);  glVertex3f(soleW, soleY0, soleF);

    glNormal3f(0, 0, 1);
    glVertex3f(-soleW, soleY0, soleF); glVertex3f(soleW, soleY0, soleF);
    glVertex3f(soleW, soleY1, soleF);  glVertex3f(-soleW, soleY1, soleF);
    glEnd();

    // =============================================
    //  SHAPE 2: SHAFT   boot texture
    // =============================================
    float shW = 0.098f;
    float shD = 0.088f;
    float shY0 = soleY1;
    float shY1 = shY0 + 0.560f;

    if (useBootTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBoot);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.22f, 0.23f, 0.29f);
    }
    glBegin(GL_QUADS);
    // Back
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f(-shW, shY0, -shD);
    glTexCoord2f(0, 1); glVertex3f(-shW, shY1, -shD);
    glTexCoord2f(1, 1); glVertex3f(shW, shY1, -shD);
    glTexCoord2f(1, 0); glVertex3f(shW, shY0, -shD);
    // Front
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-shW, shY0, shD);
    glTexCoord2f(1, 0); glVertex3f(shW, shY0, shD);
    glTexCoord2f(1, 1); glVertex3f(shW, shY1, shD);
    glTexCoord2f(0, 1); glVertex3f(-shW, shY1, shD);
    // Left
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(-shW, shY0, -shD);
    glTexCoord2f(1, 0); glVertex3f(-shW, shY0, shD);
    glTexCoord2f(1, 1); glVertex3f(-shW, shY1, shD);
    glTexCoord2f(0, 1); glVertex3f(-shW, shY1, -shD);
    // Right
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(shW, shY0, -shD);
    glTexCoord2f(0, 1); glVertex3f(shW, shY1, -shD);
    glTexCoord2f(1, 1); glVertex3f(shW, shY1, shD);
    glTexCoord2f(1, 0); glVertex3f(shW, shY0, shD);
    glEnd();
    if (useBootTex) glDisable(GL_TEXTURE_2D);

    // =============================================
    //  SHAPE 3: TRIANGLE WEDGE   boot texture
    // =============================================
    float sW = 0.5f;
    float sY0 = 1.0f;
    float sD = 0.5f;
    float solW = 0.7f;
    float solY1 = 0.0f;
    float solB = 0.6f;
    float solF = 1.5f;

    float sW_total = sW * 2.0f;
    float sH_total = 0.560f;
    float sD_total = sD * 2.0f;
    float centerY = sY0 + (sH_total * 0.5f);

    // Box part of wedge
    if (useBootTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBoot);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.22f, 0.23f, 0.29f);
    }
    glPushMatrix();
    glTranslatef(0.0f, centerY - 1.2f, 0.2f);
    glScalef(0.15f, 0.13f, 0.19f);
    drawBox(sW_total + 0.6f, sH_total, sD_total);
    glPopMatrix();

    // Triangle wedge
    if (!useBootTex) glColor3f(0.20f, 0.21f, 0.27f);
    glPushMatrix();
    glScalef(0.165f, 0.15f, 0.18f);
    glTranslatef(0.0f, 0.65f, 0.11f);
    {
        float AL[3] = { -sW,  sY0, -sD };
        float AR[3] = { sW,  sY0, -sD };
        float AF[3] = { sW,  sY0,  sD };
        float AFL[3] = { -sW,  sY0,  sD };
        float CL[3] = { -solW, solY1, -solB };
        float CR[3] = { solW, solY1, -solB };
        float DL[3] = { -solW, solY1,  solF };
        float DR[3] = { solW, solY1,  solF };

        glBegin(GL_TRIANGLES);
        glNormal3f(-1, 0, 0);
        glTexCoord2f(0, 0); glVertex3fv(AFL);
        glTexCoord2f(0, 1); glVertex3fv(CL);
        glTexCoord2f(1, 0); glVertex3fv(DL);

        glNormal3f(1, 0, 0);
        glTexCoord2f(0, 0); glVertex3fv(AF);
        glTexCoord2f(1, 0); glVertex3fv(DR);
        glTexCoord2f(0, 1); glVertex3fv(CR);
        glEnd();

        glBegin(GL_QUADS);
        glNormal3f(0, 0, -1);
        glTexCoord2f(0, 0); glVertex3fv(CL);
        glTexCoord2f(1, 0); glVertex3fv(CR);
        glTexCoord2f(1, 1); glVertex3fv(AR);
        glTexCoord2f(0, 1); glVertex3fv(AL);

        glNormal3f(0, 1, 0);
        glTexCoord2f(0, 0); glVertex3fv(AL);
        glTexCoord2f(1, 0); glVertex3fv(AR);
        glTexCoord2f(1, 1); glVertex3fv(AF);
        glTexCoord2f(0, 1); glVertex3fv(AFL);

        glNormal3f(0, 0.707f, 0.707f);
        glTexCoord2f(0, 1); glVertex3fv(AFL);
        glTexCoord2f(1, 1); glVertex3fv(AF);
        glTexCoord2f(1, 0); glVertex3fv(DR);
        glTexCoord2f(0, 0); glVertex3fv(DL);

        glNormal3f(0, -1, 0);
        glTexCoord2f(0, 0); glVertex3fv(CL);
        glTexCoord2f(1, 0); glVertex3fv(DL);
        glTexCoord2f(1, 1); glVertex3fv(DR);
        glTexCoord2f(0, 1); glVertex3fv(CR);
        glEnd();
    }
    glPopMatrix();
    if (useBootTex) glDisable(GL_TEXTURE_2D);

    // =============================================
    //  SHAPE 4: HALF SPHERE toe cap   boot texture
    // =============================================
    if (useBootTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBoot);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.20f, 0.21f, 0.27f);
    }
    {
        int   slices = 16;
        int   stacks = 8;
        float toeR = 0.115f;

        glPushMatrix();
        glTranslatef(0.0f, soleY1 - 0.03f, soleF);
        glScalef(1.0f, 1.0f, 0.65f);

        for (int j = 0; j < stacks; j++)
        {
            float phi0 = (float)j / stacks * PI * 0.5f;
            float phi1 = (float)(j + 1) / stacks * PI * 0.5f;

            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= slices; i++)
            {
                float theta = (float)i / slices * PI;

                float x0 = sinf(phi0) * cosf(theta);
                float y0 = cosf(phi0);
                float z0 = sinf(phi0) * sinf(theta);
                float x1 = sinf(phi1) * cosf(theta);
                float y1 = cosf(phi1);
                float z1 = sinf(phi1) * sinf(theta);

                // UV: wrap theta around X, phi down Y
                float u = (float)i / slices;
                float v0 = (float)j / stacks;
                float v1 = (float)(j + 1) / stacks;

                glNormal3f(x0, y0, z0);
                glTexCoord2f(u, v0);
                glVertex3f(x0 * toeR, y0 * toeR, z0 * toeR);
                glNormal3f(x1, y1, z1);
                glTexCoord2f(u, v1);
                glVertex3f(x1 * toeR, y1 * toeR, z1 * toeR);
            }
            glEnd();
        }

        // Closing disc   dark sole color, no texture
        if (useBootTex) glDisable(GL_TEXTURE_2D);
        glColor3f(0.10f, 0.10f, 0.14f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, -1, 0);
        glVertex3f(0, 0, 0);
        for (int i = 0; i <= slices; i++) {
            float theta = (float)i / slices * PI;
            glVertex3f(cosf(theta) * toeR, 0, sinf(theta) * toeR);
        }
        glEnd();

        glPopMatrix();
    }

    glPopMatrix(); // end boot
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

    // ---- Root transform: Position + Facing + Idle bob + Torso rotation ----
    glPushMatrix();
    // 1. Move him to his actual world position
    glTranslatef(charX, charY + idleBob, charZ);
    // 2. Rotate character to face the direction he is walking
    glRotatef(charFacing, 0.0f, 1.0f, 0.0f);

    // NARUTO RUN LEAN: whole body tilts forward during sprint
    // sprintLean smoothly transitions 0->35 degrees
    glRotatef(sprintLean, 1.0f, 0.0f, 0.0f);

    // ================================================
    //  LEGS & BOOTS (Animated Merge)
    // ================================================
    float walkSwing = 0.0f;
    if (walkBlend > 0.0f) {
        // Naruto run: much higher knee lift, faster tempo, and more aggressive leg swing when sprinting
        float swingAmt = isSprinting ? 45.0f : 15.0f;
        walkSwing = sinf(walkTimer) * swingAmt * walkBlend;
    }

    for (int side = -1; side <= 1; side += 2)
    {
        // Calculate the Angles
        float hipAngle = side * walkSwing;
        float kneeAngle = 0.0f;

        // This Cosine math ensures the knee only bends when the leg is moving forward
        float kneeWave = (side == 1) ? -cosf(walkTimer) : cosf(walkTimer);
        if (kneeWave > 0.0f) {
            // Naruto run: much sharper knee bend (up to 90 degrees)
            float kneeBend = isSprinting ? 90.0f : 50.0f;
            kneeAngle = kneeWave * kneeBend * walkBlend;
        }

        // KNEE JUMP POSE
        if (isJumping) {
            // Smoothly blend the pose based on height so knee curls up as character leaves the ground.
            // (charY reaches about 1.4 at the peak of jump)
            float jumpProgress = charY * 1.5f;
            if (jumpProgress > 1.0f) jumpProgress = 1.0f;

            if (side == 1) {
                // Right Leg: Tucked High (Flying Knee)
                // Negative Hip = Raise thigh forward, Positive Knee = Bend calf backward
                hipAngle = hipAngle + (-70.0f - hipAngle) * jumpProgress;
                kneeAngle = kneeAngle + (100.0f - kneeAngle) * jumpProgress;
            }
            else {
                // Left Leg: Trailing straight down and slightly back
                hipAngle = hipAngle + (15.0f - hipAngle) * jumpProgress;
                kneeAngle = kneeAngle + (25.0f - kneeAngle) * jumpProgress;
            }
        }

        glPushMatrix();
        // HIP PIVOT
        glTranslatef(side * 0.14f, 1.85f, 0.0f);
        glRotatef(hipAngle, 1.0f, 0.0f, 0.0f);
        glTranslatef(-side * 0.14f, -1.85f, 0.0f);

        drawLeg(side * 0.14f, (float)side, kneeAngle);

        // KNEE PIVOT FOR THE BOOT
        // for boots to bend with knee
        glTranslatef(side * 0.14f, 1.15f, 0.0f);
        glRotatef(kneeAngle, 1.0f, 0.0f, 0.0f);
        glTranslatef(-side * 0.14f, -1.15f, 0.0f);

        glPushMatrix();
        glScalef(0.8f, 0.8f, 0.8f);
        glTranslatef(side * 0.03f, 0.08f, 0.01f);
        drawBoot((float)side);
        glPopMatrix();

        glPopMatrix();
    }

    // ================================================
    //  TORSO / BODY
    // ================================================

    // Torso Rotation
    glRotatef(torsoAngle, 0.0f, 1.0f, 0.0f);
    // Core upper body
    drawTorso();

    // ================================================
    //  ROBE PANELS
    //  texMode 0 = textured, 1 = colour only
    // ================================================

    applyElementColour();
    bool useRobeTex = (texMode == 0 && texRobe != 0);
    if (useRobeTex)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texRobe);
    }

    if (useRobeTex) glDisable(GL_TEXTURE_2D);

    // ================================================
    //  ARMS 
    // ================================================

    // Arms swing in the opposite direction of the legs
    float rightArmSwing = 0.0f;
    float leftArmSwing = 0.0f;

    // Attack pose overrides walk swing
    float raiseArm = 0.0f;   // arm that raises up (pointing to sky)
    float sideArm = 0.0f;   // arm that extends sideways

    if (attackOn)
    {
        // Smooth ease-in using smoothstep on attackWindUp
        float t = attackWindUp * attackWindUp * (3.0f - 2.0f * attackWindUp);

        // Raised arm: rotates backward/upward (negative X = arm goes up in front)
        raiseArm = -110.0f * t;   // -110 degrees = arm fully raised, hand pointing up

        // Side arm: rotates outward on Z in drawArm via the mirror flare,
        // we add extra X rotation here to push it out and slightly back
        sideArm = 30.0f * t;    // positive = arm drops/extends outward
    }

    if (isSprinting && walkBlend > 0.0f)
    {
        // Naruto arms: both arms trail back
        // Base angle is large positive (pointing backward = +X rotation on shoulder)
        // Small swing oscillation added on top so they're not completely frozen
        float sprintSwing = sinf(walkTimer) * 8.0f * walkBlend;  // tiny oscillation
        float trailAngle = 70.0f * walkBlend;  // arms pulled back 70 degrees

        // Right arm trails back, left arm trails back, small alternating oscillation
        rightArmSwing = trailAngle + sprintSwing;
        leftArmSwing = trailAngle - sprintSwing;
    }
    else if (!attackOn)
    {
        // Normal walk: arms swing opposite to legs
        rightArmSwing = -walkSwing;
        leftArmSwing = walkSwing;
    }

    // attackPhase 0: right arm raises, left extends out
    // attackPhase 1: left arm raises, right extends out
    float rightFinal = attackOn ? (attackPhase == 0 ? sideArm : raiseArm) : rightArmSwing;
    float leftFinal = attackOn ? (attackPhase == 0 ? raiseArm : sideArm) : leftArmSwing;

    // --- Majestic Leap Arms (Z-Axis Spread) ---
    float jumpSpread = 0.0f;
    bool castBlend = 0.0f;

    if (attackOn) {
        castBlend = attackWindUp;
    }

    if (ultimateAttackOn) {
        // Calculate how fast the arms should raise.
        // ultimateTimer advances at 2.5x real speed. Multiplying by 2.0f means 
        // the arms will finish lifting in the first ~0.2 real-world seconds.
        float liftProgress = ultimateTimer * 2.0f;
        if (liftProgress > 1.0f) liftProgress = 1.0f; // Lock it at 100% once fully raised

        // If the ultimate is about to end (timer > 11.5 of 12.5), reverse the lift progress
        if (ultimateTimer > 11.5f) {
            liftProgress = 12.5f - ultimateTimer;
            if (liftProgress < 0.0f) liftProgress = 0.0f;
        }

        // Smoothstep formula (t^2 * (3 - 2t)) gives ease-in-out feel
        float ease = liftProgress * liftProgress * (3.0f - 2.0f * liftProgress);

        // blend from whatever the arms were doing (walking/idle) to the cast pose
        rightFinal = rightArmSwing + (-90.0f - rightArmSwing) * ease;
        leftFinal = leftArmSwing + (-10.0f - leftArmSwing) * ease;

        castBlend = ease;
    }
    else if (isJumping && !attackOn) {
        // Cancel the forward/backward walking swing while in the air
        rightFinal = 0.0f;
        leftFinal = 0.0f;
        // Calculate the Z-axis wing spread based on height
        jumpSpread = charY * 25.0f;
        if (jumpSpread > 65.0f) jumpSpread = 65.0f; // Max spread limit
    }

    // Apply summon arm override
    float rightFinalActual = rightFinal;
    if (summonPhase >= 1)
        rightFinalActual = -summonArmAngle;  // raise right arm upward

    drawArm(armAngle + attackArmOffset + rightFinalActual, 1.0f, castBlend, jumpSpread);
    drawArm(armAngle + attackArmOffset + leftFinal, -1.0f, castBlend, jumpSpread);

    // ================================================
    //  NECK + HEAD
    // ================================================
    // Neck
    glColor3f(1.0f, 1.0f, 1.0f);
    if (texMode == 0 && texSkin != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSkin);
    }
    glPushMatrix();
    glTranslatef(0.0f, 2.45f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.08f, 0.08f, 0.35f, 16, 3);
    glPopMatrix();

    // Head
    glPushMatrix();
    glTranslatef(0.0f, 2.80f, 0.0f);
    glScalef(0.90f, 1.25f, 0.95f);

    drawCharacterHead();
    // Hair
    drawHairStrands();
    drawHairBandAndBun();

    if (texMode == 0 && texSkin != 0) glDisable(GL_TEXTURE_2D);

    glPopMatrix();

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
    //  FLOATING SWORDS
    // ================================================
    glPushMatrix();
    glRotatef(-sprintLean, 1.0f, 0.0f, 0.0f);

    int actualRobeColour = robeColour;

    if (ultimateAttackOn)
    {
        // Summon 8 Swords (2 Fire, 2 Nature, 2 Water, 2 Spirit)
        for (int s = 0; s < 8; s++)
        {
            glPushMatrix();
            currentUltimateIndex = s;

            robeColour = s % 4;

            switch (robeColour) {
            case 1:  drawFireSword(bobAngle, 1.0f);   break;
            case 2:  drawNatureSword(bobAngle, 1.0f); break;
            case 3:  drawWaterSword(bobAngle, 1.0f);  break;
            default: drawWindSword(bobAngle, 1.0f);   break;
            }
            glPopMatrix();
        }
        currentUltimateIndex = -1; // Safety reset
    }
    else
    {
        if (summonPhase == 0)  // ADD THIS
        {
            drawSwordChangeEffect();
            // Normal state: 2 swords orbiting (1 on each side)
            for (int s = 0; s < 2; s++)
            {
                float side = (s == 0) ? 1.0f : -1.0f;
                glPushMatrix();
                switch (robeColour)
                {
                case 1:  drawFireSword(bobAngle, side);   break;
                case 2:  drawNatureSword(bobAngle, side); break;
                case 3:  drawWaterSword(bobAngle, side);  break;
                default: drawWindSword(bobAngle, side);   break;
                }
                glPopMatrix();
            }
        }  // ADD THIS
    }

    glPopMatrix();

    robeColour = actualRobeColour;


    glPushMatrix();
    glRotatef(-sprintLean, 1.0f, 0.0f, 0.0f);

    // Only draw back swords when NOT in summon mode
    if (summonPhase == 0)
    {
        int actualRobeColour = robeColour;

        if (ultimateAttackOn)
        {
            for (int s = 0; s < 8; s++)
            {
                glPushMatrix();
                currentUltimateIndex = s;
                robeColour = s % 4;
                switch (robeColour) {
                case 1:  drawFireSword(bobAngle, 1.0f);   break;
                case 2:  drawNatureSword(bobAngle, 1.0f); break;
                case 3:  drawWaterSword(bobAngle, 1.0f);  break;
                default: drawWindSword(bobAngle, 1.0f);   break;
                }
                glPopMatrix();
            }
            currentUltimateIndex = -1;
        }
        else
        {
            for (int s = 0; s < 2; s++)
            {
                float side = (s == 0) ? 1.0f : -1.0f;
                glPushMatrix();
                switch (robeColour)
                {
                case 1:  drawFireSword(bobAngle, side);   break;
                case 2:  drawNatureSword(bobAngle, side); break;
                case 3:  drawWaterSword(bobAngle, side);  break;
                default: drawWindSword(bobAngle, side);   break;
                }
                glPopMatrix();
            }
        }
        robeColour = actualRobeColour;
    }

    // phases 1, 2: nothing drawn here — swords are hidden
    // phases 3, 4: drawSummonSwords() handles it below

    glPopMatrix();

    if (summonPhase >= 3)
    {
        drawSummonSwords();
    }

    glPopMatrix();
}

// ============================================================
//  Ground plane
// ============================================================
void drawGround()
{
    glDisable(GL_LIGHTING);
    glColor3f(0.22f, 0.22f, 0.28f);

    float bounds = 100.0f; //platform size

    glBegin(GL_QUADS);
    glVertex3f(-bounds, 0.0f, -bounds);
    glVertex3f(bounds, 0.0f, -bounds);
    glVertex3f(bounds, 0.0f, bounds);
    glVertex3f(-bounds, 0.0f, bounds);
    glEnd();

    // Grid lines for visual reference
    glColor3f(0.30f, 0.30f, 0.36f);
    glBegin(GL_LINES);
    for (int i = -(int)bounds; i <= (int)bounds; i += 2)
    {
        glVertex3f((float)i, 0.01f, -bounds);
        glVertex3f((float)i, 0.01f, bounds);
        glVertex3f(-bounds, 0.01f, (float)i);
        glVertex3f(bounds, 0.01f, (float)i);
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
//effect of the chracter's shirt change
void drawColourChangeEffect()
{
    if (!colourChangeEffect) return;
    if (isDrawingShadow)     return;

    float r, g, b;
    getCurrentRGB(r, g, b);

    float pulse = sinf(colourChangeTimer * PI * 6.0f);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    // --- 1. FULL SCREEN FLASH RING around character ---
    int segments = 64;
    for (int ring = 0; ring < 3; ring++)
    {
        float ringRadius = 0.8f + ring * 0.5f + (colourChangeTimer * 3.0f);
        float ringAlpha = colourChangeFlash * (0.6f - ring * 0.15f) * (0.5f + pulse * 0.5f);
        if (ringAlpha < 0.0f) ringAlpha = 0.0f;

        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= segments; i++)
        {
            float angle = (float)i / segments * 2.0f * PI;
            float cx = cosf(angle);
            float cz = sinf(angle);

            glColor4f(r + 0.3f, g + 0.3f, b + 0.3f, 0.0f);
            glVertex3f(cx * (ringRadius + 0.18f), 1.5f, cz * (ringRadius + 0.18f));

            glColor4f(r, g, b, ringAlpha);
            glVertex3f(cx * ringRadius, 1.5f, cz * ringRadius);
        }
        glEnd();
    }

    // --- 2. VERTICAL LIGHT PILLAR shooting upward ---
    int pillarSegs = 32;
    float pillarHeight = 5.0f + colourChangeTimer * 4.0f;
    for (int layer = 0; layer < 5; layer++)
    {
        float layerR = 0.10f + layer * 0.08f;
        float layerAlpha = colourChangeFlash * (0.5f - layer * 0.08f);
        if (layerAlpha < 0.0f) layerAlpha = 0.0f;

        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= pillarSegs; i++)
        {
            float angle = (float)i / pillarSegs * 2.0f * PI;
            float cx = cosf(angle) * layerR;
            float cz = sinf(angle) * layerR;

            glColor4f(r + 0.4f, g + 0.4f, b + 0.4f, layerAlpha);
            glVertex3f(charX + cx, charY + 0.0f, charZ + cz);

            glColor4f(r, g, b, 0.0f);
            glVertex3f(charX + cx, charY + pillarHeight, charZ + cz);
        }
        glEnd();
    }

    // --- 3. BURST PARTICLES exploding outward ---
    int numParticles = 60;
    glBegin(GL_QUADS);
    for (int i = 0; i < numParticles; i++)
    {
        float angle = (float)i / numParticles * 2.0f * PI;
        float speed = 2.5f + fmodf((float)i * 0.37f, 1.5f);
        float pRadius = colourChangeTimer * speed;
        float pY = charY + 1.5f + sinf(angle * 3.0f) * 0.8f
            + colourChangeTimer * 1.5f;
        float pX = charX + cosf(angle) * pRadius;
        float pZ = charZ + sinf(angle) * pRadius;
        float pSize = 0.06f * colourChangeFlash;
        float pAlpha = colourChangeFlash * (0.5f + pulse * 0.3f);
        if (pAlpha < 0.0f) pAlpha = 0.0f;

        glColor4f(r + 0.2f, g + 0.2f, b + 0.2f, pAlpha);
        glVertex3f(pX, pY + pSize, pZ);
        glVertex3f(pX + pSize, pY, pZ);
        glVertex3f(pX, pY - pSize, pZ);
        glVertex3f(pX - pSize, pY, pZ);
    }
    glEnd();

    // --- 4. GROUND SHOCKWAVE ring ---
    for (int ring = 0; ring < 2; ring++)
    {
        float waveR = colourChangeTimer * (4.0f + ring * 2.0f);
        float waveAlpha = colourChangeFlash * (0.5f - ring * 0.15f);
        if (waveAlpha < 0.0f) waveAlpha = 0.0f;

        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= segments; i++)
        {
            float angle = (float)i / segments * 2.0f * PI;
            float cx = cosf(angle);
            float cz = sinf(angle);

            glColor4f(r, g, b, waveAlpha);
            glVertex3f(charX + cx * waveR, 0.02f, charZ + cz * waveR);
            glColor4f(r, g, b, 0.0f);
            glVertex3f(charX + cx * (waveR + 0.4f), 0.02f, charZ + cz * (waveR + 0.4f));
        }
        glEnd();
    }

    glDepthMask(GL_TRUE);
    glPopAttrib();
}

// ============================================================
//  Main display function (called every frame in message loop)
// ============================================================
void display()
{
    float dt = getDeltaTime();   // seconds since last frame (~0.016 at 60fps)

    float moveSpeed = 6.0f * dt;

    // Raw Keyboard Input
    float rawDX = 0.0f, rawDZ = 0.0f;
    if (GetAsyncKeyState('W') & 0x8000) rawDZ -= 1.0f;
    if (GetAsyncKeyState('S') & 0x8000) rawDZ += 1.0f;
    if (GetAsyncKeyState('A') & 0x8000) rawDX -= 1.0f;
    if (GetAsyncKeyState('D') & 0x8000) rawDX += 1.0f;

    // Camera-Relative Movement Math
    float dx = 0.0f, dz = 0.0f;
    if (rawDX != 0.0f || rawDZ != 0.0f) {
        // Convert camera yaw to radians
        float yawRad = camYaw * PI / 180.0f;

        // Rotate the raw input vector by the camera's viewing angle
        dx = rawDX * cosf(yawRad) + rawDZ * sinf(yawRad);
        dz = -rawDX * sinf(yawRad) + rawDZ * cosf(yawRad);

        // Normalize the vector so diagonal movement isn't accidentally faster
        float length = sqrtf(dx * dx + dz * dz);
        dx /= length;
        dz /= length;
    }

    // Screen-Relative Torso Twisting
    // Check the Dot Product to see if he is facing towards or away from the camera
    float facingDot = cosf((charFacing - camYaw) * PI / 180.0f);
    float twistDir = (facingDot >= 0.0f) ? 1.0f : -1.0f;

    bool twisting = false;
    // Moving the arrow keys to display() makes the rotation frame-rate smooth!
    if (GetAsyncKeyState(VK_LEFT) & 0x8000) {
        torsoAngle -= 150.0f * dt * twistDir;
        twisting = true;
    }
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) {
        torsoAngle += 150.0f * dt * twistDir;
        twisting = true;
    }

    // Auto-center the spine like a rubber band when you let go of the keys
    if (!twisting) {
        torsoAngle -= torsoAngle * dt * 5.0f;
    }

    // Clamp the physical limits of the twist
    if (torsoAngle < -45.0f) torsoAngle = -45.0f;
    if (torsoAngle > 45.0f) torsoAngle = 45.0f;

    // Palm Rotation (Q and E Keys) ---
    if (GetAsyncKeyState('Q') & 0x8000) {
        palmAngle -= 150.0f * dt; // Twist inward / down
    }
    if (GetAsyncKeyState('E') & 0x8000) {
        palmAngle += 150.0f * dt; // Twist outward / up
    }

    // Clamp the wrist so he doesn't break his own arm! (90 degrees each way)
    if (palmAngle < -90.0f) palmAngle = -90.0f;
    if (palmAngle > 90.0f) palmAngle = 90.0f;

    // --- Update Sprint State ---
    isSprinting = (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (dx != 0.0f || dz != 0.0f);

    float targetLean = isSprinting ? 35.0f : 0.0f; // Lean 35 degrees forward when sprinting
    // Smoothly transition the lean so character doesn't snap instantly
    sprintLean += (targetLean - sprintLean) * dt * 5.0f;

    if (dx != 0.0f || dz != 0.0f) {
        float speedMult = isSprinting ? 2.5f : 1.0f; // Sprint is 2.5x faster

        // Normalize the vector
        float length = sqrt(dx * dx + dz * dz);
        dx /= length;
        dz /= length;

        charX += dx * moveSpeed * speedMult;
        charZ += dz * moveSpeed * speedMult;
        charFacing = atan2f(dx, dz) * 180.0f / PI;

        // Walk animation
        // walkTimer faster during sprint for rapid foot movement
        walkTimer += dt * (isSprinting ? 20.0f : 12.0f); // Speed of the footsteps
        walkBlend += dt * 5.0f;  // Smoothly blend into walking
        if (walkBlend > 1.0f) walkBlend = 1.0f;
    }
    else
    {
        // Smoothly slide back to a standing pose when let go WASD key
        walkBlend -= dt * 5.0f;
        if (walkBlend < 0.0f) walkBlend = 0.0f;
    }

    // --- Jumping & Gravity Logic ---
    if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
        if (!isJumping) {
            isJumping = true;
            velocityY = 7.5f; // Initial explosive jump force!
        }
    }

    if (isJumping) {
        charY += velocityY * dt;      // Move him up
        velocityY -= 20.0f * dt;      // Apply heavy gravity to pull him back down

        if (charY <= 0.0f) {
            charY = 0.0f;             // Snap perfectly to the floor
            isJumping = false;        // Landed!
            velocityY = 0.0f;
        }
    }

    // --- Update animation timers (all scaled by real elapsed time) ---
    if (idleOn)
        idleTimer += dt * 2.0f;          // one full bob cycle every ~3 seconds

    // --- Ultimate Attack Timer ---
    if (ultimateAttackOn)
    {
        // Advance the master timer. Adjust this 2.5f to make the Gatling gun shoot faster/slower!
        ultimateTimer += dt * 2.5f;

        // 5 real-world seconds * 2.5 speed multiplier = 12.5f
        if (ultimateTimer >= 12.5f) {
            ultimateAttackOn = false;
            ultimateTimer = 0.0f;
        }
    }

    if (attackOn)
    {
        if (attackWindingUp)
        {
            // Phase 1: wind up sword duration
            attackWindUp += dt * 4.0f;
            if (attackWindUp >= 1.0f)
            {
                attackWindUp = 1.0f;
                attackWindingUp = false;
                attackStabbing = true;   // transition to stab
                attackStab = 0.0f;
            }
        }
        else if (attackStabbing)
        {
            // Phase 2: stab goes 0->1->0 over timer duration using sine
            attackTimer += dt * 8.0f;   // faster = snappier stab
            attackStab = sinf(attackTimer);   // peaks at 1.0 midway

            if (attackTimer >= PI)      // full sine cycle done = stab returned
            {
                attackTimer = 0.0f;
                attackStab = 0.0f;
                // Move to Phase 3 by turning stabbing off
                attackStabbing = false;
            }
        }
        else
        {
            // Phase 3: Wind-down arm after stab finishes
            attackWindUp -= dt * 2.0f;

            if (attackWindUp <= 0.0f)
            {
                attackWindUp = 0.0f;
                attackOn = false;
                attackPhase = (attackPhase + 1) % 2; // alternate next time
            }
        }
    }

    if (haloSpinOn)
    {
        haloAngle += dt * 60.0f;
        if (haloAngle >= 360.0f) haloAngle -= 360.0f;
    }

    // Colour change flash effect timer
    if (colourChangeEffect)
    {
        colourChangeTimer += dt;
        colourChangeFlash = 1.0f - (colourChangeTimer / 1.2f);
        if (colourChangeFlash < 0.0f) colourChangeFlash = 0.0f;
        if (colourChangeTimer >= 1.2f)
        {
            colourChangeEffect = false;
            colourChangeTimer = 0.0f;
            colourChangeFlash = 0.0f;
        }
    }

    // ---- Summon sword animation update ----
    if (summonPhase == 1) {
        summonArmAngle += dt * 90.0f;   // takes ~1 seconds to reach 90
        if (summonArmAngle >= 90.0f) {
            summonArmAngle = 90.0f;
            summonPhase = 2;
        }
    }
    if (summonPhase == 2) {
        summonPalmAngle += dt * 90.0f;  // takes ~1 seconds to reach 90
        if (summonPalmAngle >= 90.0f) {
            summonPalmAngle = 90.0f;
            summonPhase = 3;
            sum_timer = 0.6f;
        }
    }
    if (summonPhase == 3)
    {
        // --- STEP A: INITIALIZE ALL 4 ---
        if (sum_count == 0)
        {
            for (int i = 0; i < 4; i++) {
                sum_active[i] = true;
                sum_radius[i] = 1.2f;  // Start wide (around body)
                sum_angle[i] = i * 90.0f; // Start at different sides of the body
                sum_parked[i] = false;
                sum_final[i] = i * 90.0f; // Final positions: 0, 90, 180, 270
                sum_selfAngle[i] = 0.0f;
            }
            sum_count = 4;
            sum_timer = 0.0f; // We use this as a "Transition Lerp" timer
        }

        sum_timer += dt;
        bool allParked = true;

        // How far we are in the "Moving to Hand" transition (0.0 to 1.0)
        float transition = sum_timer / 2.0f; // Takes 2 seconds to move to palm
        if (transition > 1.0f) transition = 1.0f;

        for (int i = 0; i < 4; i++)
        {
            if (sum_parked[i]) {
                sum_selfAngle[i] += dt * 90.0f;
                continue;
            }

            allParked = false;

            // 1. Orbit Rotation (Spins around the Y-axis while rising)
            sum_angle[i] += dt * 500.0f;

            // 2. Self-Spin
            sum_selfAngle[i] += dt * 300.0f;

            // 3. Shrink radius toward the hand as they arrive
            float targetRadius = 0.6f;
            if (sum_radius[i] > targetRadius) {
                sum_radius[i] -= dt * 0.3f;
            }

            // 4. Staggered Stop Logic
            // Sword 0 stops first, Sword 3 stops last
            float stopThreshold = 720.0f + (i * 180.0f) + sum_final[i];
            if (sum_angle[i] >= stopThreshold && transition >= 1.0f)
            {
                sum_angle[i] = sum_final[i];
                sum_parked[i] = true;
            }
        }

        if (allParked) summonPhase = 4;
    }

    if (summonPhase == 4)
    {
        // Continuous idle rotation around the Z-axis for the whole group
        for (int i = 0; i < 4; i++)
        {
            sum_angle[i] += dt * 20.0f; // Slow "Ferris Wheel" rotation
            sum_selfAngle[i] += dt * 90.0f; // Constant self-spin on Y
        }
    }


    // --- Clear buffers ---
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f); // dark scene background

    // --- Set up modelview ---
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();

    if (lightOn) drawSun();

    // --- Re-place light in world space after camera ---
    if (lightOn)
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    drawGround();

    // ---- Shadow 
    if (shadowOn)
    {
        GLfloat shadowMat[16];
        buildShadowMatrix(shadowMat, lightPos[0], lightPos[1], lightPos[2]);

        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);

        glPushMatrix();
        glTranslatef(0.0f, 0.01f, 0.0f); // tiny lift to avoid z-fighting with ground
        glMultMatrixf(shadowMat);         // apply squish transform

        int oldTexMode = texMode;
        texMode = 1; // 1. Temporarily disable all texture enabling inside drawCharacter!

        glEnable(GL_LIGHTING);        // 2. Keep lighting ON so materials can be used
        glDisable(GL_COLOR_MATERIAL); // 3. but tell OpenGL to IGNORE all glColor calls!

        // 4. Force the entire model to render using a flat black transparent material
        GLfloat shadowColor[] = { 0.0f, 0.0f, 0.0f, 0.6f };
        GLfloat zeroLight[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, shadowColor);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, zeroLight);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, zeroLight);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); // 5. Stop the shadow from Z-fighting with itself

        isDrawingShadow = true;

        drawCharacter();   // draw character again - squished flat = shadow

        isDrawingShadow = false;

        // ============================================================
        // --- RESTORE NORMAL STATES ---
        // ============================================================
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_COLOR_MATERIAL); // Turn colour tracking back on
        texMode = oldTexMode;        // Restore texture preference

        // Restore default lighting material
        GLfloat defaultMat[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        GLfloat zeroMat[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, defaultMat);

        // removes the shiny glare from the character
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, zeroMat);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, zeroMat);

        glPopMatrix();

        if (lightOn) glEnable(GL_LIGHTING);
    }
    drawColourChangeEffect();
    drawCharacter();
}

// ============================================================
//  Window procedure - keyboard + mouse handling
// ============================================================
// ============================================================
//  Pixel format helper (Defined OUTSIDE the procedure)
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
//  Main Window Procedure
// ============================================================
LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

        // ---- Keyboard Inputs ----
    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            PostQuitMessage(0);
            break;

        case 'O':
            usePersp = false;
            setProjection();
            break;
        case 'P':
            usePersp = true;
            setProjection();
            break;

        case VK_UP:
            armAngle -= 5.0f;
            if (armAngle < -90.0f) armAngle = -90.0f;
            break;
        case VK_DOWN:
            armAngle += 5.0f;
            if (armAngle > 30.0f) armAngle = 30.0f;
            break;

        case 0x31: // '1' - toggle idle
            idleOn = !idleOn;
            break;
        case 0x32: // '2' - trigger attack
            if (!attackOn && summonPhase == 0) {
                attackOn = true;
                attackWindingUp = true;
                attackStabbing = false;
                attackWindUp = 0.0f;
                attackStab = 0.0f;
                attackTimer = 0.0f;
            }
            break;
        case 0x33: // '3' - trigger ULTIMATE
            if (!attackOn && !ultimateAttackOn && summonPhase == 0) {
                ultimateAttackOn = true;
                ultimateTimer = 0.0f;
            }
            break;
        case 'H':
            haloSpinOn = !haloSpinOn;
            break;
        case 'C':
            robeColour = (robeColour + 1) % 4;
            colourChangeEffect = true;
            colourChangeTimer = 0.0f;
            colourChangeFlash = 1.0f;
            break;
        case 'T':
            texMode = (texMode + 1) % 2;
            break;
        case 'X':
            shadowOn = !shadowOn;
            break;
        case 'L':
            lightOn = !lightOn;
            setLighting();
            break;

        case 0x34: // '5' - Summon
            if (!attackOn && !ultimateAttackOn && summonPhase == 0) {
                summonPhase = 1;
                summonArmAngle = 0.0f;
                summonPalmAngle = 0.0f;
                sum_count = 0;
                sum_timer = 0.0f;
                for (int i = 0; i < 4; i++) {
                    sum_active[i] = false;
                    sum_parked[i] = false;
                    sum_angle[i] = 0.0f;
                    sum_radius[i] = 0.0f;
                }
            }
            else {
                summonPhase = 0;
                summonArmAngle = 0.0f;
                summonPalmAngle = 0.0f;
                sum_count = 0;
                for (int i = 0; i < 4; i++) {
                    sum_active[i] = false;
                    sum_parked[i] = false;
                    sum_selfAngle[i] = 0.0f;
                }
            }
            break;

            /* case 'U':
                 if (summonPhase == 1) {
                     summonArmAngle += 1.0f;
                     if (summonArmAngle >= 90.0f) {
                         summonArmAngle = 90.0f;
                         summonPhase = 2;
                     }
                 }
                 break;

             case 'I':
                 if (summonPhase == 2) {
                     summonPalmAngle += 1.0f;
                     if (summonPalmAngle >= 90.0f) {
                         summonPalmAngle = 90.0f;
                         summonPhase = 3;
                         sum_timer = 0.6f;
                     }
                 }
                 break;*/

        case 'R': // Reset
            armAngle = 0.0f;
            torsoAngle = 0.0f;
            palmAngle = 0.0f;
            attackOn = false;
            idleOn = true;
            shadowOn = true;
            camYaw = 30.0f;
            camPitch = 20.0f;
            camDist = 8.0f;
            usePersp = true;
            setProjection();
            break;
        } // End WM_KEYDOWN switch
        break;

        // ---- Mouse Inputs ----
    case WM_LBUTTONDOWN:
        mouseDown = true;
        lastMouseX = LOWORD(lParam);
        lastMouseY = HIWORD(lParam);
        SetCapture(hWnd);
        break;

    case WM_LBUTTONUP:
        mouseDown = false;
        ReleaseCapture();
        break;

    case WM_MOUSEMOVE:
        if (mouseDown) {
            int curX = LOWORD(lParam);
            int curY = HIWORD(lParam);
            int dx = curX - lastMouseX;
            int dy = curY - lastMouseY;

            camYaw += dx * 0.4f;
            camPitch -= dy * 0.3f;

            if (camPitch > 89.0f) camPitch = 89.0f;
            if (camPitch < -10.0f) camPitch = -10.0f;

            lastMouseX = curX;
            lastMouseY = curY;
        }
        break;

    case WM_MOUSEWHEEL:
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        camDist -= delta * 0.005f;
        if (camDist < 2.0f) camDist = 2.0f;
        if (camDist > 20.0f) camDist = 20.0f;
        setProjection();
    }
    break;

    // ---- Window Controls ----
    case WM_SIZE:
        winW = LOWORD(lParam);
        winH = HIWORD(lParam);
        if (winH == 0) winH = 1;
        glViewport(0, 0, winW, winH);
        setProjection();
        break;

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    } // End main message switch

    return 0;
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

    glEnable(GL_NORMALIZE); //To prevent spheres with z-scaled have broken normals

    quad = gluNewQuadric();
    gluQuadricDrawStyle(quad, GLU_FILL);
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    quad = gluNewQuadric();
    gluQuadricDrawStyle(quad, GLU_FILL);
    gluQuadricNormals(quad, GLU_SMOOTH);  // essential for lighting
    gluQuadricTexture(quad, GL_TRUE); //allow textures map onto cylinders and spheres

    // Load BMP textures 
    glEnable(GL_TEXTURE_2D);
    //texLapel = loadBMP("Assets/silk.bmp");
    texRobe = loadBMP("Assets/silk2.bmp");
    texArmour = loadBMP("Assets/armour.bmp");
    texGauntlet = loadBMP("Assets/gauntlet.bmp");
    texApron = loadBMP("Assets/apron.bmp");
    texScale = loadBMP("Assets/scale.bmp");
    texJewelry = loadBMP("Assets/jewelry.bmp");
    texSkin = loadBMP("Assets/skin.bmp");
    texWhiteSword = loadBMP("Assets/whiteSword.bmp");
    texWhiteHandle = loadBMP("Assets/whiteSwordHandle.bmp");
    texRedSword = loadBMP("Assets/redSword.bmp");
    texRedHandle = loadBMP("Assets/redSwordHandle.bmp");
    texBlueSword = loadBMP("Assets/blueSword.bmp");
    texSeaSword = loadBMP("Assets/seaSword.bmp");
    texLightBlueSword = loadBMP("Assets/lightBlueSword.bmp");
    texBlueHandle = loadBMP("Assets/blueSwordHandle.bmp");
    texGreenSword = loadBMP("Assets/greenSword.bmp");
    texGreenHandle = loadBMP("Assets/greenSwordHandle.bmp");
    texDarkGreenSword = loadBMP("Assets/darkGreenSword.bmp");
    texSilverSword = loadBMP("Assets/silverSword.bmp");
    texGoldSword = loadBMP("Assets/goldSword.bmp");

    texPants = loadBMP("Assets/pants.bmp");
    texBoot = loadBMP("Assets/boot.bmp");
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
        bobAngle += 0.155f;
        if (bobAngle >= 360.0f) bobAngle -= 360.0f;

        display();
        SwapBuffers(hdc);
    }

    // Cleanup
    if (texRobe)   glDeleteTextures(1, &texRobe);
    if (texArmour) glDeleteTextures(1, &texArmour);
    glDeleteTextures(1, &texWhiteSword);
    glDeleteTextures(1, &texWhiteHandle);
    glDeleteTextures(1, &texRedSword);
    glDeleteTextures(1, &texRedHandle);
    glDeleteTextures(1, &texGoldSword);
    glDeleteTextures(1, &texBlueSword);
    glDeleteTextures(1, &texSeaSword);
    glDeleteTextures(1, &texBlueHandle);
    glDeleteTextures(1, &texLightBlueSword);
    glDeleteTextures(1, &texGreenSword);
    glDeleteTextures(1, &texDarkGreenSword);
    glDeleteTextures(1, &texSilverSword);
    glDeleteTextures(1, &texGreenHandle);
    glDeleteTextures(1, &texPants);
    glDeleteTextures(1, &texBoot);
    gluDeleteQuadric(quad);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hglrc);
    UnregisterClass(WINDOW_TITLE, wc.hInstance);
    return true;
}
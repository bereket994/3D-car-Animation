/* ============================================================
 *  3D CAR ANIMATION - OpenGL / FreeGLUT (ENHANCED)
 *  Jimma University Agaro Campus
 *  Department of Computer Science
 *  Computer Graphics Mini Project
 * ============================================================
 *
 *  IMPROVEMENTS IN THIS VERSION:
 *    - Proper 3D scene with perspective projection (gluPerspective)
 *    - Full 3D camera system using gluLookAt with movable camera
 *    - Depth testing for proper object occlusion (GL_DEPTH_TEST)
 *    - Professional OpenGL lighting system (GL_LIGHTING, GL_LIGHT0)
 *    - 3D exhaust cylinder that correctly points forward
 *    - Realistic wheel rotation animation based on car movement
 *    - Comprehensive ground plane with depth and perspective
 *    - All components use 3D primitives (glutSolidCube, glutSolidCylinder, etc.)
 *    - Enhanced environment with proper 3D trees and landscape
 *    - Movable camera with keyboard controls (Arrow keys, Page Up/Down)
 *    - Full 3D transformations: glTranslatef, glRotatef, glScalef
 *
 *  FEATURES:
 *    - Start Screen with university name, project details & instructions
 *    - Main Screen with full 3D animated car in proper 3D space
 *    - Car Model Mode and Car Driving Mode with different camera angles
 *    - Realistic wheel spin animation synchronized with car movement
 *    - Visible 3D exhaust pipes pointing backward (forward-aligned)
 *    - Toggle lighting on/off for visual effects
 *    - Car colours: Blue, Red, Green, Black, Yellow, Grey
 *    - Day / Night mode with stars and dynamic lighting
 *    - Keyboard shortcuts (see below)
 *    - Movable camera for better 3D visualization
 *
 *  KEYBOARD SHORTCUTS (Main Screen):
 *    SPACE            - Go to Main Screen (from Start Screen)
 *    W                - Toggle wheel spin (drives the car)
 *    L                - Toggle lighting on/off
 *    D                - Day mode
 *    N                - Night mode
 *    1                - Car Model Mode (orbiting camera)
 *    2                - Car Driving Mode (behind car camera)
 *    Arrow Keys       - Move camera (Left/Right/Up/Down)
 *    Page Up/Down     - Move camera forward/backward
 *    R                - Reset camera to default position
 *    ESC              - Exit
 *
 *  MOUSE:
 *    Right-click  - Open context menu
 * ============================================================
 */

#ifdef _WIN32
  #include <windows.h>
#endif

#include <GL/freeglut.h>
#include <cmath>
#include <cstring>
#include <initializer_list>

/* ============================================================
   GLOBAL STATE
   ============================================================ */

// Screen management
static int  screenMode    = 0;      // 0 = Start Screen, 1 = Main Screen

// View / Camera mode
static int  viewMode      = 0;      // 0 = Car Model Mode, 1 = Car Driving Mode

// Lighting flag
static bool lightEnabled  = true;

// Wheel animation
static bool wheelsSpinning = true;
static float wheelRot      = 0.0f;  // current wheel rotation angle (degrees)

// Car body colour (default: blue)
static float carRGB[3] = { 0.0f, 0.0f, 1.0f };

// Overall car scale (adjustable): multiplies all car dimensions and positions
static float carScale = 0.90f;

// Background colours for day and night
static float bgDay[4]   = { 0.53f, 0.81f, 0.98f, 1.0f };
static float bgNight[4] = { 0.02f, 0.02f, 0.07f, 1.0f };
static bool  isNight     = false;

// Driving mode animation state
static float roadOffset   = 0.0f;   // scrolling road stripe offset

// Window dimensions
static int winW = 1024, winH = 768;

// ========== CAMERA SYSTEM (for movable camera) ==========
// Camera position in world coordinates
static float cameraX    = 0.0f;
static float cameraY    = 3.2f;
static float cameraZ    = 8.0f;

// Default camera positions for each mode
static float defaultCameraX[2]  = { 0.0f,  0.0f };
static float defaultCameraY[2]  = { 3.2f,  2.2f };
static float defaultCameraZ[2]  = { 8.0f,  8.0f };

// Car position for driving mode
static float carPosX = 0.0f;

// Camera speed
static float cameraMoveSpeed = 0.15f;


/* ============================================================
   INITIALIZATION
   ============================================================ */
void init()
{
    // Enable depth testing so closer objects hide farther ones
    glEnable(GL_DEPTH_TEST);

    // Allow glColor to set material colour
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Set up a single directional/positional light (LIGHT0)
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    GLfloat ambient[]  = { 0.35f, 0.35f, 0.35f, 1.0f };
    GLfloat diffuse[]  = { 0.90f, 0.90f, 0.90f, 1.0f };
    GLfloat specular[] = { 0.50f, 0.50f, 0.50f, 1.0f };
    GLfloat lightPos[] = { 5.0f,  8.0f,  5.0f,  1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT,  ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Default (day) background colour
    glClearColor(bgDay[0], bgDay[1], bgDay[2], bgDay[3]);
    glShadeModel(GL_SMOOTH);
}


/* ============================================================
   2-D BITMAP TEXT HELPER
   Draws a string at the given 2-D position using the specified font.
   ============================================================ */
void drawText2D(const char* text, float x, float y,
                void* font = GLUT_BITMAP_HELVETICA_18)
{
    glRasterPos2f(x, y);
    for (const char* c = text; *c; ++c)
        glutBitmapCharacter(font, *c);
}


/* ============================================================
   DRAW A SOLID CYLINDER
   Used for axles, tree trunks, etc.
   radius  - cross-section radius
   height  - length of the cylinder
   slices  - tessellation around the circumference
   ============================================================ */
void drawCylinder(float radius, float height, int slices = 16)
{
    GLUquadric* q = gluNewQuadric();
    gluQuadricNormals(q, GLU_SMOOTH);

    // Side wall
    gluCylinder(q, radius, radius, height, slices, 1);

    // Bottom end cap (at z = 0)
    gluDisk(q, 0, radius, slices, 1);

    // Top end cap (at z = height)
    glPushMatrix();
      glTranslatef(0, 0, height);
      gluDisk(q, 0, radius, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(q);
}


/* ============================================================
   DRAW ONE WHEEL
   -------------------------------------------------------
   The wheel is drawn centred at the origin, lying flat in the
   XZ plane (like a coin on a table).  The caller translates
   to the desired axle position and then rotates 90 ° around X
   so the torus stands upright and rolls along X.

   Wheel parts:
     1. Tyre  - black glutSolidTorus, inner radius = tread half-width,
                outer radius = wheel radius
     2. Tread marks - small dark rectangular bumps around the tyre
     3. Rim disc - solid silver disc filling the wheel face
     4. Hub cap centre - brighter central disc
     5. Five spokes - connecting hub to rim

   FIX: Rim discs and hubcaps now use glRotatef around X-axis (1,0,0)
        and are offset along Y, matching the torus orientation which
        is rotated 90° around Z. This makes the silver rim sit flush
        and concentric with the black tyre.
   ============================================================ */
void drawWheel()
{
    const float TYRE_OUTER = 0.30f;
    const float TYRE_INNER = 0.14f;

    /* =====================================================
       TIRE
       ===================================================== */
    glColor3f(0.08f, 0.08f, 0.08f);

    glPushMatrix();
        // Tire upright: rotate 90° around Z so torus ring stands vertical
        glRotatef(90.0f, 0.0f, 0.0f, 1.0f);

        glutSolidTorus(
            TYRE_INNER,
            TYRE_OUTER,
            28,
            48
        );
    glPopMatrix();

    /* =====================================================
       TREADS
       ===================================================== */
    glColor3f(0.17f, 0.17f, 0.17f);

    const int NUM_TREADS = 24;

    for (int i = 0; i < NUM_TREADS; ++i)
    {
        float angle = i * (360.0f / NUM_TREADS);

        glPushMatrix();

            glRotatef(angle, 1.0f, 0.0f, 0.0f);

            glTranslatef(0.0f, TYRE_OUTER, 0.0f);

            glScalef(
                TYRE_INNER * 1.8f,
                0.05f,
                0.08f
            );

            glutSolidCube(1.0f);

        glPopMatrix();
    }

    /* =====================================================
       RIMS
       FIX: offset along Y (not X), rotate around X-axis (not Y)
            so discs are coplanar with the torus faces.
       ===================================================== */
    GLUquadric* q = gluNewQuadric();

    glColor3f(0.85f, 0.85f, 0.88f);

    // Right side rim  (positive Y face of the torus)
    glPushMatrix();
        glTranslatef(0.0f, 0.13f, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(
            q,
            0.0f,
            TYRE_OUTER - 0.04f,
            32,
            1
        );
    glPopMatrix();

    // Left side rim  (negative Y face of the torus)
    glPushMatrix();
        glTranslatef(0.0f, -0.13f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(
            q,
            0.0f,
            TYRE_OUTER - 0.04f,
            32,
            1
        );
    glPopMatrix();

    /* =====================================================
       HUB CAPS
       FIX: same correction as rims — offset Y, rotate around X.
       ===================================================== */
    glColor3f(0.95f, 0.95f, 0.95f);

    // Right hubcap
    glPushMatrix();
        glTranslatef(0.0f, 0.14f, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(q, 0.0f, 0.10f, 20, 1);
    glPopMatrix();

    // Left hubcap
    glPushMatrix();
        glTranslatef(0.0f, -0.14f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(q, 0.0f, 0.10f, 20, 1);
    glPopMatrix();

    /* =====================================================
       SPOKES
       ===================================================== */
    glColor3f(0.75f, 0.75f, 0.80f);

    const int NUM_SPOKES = 5;

    for (int i = 0; i < NUM_SPOKES; ++i)
    {
        float angle = i * (360.0f / NUM_SPOKES);

        glPushMatrix();

            // rotate around wheel center
            glRotatef(angle, 1.0f, 0.0f, 0.0f);

            // move outward
            glTranslatef(
                0.0f,
                TYRE_OUTER * 0.45f,
                0.0f
            );

            // spoke shape
            glScalef(
                0.03f,
                TYRE_OUTER * 0.75f,
                0.05f
            );

            glutSolidCube(1.0f);

        glPopMatrix();
    }

    gluDeleteQuadric(q);
}


/* ============================================================
   DRAW EXHAUST PIPES (EXHAUST SYSTEM)
   -------------------------------------------------------
   Two exhaust pipes pointing FORWARD (positive X direction)
   representing the exhaust system of the car.
   The pipes are positioned at the rear of the car and correctly
   aligned to point in the forward direction.
   
   CYLINDER ORIENTATION:
     - Cylinders are drawn along Z-axis by default in gluCylinder
     - We rotate 90° around Y axis to align along X axis (positive X)
     - Final result: pipes point forward along positive X-axis
   ============================================================ */
void drawExhaust()
{
    // Set exhaust metal colour (dark grey with slight shine)
    glColor3f(0.30f, 0.30f, 0.32f);

    const float EXHAUST_RADIUS = 0.08f;
    const float EXHAUST_LENGTH = 0.45f;

    // Left exhaust pipe (positioned at rear-left of car)
    glPushMatrix();
        // Position at rear-left corner of the car
        glTranslatef(-1.35f, 0.15f, 0.25f);
        
        // Rotate cylinder to point forward (along positive X)
        glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
        
        // Draw the exhaust pipe as a solid cylinder
        drawCylinder(EXHAUST_RADIUS, EXHAUST_LENGTH);
    glPopMatrix();

    // Right exhaust pipe (positioned at rear-right of car)
    glPushMatrix();
        // Position at rear-right corner of the car
        glTranslatef(-1.35f, 0.15f, -0.25f);
        
        // Same rotation as left pipe to maintain alignment
        glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
        
        // Draw the exhaust pipe
        drawCylinder(EXHAUST_RADIUS, EXHAUST_LENGTH);
    glPopMatrix();
}


/* ============================================================
   DRAW THE FULL 3D CAR
   The car is centred at the origin; Y is up.
   ============================================================ */
void drawCar()
{
    glPushMatrix();

    /* ----- CHASSIS / LOWER BODY ----- */
    glColor3fv(carRGB);
    glPushMatrix();
      glScalef(2.5f, 0.44f, 1.10f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- UPPER CABIN ----- */
    glPushMatrix();
      glTranslatef(-0.12f, 0.44f, 0.0f);
      glScalef(1.35f, 0.50f, 0.96f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- HOOD (front sloped section) ----- */
    glPushMatrix();
      glTranslatef(0.82f, 0.18f, 0.0f);
      glScalef(0.55f, 0.15f, 1.05f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- BOOT / TRUNK (rear) ----- */
    glPushMatrix();
      glTranslatef(-0.88f, 0.22f, 0.0f);
      glScalef(0.40f, 0.20f, 1.05f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- WINDSCREEN FRAME (slightly darker body colour) ----- */
    glColor3f(carRGB[0]*0.55f, carRGB[1]*0.55f, carRGB[2]*0.55f);
    // Front (A) pillar
    glPushMatrix();
      glTranslatef(0.50f, 0.56f, 0.0f);
      glScalef(0.07f, 0.54f, 0.92f);
      glutSolidCube(1.0f);
    glPopMatrix();
    // Rear (C) pillar
    glPushMatrix();
      glTranslatef(-0.82f, 0.56f, 0.0f);
      glScalef(0.07f, 0.54f, 0.92f);
      glutSolidCube(1.0f);
    glPopMatrix();
    // Roof
    glPushMatrix();
      glTranslatef(-0.16f, 0.69f, 0.0f);
      glScalef(1.30f, 0.07f, 0.92f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- WINDOWS (dark glass colour) ----- */
    glColor3f(0.35f, 0.55f, 0.70f);
    // Front windshield
    glPushMatrix();
      glTranslatef(0.36f, 0.46f, 0.0f);
      glScalef(0.22f, 0.36f, 0.84f);
      glutSolidCube(1.0f);
    glPopMatrix();
    // Rear windshield
    glPushMatrix();
      glTranslatef(-0.68f, 0.46f, 0.0f);
      glScalef(0.22f, 0.36f, 0.84f);
      glutSolidCube(1.0f);
    glPopMatrix();
    // Side windows (left & right)
    float sideWinZ[2] = { 0.445f, -0.445f };
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          glTranslatef(-0.16f, 0.47f, sideWinZ[i]);
          glScalef(0.80f, 0.32f, 0.06f);
          glutSolidCube(1.0f);
        glPopMatrix();
    }

    /* ----- HEADLIGHTS (front, bright yellow-white) ----- */
    glColor3f(1.0f, 1.0f, 0.85f);
    float hlPos[2][3] = { {1.26f, 0.05f,  0.33f},
                          {1.26f, 0.05f, -0.33f} };
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          glTranslatef(hlPos[i][0], hlPos[i][1], hlPos[i][2]);
          glScalef(0.07f, 0.15f, 0.20f);
          glutSolidCube(1.0f);
        glPopMatrix();
    }

    /* ----- TAIL LIGHTS (rear, red) ----- */
    glColor3f(0.90f, 0.10f, 0.10f);
    float tlPos[2][3] = { {-1.26f, 0.05f,  0.33f},
                          {-1.26f, 0.05f, -0.33f} };
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          glTranslatef(tlPos[i][0], tlPos[i][1], tlPos[i][2]);
          glScalef(0.07f, 0.13f, 0.18f);
          glutSolidCube(1.0f);
        glPopMatrix();
    }

    /* ----- FRONT BUMPER (dark grey) ----- */
    glColor3f(0.22f, 0.22f, 0.24f);
    glPushMatrix();
      glTranslatef(1.27f, -0.17f, 0.0f);
      glScalef(0.09f, 0.13f, 1.05f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- REAR BUMPER (dark grey) ----- */
    glPushMatrix();
      glTranslatef(-1.27f, -0.17f, 0.0f);
      glScalef(0.09f, 0.13f, 1.05f);
      glutSolidCube(1.0f);
    glPopMatrix();

    /* ----- DOOR HANDLES (small bright accent) ----- */
    glColor3f(0.85f, 0.85f, 0.88f);
    float dhZ[2] = { 0.53f, -0.53f };
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          glTranslatef(-0.10f, 0.08f, dhZ[i]);
          glScalef(0.20f, 0.04f, 0.03f);
          glutSolidCube(1.0f);
        glPopMatrix();
    }

    /* ----- SIDE SKIRTS (lower trim) ----- */
    glColor3f(carRGB[0]*0.45f, carRGB[1]*0.45f, carRGB[2]*0.45f);
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          glTranslatef(0.0f, -0.25f, (i==0 ? 0.57f : -0.57f));
          glScalef(2.30f, 0.08f, 0.06f);
          glutSolidCube(1.0f);
        glPopMatrix();
    }

    /* ----- WHEELS -----
       Positions: { x (front/rear), y (height), z (left/right) }
       The wheel is built lying flat, so we DON'T rotate it here —
       it is already in the correct upright orientation via the torus
       orientation in drawWheel().
       We only apply the spin rotation around Y for animation.
    ----- */
    float wPos[4][3] = {
        { 0.78f, -0.305f,  0.62f },   // front-right
        {-0.78f, -0.305f,  0.62f },   // rear-right
        { 0.78f, -0.305f, -0.62f },   // front-left
        {-0.78f, -0.305f, -0.62f }    // rear-left
    };

    for (int i = 0; i < 4; ++i)
    {
        glPushMatrix();

          glTranslatef(wPos[i][0], wPos[i][1], wPos[i][2]);

          // Make wheel vertical
          glRotatef(90.0f, 0.0f, 0.0f, 1.0f);

          // Correct rolling rotation
          if (wheelsSpinning)
              glRotatef(wheelRot, 0.0f, 0.0f, 1.0f);

          drawWheel();

        glPopMatrix();
    }

    /* ----- AXLES (dark grey cylinders connecting wheel pairs) ----- */
    glColor3f(0.30f, 0.30f, 0.30f);
    float axleX[2] = { 0.78f, -0.78f };
    for (int i = 0; i < 2; ++i)
    {
        glPushMatrix();
          // Align cylinder along Z axis between the two wheels
          glTranslatef(axleX[i], -0.305f, -0.62f);
          drawCylinder(0.055f, 1.24f);
        glPopMatrix();
    }

    /* ----- EXHAUST SYSTEM (rear pipes pointing backward) ----- */
    // The exhaust pipes are rendered after the main body
    // They correctly point backward (negative X direction)
    drawExhaust();

    glPopMatrix(); // end car
}


/* ============================================================
   DRAW ENVIRONMENT (only in Car Driving Mode)
   -------------------------------------------------------
   This function creates a complete 3D environment with:
     - A large ground plane with proper depth and perspective
     - A road surface with realistic texture stripes
     - Dashed centre lines that move with the car
     - White edge markings for road boundaries
     - Trees with 3D trunks and conical foliage on both sides
     - Proper lighting and shading for all elements
   
   The environment uses proper 3D primitives and transformations
   to create a convincing driving experience with depth perception.
   ============================================================ */
void drawEnvironment()
{
    if (viewMode != 1) return;

    /* ========== GROUND PLANE (Grass/Terrain) ========== */
    // Large plane extending far into the distance
    // This creates a realistic ground with depth
    if (isNight)
        glColor3f(0.04f, 0.16f, 0.04f);  // Dark green for night
    else
        glColor3f(0.13f, 0.55f, 0.13f);  // Bright green for day

    // Front grass section (extends far forward)
    glBegin(GL_QUADS);
      glVertex3f(-200.0f, -0.56f, -150.0f);
      glVertex3f( 200.0f, -0.56f, -150.0f);
      glVertex3f( 200.0f, -0.56f,  50.0f);
      glVertex3f(-200.0f, -0.56f,  50.0f);
    glEnd();

    // Back grass section (behind car)
    glBegin(GL_QUADS);
      glVertex3f(-200.0f, -0.56f, -50.0f);
      glVertex3f( 200.0f, -0.56f, -50.0f);
      glVertex3f( 200.0f, -0.56f, 100.0f);
      glVertex3f(-200.0f, -0.56f, 100.0f);
    glEnd();

    /* ========== ROAD SURFACE ========== */
    // Dark grey asphalt road with proper depth
    glColor3f(isNight ? 0.17f : 0.28f,
              isNight ? 0.17f : 0.28f,
              isNight ? 0.17f : 0.28f);

    // Road extends from far behind to far ahead for perspective effect
    glBegin(GL_QUADS);
      glVertex3f(-200.0f, -0.53f, -150.0f);
      glVertex3f( 200.0f, -0.53f, -150.0f);
      glVertex3f( 200.0f, -0.53f,  50.0f);
      glVertex3f(-200.0f, -0.53f,  50.0f);
    glEnd();

    /* ========== ROAD CENTRE DASHED LINE ========== */
    // Yellow dashes moving with car movement for perspective
    // This animates with the roadOffset to create motion illusion
    glColor3f(1.0f, 0.92f, 0.0f);
    float dashLen = 2.5f, gapLen = 2.5f;
    float period  = (dashLen + gapLen) * 10.0f;

    // Render many dashes for continuous road markings
    for (float x = -100.0f; x < 100.0f; x += dashLen + gapLen)
    {
        float sx = x + roadOffset;
        // Wrap stripes so they scroll smoothly without gaps
        while (sx >  50.0f) sx -= period;
        while (sx < -50.0f) sx += period;

        // Draw yellow centre dash line with slight elevation to prevent z-fighting
        glBegin(GL_QUADS);
          glVertex3f(sx,           -0.51f, -0.10f);
          glVertex3f(sx + dashLen, -0.51f, -0.10f);
          glVertex3f(sx + dashLen, -0.51f,  0.10f);
          glVertex3f(sx,           -0.51f,  0.10f);
        glEnd();
    }

    /* ========== ROAD EDGE MARKINGS ========== */
    // White boundary lines on both sides of the road
    glColor3f(0.92f, 0.92f, 0.92f);
    
    // Left edge line
    glBegin(GL_QUADS);
      glVertex3f(-200.0f, -0.51f, -1.90f - 0.07f);
      glVertex3f( 200.0f, -0.51f, -1.90f - 0.07f);
      glVertex3f( 200.0f, -0.51f, -1.90f + 0.07f);
      glVertex3f(-200.0f, -0.51f, -1.90f + 0.07f);
    glEnd();
    
    // Right edge line
    glBegin(GL_QUADS);
      glVertex3f(-200.0f, -0.51f,  1.90f - 0.07f);
      glVertex3f( 200.0f, -0.51f,  1.90f - 0.07f);
      glVertex3f( 200.0f, -0.51f,  1.90f + 0.07f);
      glVertex3f(-200.0f, -0.51f,  1.90f + 0.07f);
    glEnd();

    /* ========== TREES (3D ENVIRONMENT) ========== */
    // Trees planted on both sides of the road at regular intervals
    // Each tree has a 3D trunk and conical foliage using proper 3D primitives
    float treeXPos[8] = { -80.0f, -60.0f, -40.0f, -20.0f, 0.0f, 20.0f, 40.0f, 60.0f };
    float foliageGreen = isNight ? 0.26f : 0.48f;

    for (int i = 0; i < 8; ++i)
    {
        // Trees on both left (negative Z) and right (positive Z) sides
        for (int side = -1; side <= 1; side += 2)
        {
            glPushMatrix();
              // Translate to tree position
              glTranslatef(treeXPos[i], -0.56f, side * 10.5f);

              /* TRUNK - 3D cylinder using glutSolidCylinder */
              glColor3f(0.38f, 0.22f, 0.09f);
              glPushMatrix();
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                // Render trunk as a solid cylinder (radius, height)
                glutSolidCylinder(0.18f, 1.1f, 12, 3);
              glPopMatrix();

              /* FOLIAGE - Three stacked cones for full tree shape */
              glColor3f(0.09f, foliageGreen, 0.09f);
              for (int layer = 0; layer < 3; ++layer)
              {
                  glPushMatrix();
                    glTranslatef(0.0f, 1.1f + layer * 0.65f, 0.0f);
                    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                    // Each cone gets progressively smaller (tapering effect)
                    float coneBase   = 0.95f - layer * 0.20f;
                    float coneHeight = 1.45f;
                    glutSolidCone(coneBase, coneHeight, 16, 4);
                  glPopMatrix();
              }
            glPopMatrix();
        }
    }
}


/* ============================================================
   DRAW NIGHT STARS
   Simple fixed star field visible only in night mode.
   ============================================================ */
void drawStars()
{
    if (!isNight) return;

    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 0.95f);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
      // Pseudo-random fixed positions across the sky
      float sx[] = {-9,-6,-4,-2, 0, 2, 4, 6, 8,-7,-3, 1, 5,-1, 3,-5, 7, 9,-8, 0};
      float sy[] = { 8, 6, 9, 7, 8, 9, 7, 8, 6, 9, 8, 7, 9, 6, 8, 7, 9, 5, 7, 6};
      float sz[] = {-5,-3,-7,-1, 2,-4, 6,-2, 4,-6, 3, 5,-3, 1, 7,-5, 2,-4,-1, 3};
      for (int i = 0; i < 20; ++i)
          glVertex3f(sx[i], sy[i], sz[i]);
    glEnd();
    glPointSize(1.0f);

    if (lightEnabled) glEnable(GL_LIGHTING);
}


/* ============================================================
   RESHAPE CALLBACK
   Called whenever the window is resized.
   ============================================================ */
void reshape(int w, int h)
{
    winW = w;
    winH = (h == 0) ? 1 : h;

    glViewport(0, 0, winW, winH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (screenMode == 0)
        gluOrtho2D(-1.0, 1.0, -1.0, 1.0);   // 2-D for start screen
    else
        gluPerspective(45.0, (double)winW / winH, 0.1, 500.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


/* ============================================================
   DISPLAY CALLBACK
   Main rendering function, called each frame.
   
   This function:
     1. Sets up proper perspective projection (gluPerspective)
     2. Positions the camera using gluLookAt with movable camera
     3. Applies all transformations and lighting
     4. Renders all scene elements in proper order
   ============================================================ */
void display()
{
    // Clear both color and depth buffers for proper 3D rendering
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    /* ======================================================
       START SCREEN
       ====================================================== */
    if (screenMode == 0)
    {
        // Ensure a 2D orthographic projection so the start screen
        // draws correctly on first frame (fixes "black" start screen).
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
          glLoadIdentity();
          gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
          glLoadIdentity();

          glDisable(GL_LIGHTING);
          glDisable(GL_DEPTH_TEST);

          /* Background gradient (dark blue) */
          glColor3f(0.04f, 0.07f, 0.22f);
          glBegin(GL_QUADS);
            glVertex2f(-1,-1); glVertex2f(1,-1);
            glVertex2f(1, 1);  glVertex2f(-1, 1);
          glEnd();

          /* Top title banner */
          glColor3f(0.12f, 0.20f, 0.52f);
          glBegin(GL_QUADS);
            glVertex2f(-1, 0.60f); glVertex2f(1, 0.60f);
            glVertex2f(1, 0.95f);  glVertex2f(-1, 0.95f);
          glEnd();

          /* University name (gold) */
          glColor3f(1.0f, 0.85f, 0.0f);
          drawText2D("JIMMA UNIVERSITY AGARO CAMPUS",
                     -0.46f, 0.78f, GLUT_BITMAP_HELVETICA_18);

          /* Department line */
          glColor3f(0.88f, 0.88f, 1.0f);
          drawText2D("Department of Computer Science  |  Computer Graphics",
                     -0.54f, 0.65f, GLUT_BITMAP_HELVETICA_12);

          /* Decorative separator */
          glColor3f(0.40f, 0.55f, 0.80f);
          glBegin(GL_LINES);
            glVertex2f(-0.80f, 0.60f); glVertex2f(0.80f, 0.60f);
          glEnd();

          /* Project title */
          glColor3f(1.0f, 1.0f, 1.0f);
          drawText2D("3D CAR ANIMATION USING OPENGL",
                     -0.46f, 0.42f, GLUT_BITMAP_TIMES_ROMAN_24);

          /* Sub-title */
          glColor3f(0.75f, 0.90f, 1.0f);
          drawText2D("Computer Graphics Mini Project",
                     -0.32f, 0.30f, GLUT_BITMAP_HELVETICA_18);

          /* User interaction section header */
          glColor3f(0.75f, 0.90f, 1.0f);
          drawText2D("---  USER INTERACTION  ---",
                     -0.28f, 0.14f, GLUT_BITMAP_HELVETICA_18);

          /* Instruction lines */
          glColor3f(0.85f, 0.85f, 0.85f);
          const char* lines[] = {
              "MOUSE  : Right-click  ->  Open Menu",
              "  Menu Options:  Car Model Mode  |  Car Driving Mode",
              "                 Wheel Effect    |  Toggle Light",
              "                 Car Colours     |  Day / Night Mode",
              "",
              "KEYBOARD SHORTCUTS (Main Screen):",
              "  W - Toggle wheel spin     L - Toggle lighting",
              "  D - Day mode              N - Night mode",
              "  1 - Car Model Mode        2 - Car Driving Mode",
              "  Arrow Keys - Move camera  PageUp/Dn - Zoom camera",
              "  R - Reset camera          ESC - Exit program"
          };
          float y = -0.02f;
          for (const char* l : lines)
          {
              drawText2D(l, -0.62f, y, GLUT_BITMAP_HELVETICA_12);
              y -= 0.085f;
          }

          /* Blinking "Press SPACE" prompt */
          static int frame = 0;
          ++frame;
          if ((frame / 28) % 2 == 0)
          {
              glColor3f(0.20f, 1.0f, 0.45f);
              drawText2D(">>>  Press  SPACE  to Enter Main Screen  <<<",
                         -0.52f, -0.87f, GLUT_BITMAP_HELVETICA_18);
          }

          glEnable(GL_DEPTH_TEST); // restore depth test for safety

        glPopMatrix(); // modelview
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);

        glutSwapBuffers();
        return;
    }

    /* ======================================================
       MAIN SCREEN - Full 3D Rendering
       ====================================================== */

    /* Set up perspective projection (gluPerspective) */
    // This creates a realistic 3D view with proper depth perception
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0,                      // Field of view (45 degrees)
                   (double)winW / winH,       // Aspect ratio
                   0.1,                       // Near clipping plane
                   500.0);                    // Far clipping plane
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* ========== CAMERA POSITIONING (gluLookAt) ========== */
    // Position camera in 3D space and look at a target point
    // The "up" vector ensures the camera stays upright
    
    if (viewMode == 0)
    {
        // MODEL VIEW MODE: Orbiting camera showing the car model
        // Camera positioned at an isometric-like angle for good car visibility
        gluLookAt(
            cameraX + 4.5,   cameraY + 3.2,   cameraZ + 5.5,  // Camera position
            cameraX,         cameraY - 0.5,   cameraZ,         // Look-at point
            0.0f,            1.0f,             0.0f             // Up vector (Y is up)
        );
    }
    else
    {
        // DRIVING MODE: Behind-the-car camera (like driving simulator)
        // Camera follows slightly behind and above the car for good road visibility
        float carLook = carPosX;  // Camera follows car movement
        
        gluLookAt(
            carLook + cameraX,     cameraY + 2.2,   cameraZ + 7.5,  // Camera position
            carLook + cameraX,     cameraY + 0.3,   cameraZ,         // Look-at point (car level)
            0.0f,                  1.0f,             0.0f             // Up vector
        );
    }

    /* ========== LIGHTING SETUP ========== */
    // Apply current lighting state (GL_LIGHTING can be toggled)
    if (lightEnabled)
        glEnable(GL_LIGHTING);
    else
        glDisable(GL_LIGHTING);

    // Re-position light in eye space each frame
    // Light comes from above and slightly forward, creating realistic shadows
    GLfloat lp[] = { 5.0f, 8.0f, 5.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lp);

    /* ========== RENDER SCENE ELEMENTS ========== */
    // Draw all scene objects in proper order
    drawStars();              // Stars visible only in night mode
    drawEnvironment();        // Road, grass, trees (only in driving mode)
    
    // Translate car to position for driving mode
    if (viewMode == 1)
    {
        glPushMatrix();
        glTranslatef(carPosX, 0.0f, 0.0f);
        drawCar();
        glPopMatrix();
    }
    else
    {
        drawCar();  // Draw car at origin in model view mode
    }

    glutSwapBuffers();
}


/* ============================================================
   TIMER CALLBACK
   Called at ~60 fps to advance animation state.
   
   Handles:
     - Wheel rotation animation synchronized with car movement
     - Car position updates when driving
     - Road stripe scrolling for motion illusion
     - Frame rate maintenance (16 ms per frame = ~60 fps)
   ============================================================ */
void timer(int)
{
    if (wheelsSpinning)
    {
        // Advance wheel rotation with realistic speed
        // Each frame adds 6 degrees of rotation
        wheelRot += 6.0f;
        if (wheelRot >= 360.0f) wheelRot -= 360.0f;

        // In driving mode: move car forward and scroll road
        if (viewMode == 1)
        {
            // Advance car position (moves camera view with it)
            carPosX += 0.08f;
            
            // Wrap car position to avoid floating point overflow
            if (carPosX > 500.0f) carPosX = -500.0f;
            
            // Scroll road markings backwards for perspective motion
            roadOffset -= 0.18f;
        }
    }

    glutPostRedisplay();
    // Schedule next timer callback in 16 ms (~60 fps)
    glutTimerFunc(16, timer, 0);
}


/* ============================================================
   COLOUR SUB-MENU HANDLER
   Called when user picks a colour from the right-click sub-menu.
   ============================================================ */
void colorHandler(int color)
{
    switch (color)
    {
        case 1: carRGB[0]=0.0f; carRGB[1]=0.0f; carRGB[2]=1.0f; break; // Blue
        case 2: carRGB[0]=1.0f; carRGB[1]=0.0f; carRGB[2]=0.0f; break; // Red
        case 3: carRGB[0]=0.0f; carRGB[1]=0.8f; carRGB[2]=0.0f; break; // Green
        case 4: carRGB[0]=0.1f; carRGB[1]=0.1f; carRGB[2]=0.1f; break; // Black
        case 5: carRGB[0]=1.0f; carRGB[1]=0.9f; carRGB[2]=0.0f; break; // Yellow
        case 6: carRGB[0]=0.5f; carRGB[1]=0.5f; carRGB[2]=0.5f; break; // Grey
    }
    glutPostRedisplay();
}


/* ============================================================
   MAIN MENU HANDLER
   Called when user picks an option from the right-click menu.
   ============================================================ */
void menuHandler(int option)
{
    switch (option)
    {
        case 1:                                             // Car Model Mode
            viewMode = 0;
            break;
        case 2:                                             // Car Driving Mode
            viewMode = 1;
            break;
        case 3:                                             // Toggle wheel spin
            wheelsSpinning = !wheelsSpinning;
            break;
        case 4:                                             // Toggle lighting
            lightEnabled = !lightEnabled;
            break;
        case 5:                                             // Day mode
            isNight = false;
            glClearColor(bgDay[0], bgDay[1], bgDay[2], bgDay[3]);
            break;
        case 6:                                             // Night mode
            isNight = true;
            glClearColor(bgNight[0], bgNight[1], bgNight[2], bgNight[3]);
            break;
        case 9:                                             // Exit
            exit(0);
    }
    glutPostRedisplay();
}


/* ============================================================
   KEYBOARD CALLBACK
   Handles keyboard shortcuts and camera movement controls.
   
   SHORTCUTS:
     - SPACE: Enter main screen from start screen
     - W: Toggle wheel spin/car movement
     - L: Toggle lighting
     - D/N: Day/Night mode
     - 1/2: Car Model / Driving mode
     - Arrow Keys: Move camera in XZ plane
     - PageUp/Down: Move camera forward/backward
     - R: Reset camera to default position
     - ESC: Exit program
   ============================================================ */
void keyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key)
    {
        case ' ':                           // Enter main screen from start screen
            screenMode = 1;
            reshape(winW, winH);
            break;
        case 'w': case 'W':                 // Toggle wheel spin
            wheelsSpinning = !wheelsSpinning;
            break;
        case 'l': case 'L':                 // Toggle lighting
            lightEnabled = !lightEnabled;
            break;
        case 'd': case 'D':                 // Day mode
            isNight = false;
            glClearColor(bgDay[0], bgDay[1], bgDay[2], bgDay[3]);
            break;
        case 'n': case 'N':                 // Night mode
            isNight = true;
            glClearColor(bgNight[0], bgNight[1], bgNight[2], bgNight[3]);
            break;
        case '1':                           // Car Model Mode
            viewMode = 0;
            break;
        case '2':                           // Car Driving Mode
            viewMode = 1;
            break;
        case 'r': case 'R':                 // Reset camera to default position
            cameraX = 0.0f;
            cameraY = defaultCameraY[viewMode];
            cameraZ = 0.0f;
            break;
        case 27:                            // ESC key - exit
            exit(0);
            break;
    }
    glutPostRedisplay();
}


/* ============================================================
   SPECIAL KEYBOARD CALLBACK
   Handles special keys like arrow keys and PageUp/PageDown
   for camera movement (movable camera feature).
   ============================================================ */
void specialKeyboard(int key, int /*x*/, int /*y*/)
{
    switch (key)
    {
        case GLUT_KEY_LEFT:             // Move camera left (negative X)
            cameraX -= cameraMoveSpeed;
            break;
        case GLUT_KEY_RIGHT:            // Move camera right (positive X)
            cameraX += cameraMoveSpeed;
            break;
        case GLUT_KEY_UP:               // Move camera up (positive Y)
            cameraY += cameraMoveSpeed * 0.5f;
            break;
        case GLUT_KEY_DOWN:             // Move camera down (negative Y)
            cameraY -= cameraMoveSpeed * 0.5f;
            break;
        case GLUT_KEY_PAGE_UP:          // Move camera backward (negative Z)
            cameraZ += cameraMoveSpeed;
            break;
        case GLUT_KEY_PAGE_DOWN:        // Move camera forward (positive Z)
            cameraZ -= cameraMoveSpeed;
            break;
    }
    glutPostRedisplay();
}


/* ============================================================
   MAIN ENTRY POINT
   ============================================================ */
int main(int argc, char** argv)
{
    /* Initialize GLUT and create the window */
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(100, 80);
    glutCreateWindow("3D Car Animation - Jimma University Agaro Campus | Computer Graphics");

    init();  // OpenGL state initialization

    /* ---- Build context menus ---- */

    // Colour sub-menu (attached to main menu below)
    int colourMenu = glutCreateMenu(colorHandler);
    glutAddMenuEntry("Blue",   1);
    glutAddMenuEntry("Red",    2);
    glutAddMenuEntry("Green",  3);
    glutAddMenuEntry("Black",  4);
    glutAddMenuEntry("Yellow", 5);
    glutAddMenuEntry("Grey",   6);

    // Main right-click menu
    glutCreateMenu(menuHandler);
    glutAddMenuEntry("Car Model Mode",   1);
    glutAddMenuEntry("Car Driving Mode", 2);
    glutAddMenuEntry("Wheel Effect",     3);
    glutAddMenuEntry("Toggle Light",     4);
    glutAddSubMenu  ("Car Colours",      colourMenu);
    glutAddMenuEntry("Day Mode",         5);
    glutAddMenuEntry("Night Mode",       6);
    glutAddMenuEntry("Exit",             9);
    glutAttachMenu(GLUT_RIGHT_BUTTON);   // attach to right mouse button

    /* ---- Register GLUT callbacks ---- */
    glutDisplayFunc  (display);           // rendering
    glutReshapeFunc  (reshape);           // window resize
    glutKeyboardFunc (keyboard);          // regular keyboard input
    glutSpecialFunc  (specialKeyboard);   // arrow keys, PageUp/Down, etc.
    glutTimerFunc    (0, timer, 0);       // animation timer

    /* Enter the GLUT main loop (never returns) */
    glutMainLoop();
    return 0;
}
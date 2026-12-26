// ---------------------------------------------------------------
// render.cpp - everything that is drawn on the screen: the pitch,
// the circles, the aim arrow and the score bar.
// No game rules live here.
// ---------------------------------------------------------------

#include <cmath>
#include <cstdio>
#include <GL/glut.h>

const int WINDOW_WIDTH = 1000;
const int WINDOW_HEIGHT = 700;
const float PITCH_WIDTH = 20.0f;
const float PITCH_HEIGHT = 12.0f;
const float GOAL_DEPTH = 1.6f;
const float GOAL_HEIGHT = 5.0f;
const float FIELD_MIN_X = -PITCH_WIDTH / 2.0f - GOAL_DEPTH;
const float FIELD_MAX_X = PITCH_WIDTH / 2.0f + GOAL_DEPTH;
const float FIELD_MIN_Y = -PITCH_HEIGHT / 2.0f;
const float FIELD_MAX_Y = PITCH_HEIGHT / 2.0f;
const int DISCS_PER_PLAYER = 5;
const float BALL_RADIUS = 0.45f;
const float MAX_DRAG = 3.0f;
const float ARROW_PULSE_SPEED = 0.006f;
const int MAX_NAME_LENGTH = 12;

struct Circle {
    float x, y;
    float vx, vy;
    float radius;
    float mass;
    int owner;
};

struct Game {
    Circle discs[DISCS_PER_PLAYER * 2];
    Circle ball;
    int score[2];
    int currentPlayer;
    bool ballInGoal;
    bool shotTaken;
    int nextPlayer;
    int goalResetTicks;
    int draggedDisc;
    float dragX, dragY;
};

struct Setup {
    char name[2][MAX_NAME_LENGTH + 1];
    int flag[2];
};

struct Rect { float x, y, width, height; };

GLuint grassTexture();
GLuint flagTexture(int index);
GLuint ballTexture();
void beginDiscLighting();
void beginBallLighting();
void endCircleLighting();
float arrowPulse();
float distanceBetween(float x1, float y1, float x2, float y2);

// The visible part of the world, in world units. It is worked out in
// setWorldView() and used to convert mouse positions.
static float viewLeft = 0.0f;
static float viewRight = 0.0f;
static float viewBottom = 0.0f;
static float viewTop = 0.0f;
static int   windowWidthPixels = WINDOW_WIDTH;
static int   windowHeightPixels = WINDOW_HEIGHT;

// Small margin around the pitch, plus room for the score bar on top.
static const float VIEW_MARGIN = 0.4f;
static const float SCORE_BAR_HEIGHT = 2.0f;

// ---------------------------------------------------------------
// Projection and mouse coordinates
// ---------------------------------------------------------------

// Fits the whole field into the window without stretching it (NFR-2).
void setWorldView(int windowWidth, int windowHeight)
{
    if (windowHeight == 0)
        windowHeight = 1;

    windowWidthPixels  = windowWidth;
    windowHeightPixels = windowHeight;

    float worldWidth  = (FIELD_MAX_X - FIELD_MIN_X) + 2.0f * VIEW_MARGIN;
    float worldHeight = (FIELD_MAX_Y - FIELD_MIN_Y) + 2.0f * VIEW_MARGIN
                        + SCORE_BAR_HEIGHT;

    float centreY = (FIELD_MAX_Y + FIELD_MIN_Y) * 0.5f
                    + (SCORE_BAR_HEIGHT - 2.0f * VIEW_MARGIN) * 0.5f;

    float halfWidth  = worldWidth * 0.5f;
    float halfHeight = worldHeight * 0.5f;

    float windowRatio = (float)windowWidth / (float)windowHeight;
    float worldRatio  = worldWidth / worldHeight;

    // Grow the smaller direction so nothing is stretched.
    if (windowRatio > worldRatio)
        halfWidth = halfHeight * windowRatio;
    else
        halfHeight = halfWidth / windowRatio;

    viewLeft   = -halfWidth;
    viewRight  =  halfWidth;
    viewBottom = centreY - halfHeight;
    viewTop    = centreY + halfHeight;

    glViewport(0, 0, windowWidth, windowHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(viewLeft, viewRight, viewBottom, viewTop);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Turns a mouse position (in pixels, y downwards) into world units.
void screenToWorld(int mouseX, int mouseY, float& worldX, float& worldY)
{
    float nx = (float)mouseX / (float)windowWidthPixels;
    float ny = (float)mouseY / (float)windowHeightPixels;

    worldX = viewLeft + nx * (viewRight - viewLeft);
    worldY = viewTop - ny * (viewTop - viewBottom);
}

// ---------------------------------------------------------------
// Text
// ---------------------------------------------------------------

// [NOT COVERED IN COURSE]
// External technique: GLUT bitmap fonts (glutBitmapCharacter,
// glutBitmapWidth). Reason: the course never draws text, but the
// project needs player names, scores and button labels. GLUT already
// belongs to the course toolchain, so this adds no new library.
void drawText(float x, float y, const char* text)
{
    glRasterPos2f(x, y);
    for (const char* p = text; *p != '\0'; p++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}

// Width of a text in world units, used to centre it.
static float textWidth(const char* text)
{
    int pixels = 0;
    for (const char* p = text; *p != '\0'; p++)
        pixels += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, *p);

    float worldPerPixel = (viewRight - viewLeft) / (float)windowWidthPixels;
    return pixels * worldPerPixel;
}

void drawTextCentered(float x, float y, const char* text)
{
    drawText(x - textWidth(text) * 0.5f, y, text);
}

// ---------------------------------------------------------------
// The pitch
// ---------------------------------------------------------------

// Draws the grass texture, then the white markings on top of it
// (FR-T5). The markings are drawn after the texture, so they are
// always visible.
void drawPitch()
{
    float halfWidth  = PITCH_WIDTH / 2.0f;
    float halfHeight = PITCH_HEIGHT / 2.0f;
    float goalHalf   = GOAL_HEIGHT / 2.0f;

    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 1.0f);

    // Grass
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grassTexture());
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-halfWidth, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex2f( halfWidth, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex2f( halfWidth,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-halfWidth,  halfHeight);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // Goals are painted a little darker than the grass.
    glColor3f(0.10f, 0.35f, 0.10f);
    glBegin(GL_QUADS);
    glVertex2f(-halfWidth, -goalHalf);
    glVertex2f(-halfWidth - GOAL_DEPTH, -goalHalf);
    glVertex2f(-halfWidth - GOAL_DEPTH,  goalHalf);
    glVertex2f(-halfWidth,  goalHalf);

    glVertex2f( halfWidth, -goalHalf);
    glVertex2f( halfWidth + GOAL_DEPTH, -goalHalf);
    glVertex2f( halfWidth + GOAL_DEPTH,  goalHalf);
    glVertex2f( halfWidth,  goalHalf);
    glEnd();

    // White markings
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(2.0f);

    // border of the pitch
    glBegin(GL_LINE_LOOP);
    glVertex2f(-halfWidth, -halfHeight);
    glVertex2f( halfWidth, -halfHeight);
    glVertex2f( halfWidth,  halfHeight);
    glVertex2f(-halfWidth,  halfHeight);
    glEnd();

    // halfway line
    glBegin(GL_LINES);
    glVertex2f(0.0f, -halfHeight);
    glVertex2f(0.0f,  halfHeight);
    glEnd();

    // centre circle
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 48; i++)
    {
        float angle = i * 2.0f * 3.14159265f / 48.0f;
        glVertex2f(cosf(angle) * 2.0f, sinf(angle) * 2.0f);
    }
    glEnd();

    // centre spot
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0.0f, 0.0f);
    for (int i = 0; i <= 24; i++)
    {
        float angle = i * 2.0f * 3.14159265f / 24.0f;
        glVertex2f(cosf(angle) * 0.12f, sinf(angle) * 0.12f);
    }
    glEnd();

    // the two goal rectangles
    glBegin(GL_LINE_LOOP);
    glVertex2f(-halfWidth, -goalHalf);
    glVertex2f(-halfWidth - GOAL_DEPTH, -goalHalf);
    glVertex2f(-halfWidth - GOAL_DEPTH,  goalHalf);
    glVertex2f(-halfWidth,  goalHalf);
    glEnd();

    glBegin(GL_LINE_LOOP);
    glVertex2f(halfWidth, -goalHalf);
    glVertex2f(halfWidth + GOAL_DEPTH, -goalHalf);
    glVertex2f(halfWidth + GOAL_DEPTH,  goalHalf);
    glVertex2f(halfWidth,  goalHalf);
    glEnd();
}

// ---------------------------------------------------------------
// The circles
// ---------------------------------------------------------------

static const int CIRCLE_SEGMENTS = 48;

// Shared mesh for the textured discs and ball. Each vertex gets a
// normal that points a little outwards, shading the flat circle like a
// small sphere (FR-L1).
//
// [NOT COVERED IN COURSE]
// External technique: per-vertex normals (glNormal3f) with
// glEnable(GL_NORMALIZE), set in lighting.cpp.
// Reason: the lighting lab lights a 3D solid whose normals come from
// glutSolidSphere. A flat 2D fan has no normals of its own, and lighting
// needs them to know how the surface faces the light, so the normals are
// given by hand here.
// The flag and ball textures are mapped onto the round shape (FR-T4).
static void drawCircleMesh(const Circle& c)
{
    glBegin(GL_TRIANGLE_FAN);

    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.5f, 0.5f);
    glVertex2f(c.x, c.y);

    for (int i = 0; i <= CIRCLE_SEGMENTS; i++)
    {
        float angle = i * 2.0f * 3.14159265f / CIRCLE_SEGMENTS;
        float px = cosf(angle);
        float py = sinf(angle);

        glNormal3f(px, py, 1.0f);
        glTexCoord2f(0.5f + 0.5f * px, 0.5f - 0.5f * py);
        glVertex2f(c.x + px * c.radius, c.y + py * c.radius);
    }

    glEnd();
}

static void drawDisc(const Circle& c, GLuint texture)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    beginDiscLighting();
    drawCircleMesh(c);
    endCircleLighting();
    glDisable(GL_TEXTURE_2D);
}

// The ball uses a square soccer-ball image mapped to the circular mesh.
static void drawBall(const Circle& c)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ballTexture());
    beginBallLighting();
    drawCircleMesh(c);
    endCircleLighting();
    glDisable(GL_TEXTURE_2D);
}

static void drawTurnDiscRing(const Circle& disc)
{
    const float innerRadius = disc.radius + 0.02f;
    const float outerRadius = disc.radius + 0.14f;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f, 0.90f, 0.30f);
    glBegin(GL_QUADS);

    for (int i = 0; i < CIRCLE_SEGMENTS; i++)
    {
        float angle1 = i * 2.0f * 3.14159265f / CIRCLE_SEGMENTS;
        float angle2 = (i + 1) * 2.0f * 3.14159265f / CIRCLE_SEGMENTS;
        float x1 = cosf(angle1);
        float y1 = sinf(angle1);
        float x2 = cosf(angle2);
        float y2 = sinf(angle2);

        glVertex2f(disc.x + x1 * innerRadius, disc.y + y1 * innerRadius);
        glVertex2f(disc.x + x1 * outerRadius, disc.y + y1 * outerRadius);
        glVertex2f(disc.x + x2 * outerRadius, disc.y + y2 * outerRadius);
        glVertex2f(disc.x + x2 * innerRadius, disc.y + y2 * innerRadius);
    }

    glEnd();
}

// The lighting arrow that appears while a disc is dragged (FR-L3, FR-L4).
// Its length shows the shot power (FR-L5) and its colour pulses.
static void drawAimArrow(const Game& game)
{
    if (game.draggedDisc < 0)
        return;

    const Circle& disc = game.discs[game.draggedDisc];

    float awayX = disc.x - game.dragX;
    float awayY = disc.y - game.dragY;
    float length = distanceBetween(0.0f, 0.0f, awayX, awayY);

    if (length < 0.001f)
        return;

    float dirX = awayX / length;
    float dirY = awayY / length;

    float arrowLength = length;
    if (arrowLength > MAX_DRAG)
        arrowLength = MAX_DRAG;

    // The arrow starts at the edge of the disc and points where the
    // disc will fly.
    float startX = disc.x + dirX * disc.radius;
    float startY = disc.y + dirY * disc.radius;
    float tipX = startX + dirX * arrowLength;
    float tipY = startY + dirY * arrowLength;

    float sideX = -dirY * 0.10f;
    float sideY =  dirX * 0.10f;

    float pulse = arrowPulse();
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.85f, 0.15f + 0.55f * pulse);

    glBegin(GL_QUADS);
    glVertex2f(startX + sideX, startY + sideY);
    glVertex2f(tipX + sideX,   tipY + sideY);
    glVertex2f(tipX - sideX,   tipY - sideY);
    glVertex2f(startX - sideX, startY - sideY);
    glEnd();

    // arrow head
    glBegin(GL_TRIANGLES);
    glVertex2f(tipX + dirX * 0.35f, tipY + dirY * 0.35f);
    glVertex2f(tipX + sideX * 3.0f, tipY + sideY * 3.0f);
    glVertex2f(tipX - sideX * 3.0f, tipY - sideY * 3.0f);
    glEnd();
}

// Draws a filled rectangle with a border, used for the score bar.
static void drawBox(const Rect& r, float red, float green, float blue)
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glColor3f(red, green, blue);
    glBegin(GL_QUADS);
    glVertex2f(r.x, r.y);
    glVertex2f(r.x + r.width, r.y);
    glVertex2f(r.x + r.width, r.y + r.height);
    glVertex2f(r.x, r.y + r.height);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(r.x, r.y);
    glVertex2f(r.x + r.width, r.y);
    glVertex2f(r.x + r.width, r.y + r.height);
    glVertex2f(r.x, r.y + r.height);
    glEnd();
}

// ---------------------------------------------------------------
// The game screen (FR-8.2, FR-S2, FR-S3, FR-S4)
// ---------------------------------------------------------------

void drawGameScreen(const Game& game, const Setup& setup)
{
    drawPitch();

    for (int i = 0; i < DISCS_PER_PLAYER * 2; i++)
        drawDisc(game.discs[i], flagTexture(setup.flag[game.discs[i].owner]));

    drawBall(game.ball);
    for (int i = 0; i < DISCS_PER_PLAYER * 2; i++)
    {
        if (game.discs[i].owner == game.currentPlayer)
            drawTurnDiscRing(game.discs[i]);
    }
    drawAimArrow(game);

    // ---- top bar with the two names and the score ----
    float barBottom = FIELD_MAX_Y + 0.2f;

    Rect bar;
    bar.x = viewLeft;
    bar.y = barBottom;
    bar.width = viewRight - viewLeft;
    bar.height = viewTop - barBottom;
    drawBox(bar, 0.07f, 0.11f, 0.08f);

    char scoreText[32];
    sprintf(scoreText, "%d - %d", game.score[0], game.score[1]);

    float textY = barBottom + 0.75f;

    glColor3f(1.0f, 1.0f, 1.0f);
    drawTextCentered(0.0f, textY, scoreText);

    // The player who is playing right now is highlighted (FR-S3).
    for (int player = 0; player < 2; player++)
    {
        if (player == game.currentPlayer)
            glColor3f(1.0f, 0.90f, 0.30f);
        else
            glColor3f(0.80f, 0.85f, 0.80f);

        if (player == 0)
            drawText(-1.5f - textWidth(setup.name[0]), textY, setup.name[0]);
        else
            drawText(1.5f, textY, setup.name[1]);
    }

    // A small triangle points at the player whose turn it is.
    float markerX = (game.currentPlayer == 0) ? -1.5f : 1.5f;
    float markerDirection = (game.currentPlayer == 0) ? -1.0f : 1.0f;

    glColor3f(1.0f, 0.90f, 0.30f);
    glBegin(GL_TRIANGLES);
    glVertex2f(markerX, barBottom + 0.25f);
    glVertex2f(markerX + markerDirection * 0.45f, barBottom + 0.25f);
    glVertex2f(markerX + markerDirection * 0.22f, barBottom + 0.60f);
    glEnd();
}


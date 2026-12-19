// ---------------------------------------------------------------
// lighting.cpp - the light source and the material of the circles.
// This is the lighting part of the course (lab 6 and section 5):
// one light, ambient + diffuse + specular, and a material.
// ---------------------------------------------------------------

#include <cmath>
#include <GL/glut.h>

const float ARROW_PULSE_SPEED = 0.006f;

// One white light that comes from the upper left, in front of the
// screen. The last value is 0.0, which makes it a directional light,
// so every circle is lit from the same direction (FR-L2).
static GLfloat lightAmbient[]  = { 0.55f, 0.55f, 0.55f, 1.0f };
static GLfloat lightDiffuse[]  = { 0.90f, 0.90f, 0.90f, 1.0f };
static GLfloat lightSpecular[] = { 0.40f, 0.40f, 0.40f, 1.0f };
static GLfloat lightPosition[] = { -0.4f, 0.6f, 1.0f, 0.0f };

// Material of the flag discs: white, so the flag texture keeps its
// own colours, with a soft shine to give the spherical look.
static GLfloat discAmbient[]   = { 0.55f, 0.55f, 0.55f, 1.0f };
static GLfloat discDiffuse[]   = { 1.00f, 1.00f, 1.00f, 1.0f };
static GLfloat discSpecular[]  = { 0.55f, 0.55f, 0.55f, 1.0f };
static GLfloat discShininess[] = { 32.0f };

// White material keeps the soccer-ball texture's black-and-white pattern.
static GLfloat ballAmbient[]   = { 0.55f, 0.55f, 0.55f, 1.0f };
static GLfloat ballDiffuse[]   = { 1.00f, 1.00f, 1.00f, 1.0f };
static GLfloat ballSpecular[]  = { 0.45f, 0.45f, 0.45f, 1.0f };
static GLfloat ballShininess[] = { 48.0f };

void setupLighting()
{
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);

    // The circle normals are short (px, py, 1), so let OpenGL
    // normalise them before the lighting calculation.
    glEnable(GL_NORMALIZE);

    // Let the texture colour and the light work together.
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // Smooth shading, as in section 3, so the light fades softly.
    glShadeModel(GL_SMOOTH);
}

static void applyMaterial(const GLfloat ambient[], const GLfloat diffuse[],
                          const GLfloat specular[], const GLfloat shininess[])
{
    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, shininess);
}

void beginDiscLighting()
{
    glEnable(GL_LIGHTING);
    applyMaterial(discAmbient, discDiffuse, discSpecular, discShininess);
}

void beginBallLighting()
{
    glEnable(GL_LIGHTING);
    applyMaterial(ballAmbient, ballDiffuse, ballSpecular, ballShininess);
}

void endCircleLighting()
{
    glDisable(GL_LIGHTING);
}

// Uses the GLUT clock so the arrow pulses smoothly (FR-L3).
float arrowPulse()
{
    int   time = glutGet(GLUT_ELAPSED_TIME);
    float wave = sinf(time * ARROW_PULSE_SPEED);
    return 0.5f + 0.5f * wave;          // 0 .. 1
}

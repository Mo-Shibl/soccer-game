#include <GL/glut.h>
#include <cmath>

const float PI    = 3.14159265f;
const float TINY  = 0.0001f;        // counts as zero
const int   W = 800, H = 450;       // window and world size, in pixels and in game units

// circles
const int   PER_TEAM  = 5;
const int   N         = PER_TEAM * 2 + 1;    // 5 red, 5 blue, 1 ball
const float R_DISC    = 30, R_BALL = 12;
const float M_DISC    = 3,  M_BALL = 1;

// shooting and physics
const float POWER      = 4.5f;      // speed per unit of drag
const float MAX_SPEED  = 700;
const float MIN_DRAG   = 10;
const float FRICTION   = 0.975f;    // speed kept every frame
const float STOP_SPEED = 8;
const float BOUNCE     = 0.9f;      // energy kept in a collision

// where every circle starts: x, y, team
float startX[N] = { 100, 230, 230, 320, 320,  700, 570, 570, 480, 480,  400 };
float startY[N] = { 225, 125, 325, 175, 275,  225, 125, 325, 175, 275,  225 };
int   startT[N] = {   0,   0,   0,   0,   0,    1,   1,   1,   1,   1,   -1 };

struct Circle { float x, y, vx, vy, r, m; int team; bool ball; };
Circle c[N];

int   turn = 0;          // 0 = red, 1 = blue
int   sel  = -1;         // disc being aimed, -1 when none
bool  shot = false;      // a shot is still moving
float mx = 0, my = 0;    // mouse in game units
int   redScore = 0;
int   blueScore = 0;

int   winW = W, winH = H, vpX = 0, vpY = 0;   // letterbox
float vpS = 1;

bool stopped();

// ---------------------------------------------------------------- shapes
void seg(float x1, float y1, float x2, float y2) { glVertex2f(x1, y1); glVertex2f(x2, y2); }

void filledCircle(float cx, float cy, float r) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 32; ++i) {
        float a = 2 * PI * i / 32;
        glVertex2f(cx + r * cosf(a), cy + r * sinf(a));
    }
    glEnd();
}

// ---------------------------------------------------------------- pitch
void drawPitch() {
    glColor3f(0.10f, 0.50f, 0.15f);                       // grass
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(W, 0); glVertex2f(W, H); glVertex2f(0, H);
    glEnd();

    glColor3f(1, 1, 1);                                   // white lines
    glBegin(GL_LINES);
    seg(40, 30, 760, 30);                                 // border
    seg(40, 420, 760, 420);
    seg(40, 30, 40, 170);   seg(40, 280, 40, 420);        // left side, gap at the goal mouth
    seg(760, 30, 760, 170); seg(760, 280, 760, 420);      // right side
    seg(400, 30, 400, 420);                               // halfway line
    for (int i = 0; i < 48; ++i) {                        // centre circle
        float a0 = 2 * PI * i / 48, a1 = 2 * PI * (i + 1) / 48;
        seg(400 + 60 * cosf(a0), 225 + 60 * sinf(a0), 400 + 60 * cosf(a1), 225 + 60 * sinf(a1));
    }
    seg(40, 115, 120, 115); seg(120, 115, 120, 335); seg(120, 335, 40, 335);    // goal boxes
    seg(760, 115, 680, 115); seg(680, 115, 680, 335); seg(680, 335, 760, 335);
    seg(40, 170, 12, 170); seg(12, 170, 12, 280); seg(12, 280, 40, 280);        // goal pockets
    seg(760, 170, 788, 170); seg(788, 170, 788, 280); seg(788, 280, 760, 280);
    glEnd();

    filledCircle(400, 225, 5);                            // centre spot
}

// ---------------------------------------------------------------- circles
void drawCircles() {
    for (int i = 0; i < N; ++i) {
        if (c[i].ball) {
            glColor3f(0.1f, 0.1f, 0.1f);                  // dark edge
            filledCircle(c[i].x, c[i].y, c[i].r + 1.5f);
            glColor3f(1, 1, 1);
        } else if (c[i].team == 0) glColor3f(0.86f, 0.15f, 0.15f);
        else                       glColor3f(0.15f, 0.27f, 0.90f);
        filledCircle(c[i].x, c[i].y, c[i].r);
    }
}

void drawTurnMarkers() {
    if (!stopped()) return;

    glColor3f(1, 0.9f, 0.1f);
    glBegin(GL_LINES);
    for (int i = 0; i < N; ++i) {
        if (c[i].ball || c[i].team != turn) continue;
        float rr = c[i].r + 5;
        for (int j = 0; j < 24; j += 2) {
            float a0 = 2 * PI * j / 24, a1 = 2 * PI * (j + 1) / 24;
            seg(c[i].x + rr * cosf(a0), c[i].y + rr * sinf(a0),
                c[i].x + rr * cosf(a1), c[i].y + rr * sinf(a1));
        }
    }
    glEnd();
}

// ---------------------------------------------------------------- aim
// direction the disc will fly: away from the mouse
bool aim(float& ux, float& uy, float& len) {
    float dx = c[sel].x - mx, dy = c[sel].y - my;
    float d = sqrtf(dx * dx + dy * dy);
    if (d < TINY) return false;
    ux = dx / d; uy = dy / d;
    len = (d > MAX_SPEED / POWER) ? MAX_SPEED / POWER : d;
    return true;
}

void drawAim() {
    if (sel < 0) return;
    float cx = c[sel].x, cy = c[sel].y, r = c[sel].r;
    glColor3f(1, 0.9f, 0.1f);

    glBegin(GL_LINES);                                    // dashed ring
    for (int i = 0; i < 24; i += 2) {
        float a0 = 2 * PI * i / 24, a1 = 2 * PI * (i + 1) / 24;
        float rr = r + 5;
        seg(cx + rr * cosf(a0), cy + rr * sinf(a0), cx + rr * cosf(a1), cy + rr * sinf(a1));
    }
    glEnd();

    float ux, uy, len;
    if (!aim(ux, uy, len)) return;
    float px = -uy, py = ux;                              // perpendicular
    float s = r + 4, tip = s + 22 + len * 0.35f;          // shaft start and tip
    float tx = cx + ux * tip, ty = cy + uy * tip;
    float bx = tx - ux * 22,  by = ty - uy * 22;          // where the head starts

    glBegin(GL_QUADS);                                    // shaft
    glVertex2f(cx + ux * s + px * 5, cy + uy * s + py * 5);
    glVertex2f(bx + px * 5, by + py * 5);
    glVertex2f(bx - px * 5, by - py * 5);
    glVertex2f(cx + ux * s - px * 5, cy + uy * s - py * 5);
    glEnd();

    glBegin(GL_TRIANGLES);                                // head
    glVertex2f(tx, ty);
    glVertex2f(bx + px * 13, by + py * 13);
    glVertex2f(bx - px * 13, by - py * 13);
    glEnd();
}

// ---------------------------------------------------------------- display
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawPitch();
    drawTurnMarkers();
    drawCircles();
    drawAim();
    glutSwapBuffers();
}

// ---------------------------------------------------------------- physics
bool stopped() {
    for (int i = 0; i < N; ++i)
        if (c[i].vx != 0 || c[i].vy != 0) return false;
    return true;
}

void move() {
    for (int i = 0; i < N; ++i) {
        c[i].x += c[i].vx / 60;
        c[i].y += c[i].vy / 60;
        c[i].vx *= FRICTION;
        c[i].vy *= FRICTION;
        if (c[i].vx * c[i].vx + c[i].vy * c[i].vy < STOP_SPEED * STOP_SPEED) c[i].vx = c[i].vy = 0;
    }
}

// flip one component, keep the other; the goal mouth is open
void walls(Circle& a) {
    float r = a.r;
    bool lane = (a.y - r >= 170 && a.y + r <= 280);
    if (a.x < 40) {                                       // inside the left goal
        if (a.x - r < 12)  { a.x = 12 + r;  a.vx =  fabsf(a.vx); }
        if (a.y - r < 170) { a.y = 170 + r; a.vy =  fabsf(a.vy); }
        if (a.y + r > 280) { a.y = 280 - r; a.vy = -fabsf(a.vy); }
    } else if (a.x > 760) {                               // inside the right goal
        if (a.x + r > 788) { a.x = 788 - r; a.vx = -fabsf(a.vx); }
        if (a.y - r < 170) { a.y = 170 + r; a.vy =  fabsf(a.vy); }
        if (a.y + r > 280) { a.y = 280 - r; a.vy = -fabsf(a.vy); }
    } else {
        if (!lane && a.x - r < 40)  { a.x = 40 + r;  a.vx =  fabsf(a.vx); }
        if (!lane && a.x + r > 760) { a.x = 760 - r; a.vx = -fabsf(a.vx); }
        if (a.y - r < 30)  { a.y = 30 + r;  a.vy =  fabsf(a.vy); }
        if (a.y + r > 420) { a.y = 420 - r; a.vy = -fabsf(a.vy); }
    }
}

void collide(Circle& a, Circle& b) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float minD = a.r + b.r, d = sqrtf(dx * dx + dy * dy);
    if (d >= minD) return;

    float nx = 1, ny = 0;                                 // exactly on top: any direction
    if (d >= TINY) { nx = dx / d; ny = dy / d; }

    float ia = 1 / a.m, ib = 1 / b.m;                     // push apart, lighter one moves more
    float ov = minD - d;
    a.x -= nx * ov * ia / (ia + ib); a.y -= ny * ov * ia / (ia + ib);
    b.x += nx * ov * ib / (ia + ib); b.y += ny * ov * ib / (ia + ib);

    float rel = (a.vx - b.vx) * nx + (a.vy - b.vy) * ny;  // positive: closing in
    if (rel <= 0) return;
    float j = (1 + BOUNCE) * rel / (ia + ib);
    a.vx -= j * ia * nx; a.vy -= j * ia * ny;
    b.vx += j * ib * nx; b.vy += j * ib * ny;
}

void resetGame() {
    for (int i = 0; i < N; ++i) {
        c[i].x = startX[i];
        c[i].y = startY[i];
        c[i].vx = c[i].vy = 0;
        c[i].team = startT[i];
        c[i].ball = (i == N - 1);
        c[i].r = c[i].ball ? R_BALL : R_DISC;
        c[i].m = c[i].ball ? M_BALL : M_DISC;
    }
    turn = 0;
    sel = -1;
    shot = false;
}

void update() {
    move();
    for (int i = 0; i < N; ++i)
        for (int k = i + 1; k < N; ++k) collide(c[i], c[k]);
    for (int i = 0; i < N; ++i) walls(c[i]);

    Circle& ball = c[N - 1];
    if (ball.y - ball.r >= 170 && ball.y + ball.r <= 280) {
        if (ball.x < 40) {
            ++blueScore;
            resetGame();
            return;
        }
        if (ball.x > 760) {
            ++redScore;
            resetGame();
            return;
        }
    }

    if (shot && stopped()) { shot = false; turn = 1 - turn; }
}

void timer(int) {
    update();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ---------------------------------------------------------------- mouse
void toWorld(int px, int py) {                            // pixels to game units
    mx = (px - vpX) / vpS;
    my = (winH - py - vpY) / vpS;
}

void mouse(int button, int state, int px, int py) {
    if (button != GLUT_LEFT_BUTTON) return;
    toWorld(px, py);

    if (state == GLUT_DOWN) {
        if (!stopped()) return;                           // locked while things move
        sel = -1;
        float best = 0;
        for (int i = 0; i < N; ++i) {                     // closest disc of the current team
            if (c[i].ball || c[i].team != turn) continue;
            float dx = mx - c[i].x, dy = my - c[i].y, d2 = dx * dx + dy * dy;
            if (d2 <= (c[i].r + 8) * (c[i].r + 8) && (sel < 0 || d2 < best)) { sel = i; best = d2; }
        }
    } else if (sel >= 0) {
        float ux, uy, len;
        if (aim(ux, uy, len) && len >= MIN_DRAG) {        // short drags cancel the shot
            c[sel].vx = ux * len * POWER;
            c[sel].vy = uy * len * POWER;
            shot = true;
        }
        sel = -1;
    }
    glutPostRedisplay();
}

void motion(int px, int py) { toWorld(px, py); glutPostRedisplay(); }

// ---------------------------------------------------------------- reshape
// the world is fixed at 800 by 450, letterboxed so circles stay circles
void reshape(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    winW = w; winH = h;
    float sx = (float)w / W, sy = (float)h / H;
    vpS = (sx < sy) ? sx : sy;
    int vw = (int)(W * vpS), vh = (int)(H * vpS);
    vpX = (w - vw) / 2;
    vpY = (h - vh) / 2;
    glViewport(vpX, vpY, vw, vh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, W, 0, H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ---------------------------------------------------------------- main
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutCreateWindow("Soccer Stage 1");
    glClearColor(0, 0, 0, 1);

    resetGame();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}

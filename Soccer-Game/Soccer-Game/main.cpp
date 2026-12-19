// ---------------------------------------------------------------
// main.cpp - the GLUT program itself: window, callbacks, the game screen,
// and the mouse / keyboard input.
// ---------------------------------------------------------------

#include <cstdio>
#include <cstdlib>
#include <GL/glut.h>

const int WINDOW_WIDTH = 1000;
const int WINDOW_HEIGHT = 700;
const char* const WINDOW_TITLE = "2D Soccer Game";
const int DISCS_PER_PLAYER = 5;
const int MAX_NAME_LENGTH = 12;
const int TIMER_MS = 10;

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

void startNewGame(Game& game);
void updatePhysics(Game& game);
void updateDrag(Game& game, float mouseX, float mouseY);
bool beginDrag(Game& game, float mouseX, float mouseY);
void endDrag(Game& game);

bool loadAllTextures();

void setupLighting();

void setWorldView(int windowWidth, int windowHeight);
void screenToWorld(int mouseX, int mouseY, float& worldX, float& worldY);
void drawGameScreen(const Game& game, const Setup& setup);

// The fixed team setup and current match.
static Setup   setup;
static Game    game;

// ---------- starting a match ----------

static void beginMatch()
{
    // Keep default team names available for the score display.
    for (int player = 0; player < 2; player++)
    {
        if (setup.name[player][0] == '\0')
            sprintf(setup.name[player], "Player %d", player + 1);
    }

    startNewGame(game);
}

// ---------- GLUT callbacks ----------

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawGameScreen(game, setup);

    glutSwapBuffers();
}

static void reshape(int width, int height)
{
    setWorldView(width, height);
}

static void timer(int value)
{
    (void)value;   // GLUT passes the timer value, we do not need it
    updatePhysics(game);

    glutPostRedisplay();
    glutTimerFunc(TIMER_MS, timer, 0);
}

static void keyboard(unsigned char key, int mouseX, int mouseY)
{
    (void)mouseX;
    (void)mouseY;   // GLUT gives the mouse position, unused here
    if (key == 27)                       // ESC closes the game
        exit(0);
}

static void mouse(int button, int state, int pixelX, int pixelY)
{
    float worldX = 0.0f;
    float worldY = 0.0f;
    screenToWorld(pixelX, pixelY, worldX, worldY);

    if (button != GLUT_LEFT_BUTTON)
        return;

    if (state == GLUT_DOWN)
        beginDrag(game, worldX, worldY);
    else
        endDrag(game);
}

// Called while the left button is held and the mouse moves.
static void motion(int pixelX, int pixelY)
{
    float worldX = 0.0f;
    float worldY = 0.0f;
    screenToWorld(pixelX, pixelY, worldX, worldY);
    updateDrag(game, worldX, worldY);
}

// ---------- start of the program ----------

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_MULTISAMPLE);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(100, 100);
    glutCreateWindow(WINDOW_TITLE);

    glClearColor(0.05f, 0.09f, 0.06f, 1.0f);

    setupLighting();

    if (!loadAllTextures())
        std::printf("Some textures were not found. "
                    "Start the program from the Soccer-Game folder.\n");

    std::sprintf(setup.name[0], "Player 1");
    std::sprintf(setup.name[1], "Player 2");
    setup.flag[0] = 0;
    setup.flag[1] = 1;
    beginMatch();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(TIMER_MS, timer, 0);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);

    glutMainLoop();
    return 0;
}

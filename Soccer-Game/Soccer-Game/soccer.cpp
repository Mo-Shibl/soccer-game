// ---------------------------------------------------------------
// soccer.cpp - the game logic: positions, shooting, physics,
// collisions, goals and turns. Nothing in this file draws anything.
// ---------------------------------------------------------------

#include <cmath>
#include <cstdlib>

const float PITCH_WIDTH = 20.0f;
const float PITCH_HEIGHT = 12.0f;
const float GOAL_DEPTH = 1.6f;
const float GOAL_HEIGHT = 5.0f;
const float FIELD_MIN_X = -PITCH_WIDTH / 2.0f - GOAL_DEPTH;
const float FIELD_MAX_X = PITCH_WIDTH / 2.0f + GOAL_DEPTH;
const float FIELD_MIN_Y = -PITCH_HEIGHT / 2.0f;
const float FIELD_MAX_Y = PITCH_HEIGHT / 2.0f;
const int DISCS_PER_PLAYER = 5;
const float DISC_RADIUS = 0.70f;
const float BALL_RADIUS = 0.45f;
const float FORMATION_REAR_X_OFFSET = 2.0f;
const float FORMATION_TIP_FORWARD = 4.5f;
const float FORMATION_ROW_FORWARD = 2.25f;
const float FORMATION_ROW_Y = 2.0f;
const float FORMATION_REAR_Y = 4.0f;
const float FIXED_STEP = 0.01f;
const float DISC_MASS = 1.0f;
const float BALL_MASS = 0.6f;
const float FRICTION = 0.985f;
const float WALL_BOUNCE = 0.80f;
const float DISC_BOUNCE = 0.85f;
const float MAX_SPEED = 18.0f;
const float STOP_SPEED = 0.15f;
const float GOAL_CLEAR_SPEED = 5.0f;
const float MAX_DRAG = 3.0f;
const float SHOT_SPEED_SCALE = 7.5f;
const float MIN_DRAG = 0.20f;
const int GOAL_RESET_TICKS = 100;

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

// ---------- small helpers ----------

float distanceBetween(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrtf(dx * dx + dy * dy);
}

float clampValue(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

// ---------- setting up a match ----------

// Puts every circle back on its starting position and stops it.
// Player 1 defends the left goal and attacks the right one (FR-1.2).
void resetPositions(Game& game)
{
    const float leftBaseX = -PITCH_WIDTH / 2.0f + FORMATION_REAR_X_OFFSET;
    const float rightBaseX = PITCH_WIDTH / 2.0f - FORMATION_REAR_X_OFFSET;
    const float forwardOffset[DISCS_PER_PLAYER] = {
        FORMATION_TIP_FORWARD,
        FORMATION_ROW_FORWARD, FORMATION_ROW_FORWARD,
        0.0f, 0.0f
    };
    const float verticalOffset[DISCS_PER_PLAYER] = {
        0.0f,
        FORMATION_ROW_Y, -FORMATION_ROW_Y,
        FORMATION_REAR_Y, -FORMATION_REAR_Y
    };

    for (int player = 0; player < 2; player++)
    {
        float baseX = (player == 0) ? leftBaseX : rightBaseX;
        float direction = (player == 0) ? 1.0f : -1.0f;

        for (int i = 0; i < DISCS_PER_PLAYER; i++)
        {
            Circle& disc = game.discs[player * DISCS_PER_PLAYER + i];
            disc.x = baseX + direction * forwardOffset[i];
            disc.y = verticalOffset[i];
            disc.vx = disc.vy = 0.0f;
            disc.radius = DISC_RADIUS;
            disc.mass = DISC_MASS;
            disc.owner = player;
        }
    }

    // The ball starts on the centre spot (FR-1.2).
    game.ball.x = 0.0f;
    game.ball.y = 0.0f;
    game.ball.vx = game.ball.vy = 0.0f;
    game.ball.radius = BALL_RADIUS;
    game.ball.mass = BALL_MASS;
    game.ball.owner = -1;

    game.draggedDisc = -1;
}

// Starts a brand new match with the names and flags already chosen.
void startNewGame(Game& game)
{
    resetPositions(game);

    game.score[0] = 0;
    game.score[1] = 0;
    game.currentPlayer = 0;      // player 1 goes first (FR-G1)
    game.nextPlayer = 1;
    game.shotTaken = false;
    game.ballInGoal = false;
    game.goalResetTicks = 0;
}

// True when nothing is moving any more (FR-G3, FR-C6).
bool allCirclesStopped(const Game& game)
{
    if (game.ball.vx != 0.0f || game.ball.vy != 0.0f)
        return false;

    for (int i = 0; i < DISCS_PER_PLAYER * 2; i++)
    {
        if (game.discs[i].vx != 0.0f || game.discs[i].vy != 0.0f)
            return false;
    }
    return true;
}

// ---------- shooting with the mouse ----------

// Index of the current player's disc under the mouse, or -1.
int nearestOwnDisc(const Game& game, float mouseX, float mouseY)
{
    int   best = -1;
    float bestDistance = 0.0f;

    for (int i = 0; i < DISCS_PER_PLAYER * 2; i++)
    {
        const Circle& disc = game.discs[i];
        if (disc.owner != game.currentPlayer)
            continue;

        float d = distanceBetween(disc.x, disc.y, mouseX, mouseY);
        if (d <= disc.radius && (best == -1 || d < bestDistance))
        {
            best = i;
            bestDistance = d;
        }
    }
    return best;
}

// Mouse pressed: remember which disc is being aimed, if any.
// Returns true when a disc was picked up.
bool beginDrag(Game& game, float mouseX, float mouseY)
{
    if (game.goalResetTicks > 0 || !allCirclesStopped(game))
        return false;

    int disc = nearestOwnDisc(game, mouseX, mouseY);
    if (disc == -1)
        return false;

    game.draggedDisc = disc;
    game.dragX = mouseX;
    game.dragY = mouseY;
    return true;
}

// Mouse moved while the button is held: the arrow follows the mouse.
void updateDrag(Game& game, float mouseX, float mouseY)
{
    if (game.draggedDisc == -1)
        return;

    game.dragX = mouseX;
    game.dragY = mouseY;
}

// Mouse released: launch the disc, or cancel the shot if the drag
// was very short (FR-G6, FR-G7).
void endDrag(Game& game)
{
    if (game.draggedDisc == -1)
        return;

    Circle& disc = game.discs[game.draggedDisc];

    // The shot goes from the mouse back to the disc: slingshot style.
    float awayX = disc.x - game.dragX;
    float awayY = disc.y - game.dragY;
    float dragLength = distanceBetween(disc.x, disc.y, game.dragX, game.dragY);

    game.draggedDisc = -1;

    if (dragLength < MIN_DRAG)
        return;                 // too short: the turn is not used

    if (dragLength > MAX_DRAG)
        dragLength = MAX_DRAG;  // power is limited (FR-G5)

    float speed = dragLength * SHOT_SPEED_SCALE;
    if (speed > MAX_SPEED)
        speed = MAX_SPEED;

    // Normalise the direction, then give the disc that velocity.
    float length = distanceBetween(0.0f, 0.0f, awayX, awayY);
    disc.vx = awayX / length * speed;
    disc.vy = awayY / length * speed;

    game.shotTaken = true;
    game.nextPlayer = 1 - game.currentPlayer;
}

// ---------- collisions ----------

// Bounces a circle off the borders of the playable area (FR-C3, FR-C4).
// The goal rectangles belong to the playable area: their back wall and
// their two side walls reflect the circle as well.
static void bounceOffWalls(Circle& c)
{
    float halfWidth  = PITCH_WIDTH / 2.0f;
    float halfHeight = PITCH_HEIGHT / 2.0f;
    float goalHalf   = GOAL_HEIGHT / 2.0f;
    float backX      = halfWidth + GOAL_DEPTH;

    if (fabsf(c.x) > halfWidth)          // the centre is inside a goal
    {
        if (c.y + c.radius > goalHalf)
        {
            c.y = goalHalf - c.radius;
            c.vy = -fabsf(c.vy) * WALL_BOUNCE;
        }
        if (c.y - c.radius < -goalHalf)
        {
            c.y = -goalHalf + c.radius;
            c.vy = fabsf(c.vy) * WALL_BOUNCE;
        }
        if (c.x > 0.0f && c.x + c.radius > backX)
        {
            c.x = backX - c.radius;
            c.vx = -fabsf(c.vx) * WALL_BOUNCE;
        }
        if (c.x < 0.0f && c.x - c.radius < -backX)
        {
            c.x = -backX + c.radius;
            c.vx = fabsf(c.vx) * WALL_BOUNCE;
        }
        return;
    }

    // Top and bottom border of the pitch.
    if (c.y + c.radius > halfHeight)
    {
        c.y = halfHeight - c.radius;
        c.vy = -fabsf(c.vy) * WALL_BOUNCE;
    }
    if (c.y - c.radius < -halfHeight)
    {
        c.y = -halfHeight + c.radius;
        c.vy = fabsf(c.vy) * WALL_BOUNCE;
    }

    // Left and right border, except in front of a goal opening.
    bool insideOpening = fabsf(c.y) + c.radius <= goalHalf;
    if (!insideOpening)
    {
        if (c.x + c.radius > halfWidth)
        {
            c.x = halfWidth - c.radius;
            c.vx = -fabsf(c.vx) * WALL_BOUNCE;
        }
        if (c.x - c.radius < -halfWidth)
        {
            c.x = -halfWidth + c.radius;
            c.vx = fabsf(c.vx) * WALL_BOUNCE;
        }
    }
}

// Two circles hitting each other (FR-C1, FR-C2).
static void collideTwoCircles(Circle& a, Circle& b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float distance = sqrtf(dx * dx + dy * dy);

    if (distance == 0.0f)               // exactly on top of each other
    {
        dx = 0.01f;
        distance = 0.01f;
    }

    float minimumDistance = a.radius + b.radius;
    if (distance >= minimumDistance)
        return;

    float nx = dx / distance;           // direction from a to b
    float ny = dy / distance;

    // Push the two circles apart so they never stay stuck (FR-C2).
    float overlap = minimumDistance - distance;
    float totalMass = a.mass + b.mass;
    a.x -= nx * overlap * (b.mass / totalMass);
    a.y -= ny * overlap * (b.mass / totalMass);
    b.x += nx * overlap * (a.mass / totalMass);
    b.y += ny * overlap * (a.mass / totalMass);

    // Relative speed along the line between the centres.
    float relativeX = b.vx - a.vx;
    float relativeY = b.vy - a.vy;
    float alongNormal = relativeX * nx + relativeY * ny;

    if (alongNormal > 0.0f)             // already moving apart
        return;

    // [NOT COVERED IN COURSE]
    // External technique: elastic collision impulse (conservation of
    // momentum along the collision normal), the standard formula
    //     j = -(1 + e) * vn / (1/m1 + 1/m2)
    // Reason: the collision lab only reverses a direction flag; the
    // project needs angle based momentum transfer with different masses
    // (FR-C1). The circle distance test itself is the lab's technique.
    float impulse = -(1.0f + DISC_BOUNCE) * alongNormal /
                    (1.0f / a.mass + 1.0f / b.mass);

    a.vx -= impulse * nx / a.mass;
    a.vy -= impulse * ny / a.mass;
    b.vx += impulse * nx / b.mass;
    b.vy += impulse * ny / b.mass;
}

// ---------- one physics step ----------

// Moves one circle for one fixed time step, applies friction and
// stops it when it has become slow (FR-C6).
static void moveCircle(Circle& c)
{
    c.x += c.vx * FIXED_STEP;
    c.y += c.vy * FIXED_STEP;

    c.vx *= FRICTION;
    c.vy *= FRICTION;

    bounceOffWalls(c);

    if (distanceBetween(0.0f, 0.0f, c.vx, c.vy) < STOP_SPEED)
    {
        c.vx = 0.0f;
        c.vy = 0.0f;
    }
}

// Checks whether the ball has just entered a goal (FR-G8, FR-G9, FR-G10).
static void checkGoal(Game& game)
{
    float halfWidth = PITCH_WIDTH / 2.0f;
    bool  inLeftGoal  = game.ball.x + game.ball.radius < -halfWidth;
    bool  inRightGoal = game.ball.x - game.ball.radius >  halfWidth;

    if (!inLeftGoal && !inRightGoal)
    {
        game.ballInGoal = false;        // the ball left the goal again
        return;
    }

    if (game.ballInGoal)                // already counted this entry
        return;

    // Player 1 attacks the right goal, player 2 attacks the left one,
    // so an own goal counts for the opponent automatically.
    int scorer = inRightGoal ? 0 : 1;

    game.score[scorer]++;
    game.ballInGoal = true;

    // Keep the goal visible briefly, then reset for the player who conceded.
    game.nextPlayer = 1 - scorer;
    game.goalResetTicks = GOAL_RESET_TICKS;
    game.shotTaken = false;
    game.draggedDisc = -1;
}

// Push a stationary disc out of a goal so it cannot block the goal mouth.
static void clearDiscsFromGoals(Game& game)
{
    float halfWidth = PITCH_WIDTH / 2.0f;

    for (int i = 0; i < DISCS_PER_PLAYER * 2; i++)
    {
        Circle& disc = game.discs[i];
        if (fabsf(disc.x) <= halfWidth || disc.vx != 0.0f || disc.vy != 0.0f)
            continue;

        int degrees = rand() % 121 - 60;
        float angle = degrees * 3.14159265f / 180.0f;
        float backX = (disc.x > 0.0f) ? -1.0f : 1.0f;
        disc.vx = backX * cosf(angle) * GOAL_CLEAR_SPEED;
        disc.vy = sinf(angle) * GOAL_CLEAR_SPEED;
    }
}

// Advances the whole game by exactly one fixed step (NFR-4).
void updatePhysics(Game& game)
{
    if (game.goalResetTicks > 0)
    {
        game.goalResetTicks--;
        if (game.goalResetTicks == 0)
        {
            resetPositions(game);
            game.ballInGoal = false;
            game.currentPlayer = game.nextPlayer;
            game.shotTaken = false;
        }
        return;
    }

    int discCount = DISCS_PER_PLAYER * 2;

    // 1. move every circle
    for (int i = 0; i < discCount; i++)
        moveCircle(game.discs[i]);
    moveCircle(game.ball);

    // 2. disc against disc, then disc against ball
    for (int i = 0; i < discCount; i++)
    {
        for (int j = i + 1; j < discCount; j++)
            collideTwoCircles(game.discs[i], game.discs[j]);

        collideTwoCircles(game.discs[i], game.ball);
    }

    // 3. a collision may have pushed somebody out of the field
    for (int i = 0; i < discCount; i++)
        bounceOffWalls(game.discs[i]);
    bounceOffWalls(game.ball);

    // 4. goals
    checkGoal(game);
    if (game.goalResetTicks > 0)
        return;

    // 5. clear stationary player discs from either goal
    clearDiscsFromGoals(game);

    // 6. hand the turn over once everything has stopped (FR-G3)
    if (game.shotTaken && allCirclesStopped(game))
    {
        game.currentPlayer = game.nextPlayer;
        game.shotTaken = false;
    }
}

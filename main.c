#include <stdio.h>
#include <stdbool.h>
#include "chipmunk/chipmunk.h"
#include "raylib.h"

#define WIDTH 1920
#define HEIGHT 1080
#define FPS 60

typedef enum
{
    BALL_STATE_NONE = 0,
    BALL_STATE_HOVERED = 1 << 0,
    BALL_STATE_GRABBED = 1 << 1,
    BALL_STATE_ROTATING = 1 << 2,
} BallState;

typedef struct
{
    cpBody *body;
    cpShape *shape;
    int type;
    unsigned int state;
} Ball;

#define BALL_HAS(b, s) (((b).state & (s)) != 0)
#define BALL_ADD(b, s) ((b).state |= (s))
#define BALL_REMOVE(b, s) ((b).state &= ~(s))

Ball balls[256];
size_t count = 0;

void DrawSpring(Vector2 a, Vector2 b, float amplitude, float frequency, int segments, float thickness)
{
    Vector2 prev = a;

    for (int i = 1; i <= segments; i++)
    {
        float t = (float)i / (float)segments;

        Vector2 p = {
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t};

        Vector2 dir = {
            b.x - a.x,
            b.y - a.y};

        float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
        if (len == 0)
            return;

        dir.x /= len;
        dir.y /= len;

        Vector2 normal = {-dir.y, dir.x};

        float wave = sinf(t * frequency * 6.2831853f) * amplitude;

        p.x += normal.x * wave;
        p.y += normal.y * wave;

        DrawLineEx(prev, p, thickness, WHITE);
        prev = p;
    }
}

int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(WIDTH, HEIGHT, "Hello from Raylib");
    SetTargetFPS(FPS);

    cpSpace *space = cpSpaceNew();
    cpSpaceSetGravity(space, cpv(0, -500));

    cpBody *static_body = cpSpaceGetStaticBody(space);

    int x1 = 0;
    int x2 = WIDTH;
    int y1 = 50;
    int y2 = 50;

    int thickness = 3;
    cpShape *ground = cpSegmentShapeNew(static_body, cpv(x1, y1), cpv(x2, y2), thickness);
    cpShapeSetFriction(ground, 1.0);
    cpShapeSetElasticity(ground, 1.0);
    cpSpaceAddShape(space, ground);

    cpFloat m = 10;
    cpBody *mouseBody = cpBodyNewKinematic();
    cpSpaceAddBody(space, mouseBody);

    cpConstraint *mouseJoint = NULL;
    int grabbedIndex = -1;

    bool rotating = false;
    cpFloat originalMoment = 0.0f;
    cpFloat rotatingSpeed = 1.0f;
    cpVect grabbedLocalAnchorB = cpvzero;

    double dt = 1.0f / FPS;

    Camera2D cam = {0};
    cam.offset = (Vector2){WIDTH * 0.5f, HEIGHT * 0.5f};
    cam.target = (Vector2){WIDTH * 0.5f, HEIGHT * 0.5f};
    cam.zoom = 1.0f;

    while (!WindowShouldClose())
    {
        cpVect mousePos = cpv(GetMouseX(), HEIGHT - GetMouseY());
        cpBodySetPosition(mouseBody, mousePos);

        if (IsKeyPressed(KEY_R))
        {
            if (mouseJoint)
            {
                cpSpaceRemoveConstraint(space, mouseJoint);
                cpConstraintFree(mouseJoint);
                mouseJoint = NULL;
            }

            if (grabbedIndex != -1 && rotating)
            {
                cpBodySetMoment(balls[grabbedIndex].body, originalMoment);
                BALL_REMOVE(balls[grabbedIndex], BALL_STATE_ROTATING);
            }

            grabbedIndex = -1;
            rotating = false;
            rotatingSpeed = 1.0f;

            for (size_t i = 0; i < count; i++)
            {
                cpSpaceRemoveShape(space, balls[i].shape);
                cpSpaceRemoveBody(space, balls[i].body);
                cpShapeFree(balls[i].shape);
                cpBodyFree(balls[i].body);
            }

            count = 0;
        }

        if (grabbedIndex != -1)
        {
            Ball *g = &balls[grabbedIndex];

            if (!rotating && (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_D)))
            {
                rotating = true;
                BALL_ADD(*g, BALL_STATE_ROTATING);

                originalMoment = cpBodyGetMoment(g->body);
                cpBodySetMoment(g->body, INFINITY);
                cpBodySetAngularVelocity(g->body, 0.0f);
            }

            if (rotating)
            {
                cpFloat angle = cpBodyGetAngle(g->body);

                if (IsKeyDown(KEY_A))
                {
                    angle += rotatingSpeed * (cpFloat)dt;
                }

                if (IsKeyDown(KEY_D))
                {
                    angle -= rotatingSpeed * (cpFloat)dt;
                }

                cpBodySetAngle(g->body, angle);
                cpBodySetAngularVelocity(g->body, 0.0f);

                rotatingSpeed += 2.0f * dt;

                if (IsKeyReleased(KEY_A) || IsKeyReleased(KEY_D))
                    rotatingSpeed = 1.0f;
            }
        }

        if (count < 256)
        {
            if (IsKeyPressed(KEY_Q))
            {
                cpFloat moment_i = cpMomentForCircle(m, 0, 25, cpvzero);
                cpBody *body = cpBodyNew(m, moment_i);
                cpBodySetPosition(body, cpv(GetMouseX(), HEIGHT - GetMouseY()));

                cpShape *shape = cpCircleShapeNew(body, 25, cpvzero);
                cpShapeSetFriction(shape, 0.7);
                cpShapeSetElasticity(shape, 0.8);

                cpSpaceAddBody(space, body);
                cpSpaceAddShape(space, shape);
                balls[count++] = (Ball){.body = body, .shape = shape, .type = 0, .state = BALL_STATE_NONE};
            }

            if (IsKeyPressed(KEY_E))
            {
                cpFloat moment_i = cpMomentForBox(m, 50, 50);
                cpBody *body = cpBodyNew(m, moment_i);
                cpBodySetPosition(body, cpv(GetMouseX(), HEIGHT - GetMouseY()));

                cpShape *shape = cpBoxShapeNew(body, 50, 50, 0);
                cpShapeSetFriction(shape, 0.7);
                cpShapeSetElasticity(shape, 0.0);

                cpSpaceAddBody(space, body);
                cpSpaceAddShape(space, shape);
                balls[count++] = (Ball){.body = body, .shape = shape, .type = 1, .state = BALL_STATE_NONE};
            }
        }

        cpSpaceStep(space, (cpFloat)dt);

        BeginDrawing();
        ClearBackground(GetColor(0x181818FF));

        char count_text[256];
        snprintf(count_text, sizeof(count_text), "Count: %zu", count);
        DrawText(count_text, 10, 10, 16, WHITE);

        BeginMode2D(cam);

        for (size_t i = 0; i < count; i++)
            BALL_REMOVE(balls[i], BALL_STATE_HOVERED);

        for (size_t i = 0; i < count; i++)
        {
            Ball *object = &balls[i];
            cpBody *body = object->body;
            cpShape *shape = object->shape;

            cpVect pos = cpBodyGetPosition(body);
            cpFloat rot = cpBodyGetAngle(body) * (180.0f / 3.14159265f);

            cpPointQueryInfo info;
            cpShapePointQuery(shape, cpv(GetMouseX(), HEIGHT - GetMouseY()), &info);

            if (info.distance <= 0)
            {
                BALL_ADD(*object, BALL_STATE_HOVERED);

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && grabbedIndex == -1)
                {
                    grabbedIndex = (int)i;
                    BALL_ADD(*object, BALL_STATE_GRABBED);

                    grabbedLocalAnchorB = cpBodyWorldToLocal(object->body, mousePos);

                    mouseJoint = cpPivotJointNew2(
                        mouseBody,
                        object->body,
                        cpvzero,
                        grabbedLocalAnchorB);

                    cpConstraintSetMaxForce(mouseJoint, 100000);
                    cpConstraintSetErrorBias(mouseJoint, cpfpow(1.0 - 0.2, 60.0));
                    cpSpaceAddConstraint(space, mouseJoint);
                }
            }

            Color outlineColor = WHITE;
            if (BALL_HAS(*object, BALL_STATE_GRABBED))
                outlineColor = GREEN;
            else if (BALL_HAS(*object, BALL_STATE_HOVERED))
                outlineColor = WHITE;

            if (object->type == 0)
            {
                DrawCircle(pos.x, HEIGHT - pos.y, 25, RED);

                if (BALL_HAS(*object, BALL_STATE_HOVERED) || BALL_HAS(*object, BALL_STATE_GRABBED))
                    DrawCircleLines(pos.x, HEIGHT - pos.y, 25, outlineColor);
            }
            else if (object->type == 1)
            {
                int w = 50;
                int h = 50;
                int t = 2;

                if (BALL_HAS(*object, BALL_STATE_HOVERED) || BALL_HAS(*object, BALL_STATE_GRABBED))
                {
                    DrawRectanglePro(
                        (Rectangle){pos.x, HEIGHT - pos.y, w + t, h + t},
                        (Vector2){(w + t) * 0.5f, (h + t) * 0.5f},
                        -rot,
                        outlineColor);
                }

                DrawRectanglePro(
                    (Rectangle){pos.x, HEIGHT - pos.y, w, h},
                    (Vector2){w * 0.5f, h * 0.5f},
                    -rot,
                    RED);
            }
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            if (mouseJoint)
            {
                cpSpaceRemoveConstraint(space, mouseJoint);
                cpConstraintFree(mouseJoint);
                mouseJoint = NULL;
            }

            if (grabbedIndex != -1)
            {
                BALL_REMOVE(balls[grabbedIndex], BALL_STATE_GRABBED);

                if (rotating)
                {
                    cpBodySetMoment(balls[grabbedIndex].body, originalMoment);
                    BALL_REMOVE(balls[grabbedIndex], BALL_STATE_ROTATING);
                }

                grabbedIndex = -1;
                rotating = false;
                rotatingSpeed = 2.0f;
            }
        }

        if (mouseJoint && grabbedIndex != -1)
        {
            cpVect a = cpBodyGetPosition(mouseBody);
            cpVect b = cpBodyLocalToWorld(balls[grabbedIndex].body, grabbedLocalAnchorB);
            DrawSpring(
                (Vector2){a.x, HEIGHT - a.y}, (Vector2){b.x, HEIGHT - b.y},
                8.0f, // amplitude
                6.0f,  // frequency
                40,    // segments
                2.0f   // thickness
            );
        }

        DrawLineEx(
            (Vector2){x1, HEIGHT - y1},
            (Vector2){x2, HEIGHT - y2},
            thickness,
            WHITE);

        EndMode2D();
        EndDrawing();
    }

    cpSpaceFree(space);
    CloseWindow();
    return 0;
}
#include "LevelA.h"

LevelA::LevelA() : Scene{{0.0f}, nullptr} {}
LevelA::LevelA(Vector2 origin, const char *bgHexCode) : Scene{origin, bgHexCode} {}

LevelA::~LevelA() { shutdown(); }

void LevelA::initialise()
{
    mGameState.nextSceneID = 0;
    soulsFont = LoadFont("CS3113/assets/fonts/OptimusPrinceps.ttf");
}

void LevelA::update(float deltaTime)
{
}

void LevelA::render()
{
    ClearBackground(BLACK);
    // DrawText("Conrols:\n[W][A][S][D] - To Move\n[E] - To Attack\n[W] + [E] - To Attack in Air\n[SHIFT] - To Dodge\nPress [ENTER] to Continue ",
    //          mOrigin.x - 200.0f,
    //          mOrigin.y, 40, WHITE);
    DrawTextPro(soulsFont, "Conrols:\n[W][A][S][D] - To Move\n[E] - To Attack\n[W] + [E] - To Attack in Air\n[SHIFT] - To Dodge\nWall Climb - Jump and aim for a wall corner\n Press [ENTER] to Continue ",
                {mOrigin.x + 200.0f,
                 mOrigin.y + 200.0f},
                mOrigin, 0.0, 40, 10, YELLOW);
}

void LevelA::shutdown()
{
    UnloadFont(soulsFont);
}

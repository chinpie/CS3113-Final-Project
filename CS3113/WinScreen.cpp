#include "winScreen.h"

winScreen::winScreen() : Scene{{0.0f}, nullptr} {}
winScreen::winScreen(Vector2 origin, const char *bgHexCode) : Scene{origin, bgHexCode} {}

winScreen::~winScreen() { shutdown(); }

void winScreen::initialise()
{
    mGameState.nextSceneID = 0;
    soulsFont = LoadFont("CS3113/assets/fonts/OptimusPrinceps.ttf");
}

void winScreen::update(float deltaTime)
{
}

void winScreen::render()
{
    ClearBackground(BLACK);
    DrawTextPro(soulsFont, "Congratulations Tarnished You have Won!\nPress enter to play again",
                {mOrigin.x + 200.0f,
                 mOrigin.y + 200.0f},
                mOrigin, 0.0, 40, 10, YELLOW);
}

void winScreen::shutdown()
{
    UnloadFont(soulsFont);
}

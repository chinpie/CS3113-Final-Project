/**
 * Author: Tyler Davidovich
 * Assignment: Knights & Knaves
 * Date due: [Your presentation date], 2:00pm
 * I pledge that I have completed this assignment without
 * collaborating with anyone else, in conformance with the
 * NYU School of Engineering Policies and Procedures on
 * Academic Misconduct.
 **/

#include "CS3113/ShaderProgram.h"
#include <string>

// Enums`

// Global Constants
constexpr int SCREEN_WIDTH = 1500,
              SCREEN_HEIGHT = 900,
              FPS = 120,
              NUMBER_OF_LEVELS = 4;

constexpr char BG_COLOUR[] = "#C0897E";
constexpr Vector2 ORIGIN = {SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2},
                  ATLAS_DIMENSIONS = {2, 5};

bool deathSoundPlayed = false;

constexpr int NUMBER_OF_TILES = 20,
              NUMBER_OF_BLOCKS = 3;
constexpr float TILE_DIMENSION = 75.0f,
                // in m/ms², since delta time is in ms
    ACCELERATION_OF_GRAVITY = 500.0f,
                FIXED_TIMESTEP = 1.0f / 60.0f,
                END_GAME_THRESHOLD = 800.0f;
bool currentlyAttacking = false;
// Global Variables
Scene *gCurrentScene = nullptr;
Sound deathSound;
Sound armorNoise;
std::vector<Scene *> gLevels = {};
Direction prevCharacterAnimation;

AppStatus gAppStatus = RUNNING;
float gPreviousTicks = 0.0f,
      gTimeAccumulator = 0.0f;
Camera2D gCamera = {0};

GameState gState;
CharacterSelect *gCharacterSelect = nullptr;
LevelA *gLevelA = nullptr;
winScreen *gWinScreen = nullptr;
firstLevel *gfirstLevel = nullptr;
Vector2 youDiedScale = {0.0f, 0.0f};
Entity *youDied;
ShaderProgram gShader;
Vector2 gLightPosition = {0.0f, 0.0f};
Effects *gEffects = nullptr;

// Function Declarations
void switchToScene(Scene *scene);
void initialise();
void processInput();
void update();
void render();
void shutdown();
void panCamera(Camera2D *camera, const Vector2 *targetPosition);

/**
 * The function `panCamera` smoothly adjusts the camera's target position towards a specified target
 * position.
 *
 * @param camera The `camera` parameter is a pointer to a `Camera2D` struct, which likely contains
 * information about a 2D camera such as its position, target, zoom level, and other properties.
 * @param targetPosition The `targetPosition` parameter is a pointer to a `Vector2` structure that
 * represents the desired position where the camera should be focused or centered on.
 */
void panCamera(Camera2D *camera, const Vector2 *targetPosition)
{
    Vector2 positionDifference = Vector2Subtract(
        *targetPosition,
        camera->target);

    camera->target = Vector2Add(
        camera->target,
        Vector2Scale(positionDifference, 0.1f)); // 0.1 = smoothing factor
}

void DrawBar(float currentValue, float maxValue, Vector2 position, Color color)
{

    float baseWidth = 200.0f;
    float healthHeight = 20.0f;
    float totalBarWidth = maxValue * 2.0f;
    DrawRectangle(position.x, position.y, totalBarWidth, healthHeight, BLACK);
    float healthPercentage = currentValue / maxValue;
    float currentFillWidth = totalBarWidth * healthPercentage;
    DrawRectangle(position.x, position.y - 2.0f, totalBarWidth + 2.0f, healthHeight + 4.0f, BLACK);
    DrawRectangle(position.x, position.y, currentFillWidth, healthHeight, color);
}

void switchToScene(Scene *scene)
{
    gCurrentScene = scene;
    gCurrentScene->initialise();
    if (gCurrentScene->getState().player != nullptr)
    {
        gCamera.target = gCurrentScene->getState().player->getPosition();
    }
    else
    {
        gCamera.target = ORIGIN;
    }
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Knights & Knaves");
    InitAudioDevice();
    gCharacterSelect = new CharacterSelect(ORIGIN, "rgb(0, 0, 0)");
    gLevelA = new LevelA(ORIGIN, "#000000");
    gWinScreen = new winScreen(ORIGIN, "#000000");
    gfirstLevel = new firstLevel(ORIGIN, "#000000");
    gLevels.push_back(gLevelA);
    gLevels.push_back(gfirstLevel);
    gLevels.push_back(gCharacterSelect);
    gLevels.push_back(gWinScreen);
    youDied = new Entity();
    youDied->setTexture("CS3113/assets/backgrounds/youdied.png");
    youDied->setPosition({ORIGIN.x, ORIGIN.y});
    youDied->setScale({youDiedScale.x, youDiedScale.y});
    armorNoise = LoadSound("CS3113/assets/SFX/armornoise.mp3");

    switchToScene(gLevels[0]);

    gCamera.offset = ORIGIN;
    gCamera.rotation = 0.0f;
    gCamera.zoom = 1.0f;
    deathSound = LoadSound("CS3113/assets/SFX/youdied.mp3");
    gEffects = new Effects(ORIGIN, (float)SCREEN_WIDTH * 1.5f, (float)SCREEN_HEIGHT * 1.5f);
    gShader.load("CS3113/shaders/vertex.glsl", "CS3113/shaders/fragment.glsl");

    SetTargetFPS(FPS);
}

void processInput()
{
    if (gCurrentScene->getState().player != nullptr)
    {
        gCurrentScene->getState().player->resetMovement();
        if (GetLength(gCurrentScene->getState().player->getMovement()) > 1.0f)
            gCurrentScene->getState().player->normaliseMovement();
        if (!gCurrentScene->getState().player->animationLock())
        {
            if (IsKeyDown(KEY_A) && gCurrentScene->getState().player->getDirection() != SWORDATTACK)
            {
                gCurrentScene->getState().player->moveLeft();
            }

            else if (IsKeyDown(KEY_D) && gCurrentScene->getState().player->getDirection() != SWORDATTACK)
            {
                gCurrentScene->getState()
                    .player->moveRight();
            }

            if (IsKeyPressed(KEY_W) && gCurrentScene->getState().player->isCollidingBottom() && gCurrentScene->getState().player->getStamina() > 0.0f)
            {
                gCurrentScene->getState().player->setStamina(int(gCurrentScene->getState().player->getStamina() -
                                                                 gCurrentScene->getState().player->getMaxStamina() / 4.0f));
                gCurrentScene->getState()
                    .player->jump();
            }

            else if ((IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) && gCurrentScene->getState().player->getStamina() > 0.0f)
            {
                gCurrentScene->getState().player->setFrameIndex(0);
                gCurrentScene->getState().player->simpleAttack();
                gCurrentScene->getState().player->setStamina(int(gCurrentScene->getState().player->getStamina() -
                                                                 gCurrentScene->getState().player->getMaxStamina() / 3.0f));
            }
            else if (IsKeyPressed(KEY_LEFT_SHIFT) && gCurrentScene->getState().player->getStamina() > 0.0f && gCurrentScene->getState().player->isCollidingBottom())
            {
                gCurrentScene->getState().player->setStamina(int(gCurrentScene->getState().player->getStamina() -
                                                                 gCurrentScene->getState().player->getMaxStamina() / 2.0f));
                gCurrentScene->getState().player->setFrameIndex(0);
                gCurrentScene->getState().player->dodgeRoll();
            }
            if (IsKeyPressed(KEY_U))
            {
                gCurrentScene->getState().player->transform(gCurrentScene->getState().werewolf->getAnimationAtlas(),
                                                            gCurrentScene->getState().werewolf->getTexture(),
                                                            gCurrentScene->getState().werewolf->getSpriteSheetDimensions());
            }
        }
    }
    if ((gCurrentScene == gLevelA || gCurrentScene == gWinScreen) && IsKeyPressed(KEY_ENTER))
    {
        gCurrentScene->changeScene(1);
        gEffects->start(FADEIN);
    }
    if (WindowShouldClose())
        gAppStatus = TERMINATED;

    if (IsKeyPressed(KEY_ONE))
    {
        switchToScene(gLevels[0]);
    }
    if (IsKeyPressed(KEY_TWO))
    {
        switchToScene(gLevels[1]);
    }
    if (IsKeyPressed(KEY_THREE))
    {
        switchToScene(gLevels[2]);
    }
    if (IsKeyPressed(KEY_FOUR))
    {
        switchToScene(gLevels[3]);
    }
}

void update()
{
    // Delta time
    float ticks = (float)GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks = ticks;

    // Fixed timestep
    deltaTime += gTimeAccumulator;

    if (gCurrentScene->getState().player != nullptr)
    {
        currentlyAttacking = gCurrentScene->getState().player->getDirection() == SWORDATTACK;
        if (GetLength(gCurrentScene->getState().player->getMovement()) > 0.0f &&
            gCurrentScene->getState().player->isCollidingBottom())
        {
            if (!IsSoundPlaying(armorNoise))
                PlaySound(armorNoise);
        }
        else if (IsSoundPlaying(armorNoise))
        {
            StopSound(armorNoise);
        }

        if (deltaTime < FIXED_TIMESTEP)
        {
            gTimeAccumulator = deltaTime;
            return;
        }
        while (deltaTime >= FIXED_TIMESTEP)
        {
            gCurrentScene->update(FIXED_TIMESTEP);
            gLightPosition = gCurrentScene->getState().player->getPosition();

            deltaTime -= FIXED_TIMESTEP;
            if (gCurrentScene->getState().player != nullptr)
            {
                Vector2 currentPlayerPosition = {gCurrentScene->getState().player->getPosition().x, gCurrentScene->getState().player->getPosition().y - 200.0f};
                panCamera(&gCamera, &currentPlayerPosition);
                gEffects->update(FIXED_TIMESTEP, &currentPlayerPosition);
            }
        }
        if (gCurrentScene->getState().player->getDirection() == DEATH && !deathSoundPlayed)
        {
            PlaySound(deathSound);
            deathSoundPlayed = true;
        }
        if (gCurrentScene->getState().player->getDirection() == DEATH)
        {
            youDiedScale.x += 5.0f;
            youDiedScale.y += 5.0f;
            youDied->setScale(youDiedScale);
        }
        if (youDied->getScale().x > SCREEN_WIDTH && youDied->getScale().y > SCREEN_HEIGHT)
        {
            youDied->setScale({0.0f, 0.0f});
            youDiedScale = {0.0f, 0.0f};
            switchToScene(gLevels[0]);
            deathSoundPlayed = false;
        }
    }
    if (gCurrentScene == gLevels[2])
    {
        gShader.setInt(
            "isRightLevel",
            1);
    }
    else
    {
        gShader.setInt(
            "isRightLevel",
            0);
    }
}

void render()
{
    BeginDrawing();
    BeginMode2D(gCamera);
    gShader.begin();
    gShader.setVector2("lightPosition", gLightPosition);
    gCurrentScene->render();
    gShader.end();
    gEffects->render();
    EndMode2D();
    if (gCurrentScene != gLevels[0] && gCurrentScene != gLevels[3])
    {
        DrawBar(gCurrentScene->getState().player->getHealth(),
                gCurrentScene->getState().player->getMaxHealth(), {2.5, 2.5}, RED);
        DrawBar(gCurrentScene->getState().enemyKnight->getHealth(),
                gCurrentScene->getState().enemyKnight->getMaxHealth(), {1500.0f - gCurrentScene->getState().enemyKnight->getMaxHealth() * 2.0f - 2.5f, 2.5}, RED);
        DrawBar(gCurrentScene->getState().player->getStamina(),
                gCurrentScene->getState().player->getMaxStamina(), {2.5, 25}, GREEN);
        youDied->render();
    }

    EndDrawing();
}

void shutdown()
{
    delete gCharacterSelect;
    delete gfirstLevel;
    delete gLevelA;
    delete gEffects;
    delete gWinScreen;
    gShader.unload();
    gEffects = nullptr;

    for (int i = 0; i < NUMBER_OF_LEVELS; i++)
        gLevels[i] = nullptr;

    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        if (gCurrentScene->getState().nextSceneID > 0)
        {
            int id = gCurrentScene->getState().nextSceneID;
            switchToScene(gLevels[id]);
        }
        render();
    }

    shutdown();

    return 0;
}
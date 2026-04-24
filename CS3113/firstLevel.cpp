#include "firstLevel.h"

firstLevel::firstLevel() : Scene{{0.0f}, nullptr} {}
firstLevel::firstLevel(Vector2 origin, const char *bgHexCode) : Scene{origin, bgHexCode} {}

firstLevel::~firstLevel() { shutdown(); }

void firstLevel::initialise()
{
    mGameState.nextSceneID = 0;

    mGameState.bgm = LoadMusicStream("CS3113/assets/SFX/Haunter.mp3");
    SetMusicVolume(mGameState.bgm, .25f);
    PlayMusicStream(mGameState.bgm);

    mGameState.jumpSound = LoadSound("assets/game/jump.mp3");
    mGameState.swordAttackSound = LoadSound("CS3113/assets/SFX/sword.mp3");
    mGameState.swordAttackSound3 = LoadSound("CS3113/assets/SFX/sword3.mp3");
    soulsFont = LoadFont("CS3113/assets/fonts/OptimusPrinceps.ttf");

    SetSoundVolume(mGameState.swordAttackSound, .25f);
    SetSoundVolume(mGameState.swordAttackSound3, .25f);
    SetSoundVolume(mGameState.armorNoise, .25f);

    /*
       ----------- MAP -----------
    */
    mGameState.map = new Map(
        LEVEL_WIDTH, LEVEL_HEIGHT,   // map grid cols & rows
        (unsigned int *)mLevelData,  // grid data
        "CS3113/assets/tileset.png", // texture filepath
        TILE_DIMENSION,              // tile size
        11, 12,                      // texture cols & rows
        mOrigin                      // in-game origin
    );

    /*
       ----------- PROTAGONIST -----------
    */
    std::map<Direction, std::vector<int>> wereWolfAnimationAtlas = {
        {IDLING, {2, 3, 4, 5, 6}},
        {LEFT, {10, 11, 12, 13, 14, 15}},
        {UP, {8, 9}},
        {RIGHT, {10, 11, 12, 13, 14, 15}},
        {FALL, {0, 1}},
    };
    std::map<Direction, std::vector<int>> crowAnimationAtlas = {
        {IDLING, {2, 3, 4}},
        {LEFT, {0, 1}},
        {RIGHT, {0, 1}},
        {UP, {0, 1}},
        {FALL, {0, 1}},
    };
    std::map<Direction, std::vector<int>> knightAnimationAtlas = {
        {IDLING, {128, 129, 130, 131, 132, 133, 134, 135, 136, 137}},
        {LEFT, {138, 139, 140, 141, 142, 143, 144, 145, 146, 147}},
        {UP, {18, 19, 20}},
        {RIGHT, {138, 139, 140, 141, 142, 143, 144, 145, 146, 147}},
        {FALL, {15, 16, 17}},
        {SWORDATTACK, {96, 97, 98, 99}},
        {SWORDATTACK2, {96, 97, 98, 99, 100, 101, 102, 103, 104, 105}},
        {SWORDATTACK3, {32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54}},
        {CROUCH, {15, 16, 17}},
        {DODGEROLL, {148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159}},
        {WALLCLIMB, {0, 1, 2, 3, 4, 5, 6}},
        {DEATH, {106, 107, 108, 109, 110, 111, 112, 113, 114, 115}},
    };
    float sizeRatio = 48.0f / 64.0f;

    mGameState.player = new Entity(
        {mOrigin.x - 250.0f, mOrigin.y + 200},
        {250.0f, 150.0f},
        "CS3113/assets/knight/knight.png",
        ATLAS,
        {5, 32},
        knightAnimationAtlas,
        PLAYER);
    mGameState.enemyKnight = new Entity(
        {mOrigin.x + 300.0f, mOrigin.y + 200.0f},
        {250.0f, 150.0f},
        "CS3113/assets/knight/skeleton.png",
        ATLAS,
        {5, 32},
        knightAnimationAtlas,
        NPC);
    mGameState.werewolf = new Entity(
        {mOrigin.x - 9999.0f, mOrigin.y - 99999.0f},
        {200.0f, 200.0f},
        "CS3113/assets/werewolf/werewolfanims.png",
        ATLAS,
        {2, 8},
        wereWolfAnimationAtlas,
        NPC);

    mGameState.BG1 = new Entity(
        {mOrigin.x + 500.0f, mOrigin.y - 200.0f},
        {3800, 2000},
        "CS3113/assets/backgrounds/night.png",
        SINGLE,
        {1, 1},
        knightAnimationAtlas,
        BLOCK);

    mGameState.player->setJumpingPower(300.0f);
    mGameState.player->setColliderDimensions({mGameState.player->getScale().x / 4.0f,
                                              mGameState.player->getScale().y / 1.0f});
    mGameState.player->setSpeed(275);
    mGameState.enemyKnight->setJumpingPower(300.0f);
    mGameState.enemyKnight->setColliderDimensions({mGameState.enemyKnight->getScale().x / 4.0f,
                                                   mGameState.enemyKnight->getScale().y / 1.0f});
    mGameState.enemyKnight->setSpeed(50);
    mGameState.enemyKnight->setAIType(FOLLOWER);

    mGameState.player->setAcceleration({0.0f, ACCELERATION_OF_GRAVITY - 400.0f});
    mGameState.enemyKnight->setAcceleration({0.0f, ACCELERATION_OF_GRAVITY - 400.0f});
    mGameState.door = new Entity();
    mGameState.door->setTexture("CS3113/assets/backgrounds/door.png");
    mGameState.door->setScale({100.0f, 100.0f});
    mGameState.door->setColliderDimensions({mGameState.door->getScale().x / 2.0f,
                                            mGameState.door->getScale().y / 2.0f});

    mGameState.door->setPosition({345.0f, 280.0f});
    mGameState.enemyKnight->setHealth(100000.0f);
}

void firstLevel::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    stageWon = true;

    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mGameState.enemyKnight,
        1);
    mGameState.enemyKnight->update(
        deltaTime,
        mGameState.player,
        mGameState.map,
        mGameState.player,
        0);
    mGameState.door->update(
        deltaTime,
        mGameState.player,
        mGameState.map,
        mGameState.player,
        1);
    if (mGameState.door->isColliding(mGameState.player))
    {
        mGameState.nextSceneID = 2;
    }
    if (mGameState.player->isAttackColliding(mGameState.enemyKnight))
    {
        std::map<Direction, std::vector<int>> bloodAnimationAtlas = {
            {Blood1, {0, 1, 2, 3, 4, 5, 6, 7}},
            {Blood2, {14, 15, 16, 17, 18, 19, 20, 21, 22}},
            {Blood3, {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125}},
            {Blood4, {0}},
            {Blood5, {0}},
            {RIGHT, {0}},
        };

        Entity *bloodEffect = new Entity(
            {mOrigin.x + 500.0f, mOrigin.y + 200.0f},
            {100, 100},
            "CS3113/assets/blood/blood.png",
            ATLAS,
            {9, 14},
            bloodAnimationAtlas,
            VFX);
        if (mGameState.player->getEntityFacing() == LEFT)
        {
            bloodEffect->setEntityFacing(LEFT);
        }
        else
        {
            bloodEffect->setEntityFacing(RIGHT);
        }

        bloodEffect->setDirection(Blood3);
        bloodEffect->setFrameSpeed(20);
        float bloodOffset = (mGameState.player->getEntityFacing() > 0) ? 80.0f : -80.0f;
        bloodEffect->setPosition({mGameState.enemyKnight->getPosition().x + bloodOffset, mGameState.enemyKnight->getPosition().y + 20.0f});
        mGameState.bloodEffects.push_back(bloodEffect);
    }
    else if (mGameState.enemyKnight->isAttackColliding(mGameState.player))
    {
        std::map<Direction, std::vector<int>> bloodAnimationAtlas = {
            {Blood1, {0, 1, 2, 3, 4, 5, 6, 7}},
            {Blood2, {14, 15, 16, 17, 18, 19, 20, 21, 22}},
            {Blood3, {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125}},
            {Blood4, {0}},
            {Blood5, {0}},
            {RIGHT, {0}},
        };

        Entity *bloodEffect = new Entity(
            {mOrigin.x + 500.0f, mOrigin.y + 200.0f},
            {100, 100},
            "CS3113/assets/blood/blood.png",
            ATLAS,
            {9, 14},
            bloodAnimationAtlas,
            VFX);
        if (mGameState.enemyKnight->getEntityFacing() == LEFT)
        {
            bloodEffect->setEntityFacing(LEFT);
        }
        else
        {
            bloodEffect->setEntityFacing(RIGHT);
        }

        bloodEffect->setDirection(Blood3);
        bloodEffect->setFrameSpeed(20);
        float bloodOffset = (mGameState.enemyKnight->getEntityFacing() > 0) ? 80.0f : -80.0f;
        bloodEffect->setPosition({mGameState.player->getPosition().x + bloodOffset, mGameState.enemyKnight->getPosition().y + 20.0f});
        mGameState.bloodEffects.push_back(bloodEffect);
    }

    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        mGameState.bloodEffects[index]->update(deltaTime, mGameState.player, mGameState.map, nullptr, 0);
    }
    if (mGameState.player->justStartedAttack())
    {

        PlaySound(mGameState.swordAttackSound);
    }
    else if (mGameState.enemyKnight->justStartedAttack())
    {
        PlaySound(mGameState.swordAttackSound3);
    }
}

void firstLevel::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));
    mGameState.BG1->render();
    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        mGameState.bloodEffects[index]->render();
    }
    mGameState.player->render();
    mGameState.map->render();
    mGameState.enemyKnight->render();
    mGameState.door->render();
    if (mGameState.player->getMovement().x == 0 || mGameState.player->getMovement().y == 0)
    {
        DrawTextPro(soulsFont, "Run and climb - you're being chased\n HURRY into the Castle!\n(This Enemy is too strong to face Right Now...)", {mOrigin.x - 250.0f, mOrigin.y + 190}, mOrigin, 0.0f, 40, 2.0f, YELLOW);
    }
}

void firstLevel::shutdown()
{
    delete mGameState.BG1;
    delete mGameState.player;
    delete mGameState.map;
    for (size_t index = 0; index < mGameState.bloodEffects.size(); ++index)
    {
        delete mGameState.bloodEffects[index];
    }
    mGameState.bloodEffects.clear();

    UnloadMusicStream(mGameState.bgm);
    UnloadSound(mGameState.jumpSound);
    UnloadSound(mGameState.swordAttackSound);
    UnloadSound(mGameState.swordAttackSound3);
}